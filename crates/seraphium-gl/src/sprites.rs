use crate::{
    api::{self, Gl},
    streaming,
};
use std::{cell::RefCell, ffi::c_void};

#[repr(C)]
#[derive(Clone, Copy)]
pub struct AtlasDraw {
    pub vertices: *const u8,
    pub capacity_bytes: u64,
    pub resource_id: u64,
    pub vertex_buffer: u32,
    pub index_buffer: u32,
    pub count: u32,
    pub start: u32,
    pub dirty: u8,
    pub reserved: [u8; 7],
}

impl AtlasDraw {
    pub fn valid(&self) -> bool {
        !self.vertices.is_null()
            && self.resource_id != 0
            && self.vertex_buffer != 0
            && self.index_buffer != 0
            && self.vertex_buffer != self.index_buffer
            && self.capacity_bytes > 0
            && self.capacity_bytes <= 16384 * 96
            && self.capacity_bytes % 96 == 0
            && self.count > 0
            && u64::from(self.start) + u64::from(self.count) <= self.capacity_bytes / 96
            && self.dirty <= 1
            && self.reserved == [0; 7]
    }
}

#[derive(Default)]
struct Slot {
    id: u64,
    vbo: u32,
    ebo: u32,
    capacity: u64,
    vao: u32,
}
struct Engine {
    gl: Gl,
    context: usize,
    slots: [Slot; 64],
}

impl Engine {
    fn new() -> Option<Self> {
        let gl = Gl::load().ok()?;
        let version = unsafe { (gl.GetString)(0x1F02) };
        if version.is_null() {
            return None;
        }
        let version = unsafe { std::ffi::CStr::from_ptr(version.cast()) }.to_string_lossy();
        let mut parts = version
            .split(['.', ' '])
            .filter_map(|s| s.parse::<u32>().ok());
        let major = parts.next().unwrap_or(0);
        let minor = parts.next().unwrap_or(0);
        if major < 3 || (major == 3 && minor < 3) {
            return None;
        }
        let mut profile = 0;
        unsafe { (gl.GetIntegerv)(0x9126, &mut profile) };
        if profile & 2 == 0 {
            return None;
        }
        Some(Self {
            gl,
            context: api::current_context(),
            slots: std::array::from_fn(|_| Slot::default()),
        })
    }
    fn current(&self) -> bool {
        self.context != 0 && self.context == api::current_context()
    }
    unsafe fn layout(gl: &Gl) {
        unsafe {
            for i in 0..3 {
                (gl.EnableVertexAttribArray)(i);
            }
            (gl.VertexAttribPointer)(0, 3, 0x1406, 0, 24, std::ptr::null());
            (gl.VertexAttribPointer)(1, 4, 0x1401, 1, 24, 12usize as *const c_void);
            (gl.VertexAttribPointer)(2, 2, 0x1406, 0, 24, 16usize as *const c_void);
        }
    }
    unsafe fn atlas(&mut self, draw: &AtlasDraw) -> u8 {
        if !draw.valid() || !self.current() {
            return 0;
        }
        let gl = &self.gl;
        let slot = &mut self.slots[draw.resource_id as usize % 64];
        let miss = slot.id != draw.resource_id
            || slot.vbo != draw.vertex_buffer
            || slot.ebo != draw.index_buffer
            || slot.capacity != draw.capacity_bytes;
        let mut previous_vao = 0;
        let mut previous_array = 0;
        unsafe {
            (gl.GetIntegerv)(0x85B5, &mut previous_vao);
            if miss {
                (gl.GetIntegerv)(0x8894, &mut previous_array);
            }
            if miss || draw.dirty == 1 {
                (gl.BindBuffer)(0x8892, draw.vertex_buffer);
            }
        }
        if miss {
            let mut size = 0;
            let mut mapped = 0;
            unsafe {
                (gl.GetBufferParameteriv)(0x8892, 0x8764, &mut size);
                (gl.GetBufferParameteriv)(0x8892, 0x88BC, &mut mapped);
            }
            if i64::from(size) != draw.capacity_bytes as i64 || mapped != 0 {
                unsafe { (gl.BindBuffer)(0x8892, previous_array as u32) };
                return 0;
            }
            if slot.vao != 0 {
                unsafe { (gl.DeleteVertexArrays)(1, &slot.vao) };
            }
            *slot = Slot::default();
            unsafe { (gl.GenVertexArrays)(1, &mut slot.vao) };
            if slot.vao == 0 {
                unsafe { (gl.BindBuffer)(0x8892, previous_array as u32) };
                return 0;
            }
            unsafe {
                (gl.BindVertexArray)(slot.vao);
                (gl.BindBuffer)(0x8893, draw.index_buffer);
            }
            let mut index_size = 0;
            let mut index_mapped = 0;
            unsafe {
                (gl.GetBufferParameteriv)(0x8893, 0x8764, &mut index_size);
                (gl.GetBufferParameteriv)(0x8893, 0x88BC, &mut index_mapped);
            }
            if i64::from(index_size) < (draw.capacity_bytes / 96 * 12) as i64 || index_mapped != 0 {
                unsafe {
                    (gl.BindVertexArray)(previous_vao as u32);
                    (gl.BindBuffer)(0x8892, previous_array as u32);
                    (gl.DeleteVertexArrays)(1, &slot.vao);
                }
                *slot = Slot::default();
                return 0;
            }
            unsafe { Self::layout(gl) };
            slot.id = draw.resource_id;
            slot.vbo = draw.vertex_buffer;
            slot.ebo = draw.index_buffer;
            slot.capacity = draw.capacity_bytes;
        } else {
            unsafe { (gl.BindVertexArray)(slot.vao) };
        }
        let mut result = 1;
        if draw.dirty == 1 {
            let bytes = u64::from(draw.count) * 96;
            let offset = u64::from(draw.start) * 96;
            // Validated range, scoped readable CPU atlas and bound writable VBO.
            let input = unsafe { draw.vertices.add(offset as usize) };
            let status = if bytes >= 262144 {
                unsafe {
                    streaming::stream_upload(
                        input,
                        offset,
                        bytes,
                        Some(gl.MapBufferRange),
                        Some(gl.UnmapBuffer),
                    )
                }
            } else if offset == 0 && bytes == draw.capacity_bytes && bytes >= 192000 {
                unsafe {
                    streaming::stream_replace(
                        input,
                        bytes,
                        Some(gl.MapBufferRange),
                        Some(gl.UnmapBuffer),
                    )
                }
            } else {
                0
            };
            if status == 2 {
                unsafe {
                    (gl.BufferData)(
                        0x8892,
                        draw.capacity_bytes as isize,
                        draw.vertices.cast(),
                        0x88E8,
                    )
                };
                result = 3;
            }
            if status != 1 {
                unsafe {
                    (gl.BufferSubData)(0x8892, offset as isize, bytes as isize, input.cast())
                };
                if bytes >= 262144
                    || (offset == 0 && bytes == draw.capacity_bytes && bytes >= 192000)
                {
                    result = 3;
                }
            }
        }
        unsafe {
            (gl.DrawElements)(
                4,
                (draw.count * 6) as i32,
                0x1403,
                (draw.start as usize * 12) as *const c_void,
            );
            (gl.BindVertexArray)(previous_vao as u32);
            // Match Cocos's exit bindings; caller-owned VAO attributes are untouched.
            (gl.BindBuffer)(0x8892, 0);
            (gl.BindBuffer)(0x8893, 0);
        }
        result
    }
    unsafe fn sprite(&mut self, quad: *const u8) -> u8 {
        if quad.is_null() || !self.current() {
            return 0;
        }
        // Match Cocos client-array submission: no per-sprite GPU allocation,
        // buffer renaming or state queries. ARRAY_BUFFER must be zero, as at
        // the original CCSprite::draw boundary. GL consumes the quad here.
        unsafe {
            (self.gl.VertexAttribPointer)(0, 3, 0x1406, 0, 24, quad.cast());
            (self.gl.VertexAttribPointer)(2, 2, 0x1406, 0, 24, quad.add(16).cast());
            (self.gl.VertexAttribPointer)(1, 4, 0x1401, 1, 24, quad.add(12).cast());
            (self.gl.DrawArrays)(5, 0, 4);
        }
        1
    }
    fn forget(&mut self, id: u64) {
        if !self.current() {
            return;
        }
        let slot = &mut self.slots[id as usize % 64];
        if slot.id == id {
            unsafe { (self.gl.DeleteVertexArrays)(1, &slot.vao) };
            *slot = Slot::default();
        }
    }
    fn release(&mut self) {
        if !self.current() {
            return;
        }
        for slot in &mut self.slots {
            if slot.vao != 0 {
                unsafe { (self.gl.DeleteVertexArrays)(1, &slot.vao) };
            }
            *slot = Slot::default();
        }
    }
}
thread_local! { static ENGINE: RefCell<Option<Engine>> = const { RefCell::new(None) }; }
pub fn ready() -> bool {
    ENGINE.with(|state| {
        let Ok(mut state) = state.try_borrow_mut() else {
            return false;
        };
        if state.is_none() {
            *state = Engine::new();
        }
        state.as_ref().is_some_and(Engine::current)
    })
}
/// # Safety
/// Borrowed CPU atlas covers capacity_bytes; validated live game VBO/EBO belong
/// to this context/thread and cannot be mapped/replaced during the call. A new
/// resource ID is mandatory for each lifetime; forget before resize/recreation.
pub unsafe fn draw_atlas(draw: &AtlasDraw) -> u8 {
    ENGINE.with(|s| {
        s.try_borrow_mut()
            .ok()
            .and_then(|mut s| s.as_mut().map(|e| unsafe { e.atlas(draw) }))
            .unwrap_or(0)
    })
}
/// # Safety
/// quad covers 96 readable packed Cocos vertex bytes on the current owner thread.
pub unsafe fn draw_sprite(quad: *const u8) -> u8 {
    ENGINE.with(|s| {
        s.try_borrow_mut()
            .ok()
            .and_then(|mut s| s.as_mut().map(|e| unsafe { e.sprite(quad) }))
            .unwrap_or(0)
    })
}
pub fn forget(id: u64) {
    ENGINE.with(|s| {
        if let Ok(mut s) = s.try_borrow_mut() {
            if let Some(e) = s.as_mut() {
                e.forget(id);
            }
        }
    });
}
pub fn release() {
    ENGINE.with(|s| {
        if let Ok(mut s) = s.try_borrow_mut() {
            if let Some(e) = s.as_mut() {
                e.release();
            }
        }
    });
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn layout_and_ranges() {
        assert_eq!(std::mem::size_of::<AtlasDraw>(), 48);
        assert_eq!(std::mem::offset_of!(AtlasDraw, dirty), 40);
        let mut d = AtlasDraw {
            vertices: std::ptr::NonNull::<u8>::dangling().as_ptr(),
            capacity_bytes: 960,
            resource_id: 1,
            vertex_buffer: 1,
            index_buffer: 2,
            count: 10,
            start: 0,
            dirty: 1,
            reserved: [0; 7],
        };
        assert!(d.valid());
        d.start = 1;
        assert!(!d.valid());
        d.start = 0;
        d.count = 0;
        assert!(!d.valid());
        d.count = u32::MAX;
        assert!(!d.valid());
        d.count = 1;
        d.capacity_bytes = 16384 * 96 + 96;
        assert!(!d.valid());
        d.capacity_bytes = 96;
        d.reserved[2] = 1;
        assert!(!d.valid());
    }
}

use crate::api::{BlendEquationIndexed, BlendFuncIndexed, Gl};

const CAPS: [u32; 9] = [
    0x0B71, 0x0B90, 0x0B44, 0x8C89, 0x8F9D, 0x809E, 0x80A0, 0x8E51, 0x0BF2,
];

pub struct State<'a> {
    gl: &'a Gl,
    indexed: Option<(BlendFuncIndexed, BlendEquationIndexed)>,
    program: i32,
    vao: i32,
    buffer: i32,
    unpack_buffer: i32,
    framebuffer: i32,
    active_texture: i32,
    texture: i32,
    sampler: i32,
    viewport: [i32; 4],
    polygon: [i32; 2],
    mask: [u8; 4],
    blend: [i32; 6],
    blend_enabled: bool,
    scissor_enabled: bool,
    unpack: [i32; 4],
    caps: [bool; 9],
    clips: [bool; 32],
    clip_count: usize,
}

impl<'a> State<'a> {
    pub fn capture(gl: &'a Gl, indexed: Option<(BlendFuncIndexed, BlendEquationIndexed)>) -> Self {
        // Gl is loaded for the current owner context. All queried result arrays have
        // the size specified by their GL enums; indexed queries target draw buffer 0.
        unsafe {
            let int = |e| {
                let mut v = 0;
                (gl.GetIntegerv)(e, &mut v);
                v
            };
            let program = int(0x8B8D);
            let vao = int(0x85B5);
            let buffer = int(0x8894);
            let unpack_buffer = int(0x88EF);
            let framebuffer = int(0x8CA6);
            let active_texture = int(0x84E0);
            (gl.ActiveTexture)(0x84C0);
            let texture = int(0x8069);
            let mut sampler = 0;
            (gl.GetIntegeri_v)(0x8919, 0, &mut sampler);
            let mut viewport = [0; 4];
            (gl.GetIntegerv)(0x0BA2, viewport.as_mut_ptr());
            let mut polygon = [0; 2];
            (gl.GetIntegerv)(0x0B40, polygon.as_mut_ptr());
            if int(0x9126) & 1 != 0 {
                polygon[1] = polygon[0];
            }
            let mut mask = [0; 4];
            (gl.GetBooleani_v)(0x0C23, 0, mask.as_mut_ptr());
            let mut blend = [0; 6];
            for (i, e) in [0x80C9, 0x80C8, 0x80CB, 0x80CA, 0x8009, 0x883D]
                .into_iter()
                .enumerate()
            {
                if indexed.is_some() {
                    (gl.GetIntegeri_v)(e, 0, &mut blend[i]);
                } else {
                    blend[i] = int(e);
                }
            }
            let unpack = [int(0x0CF5), int(0x0CF2), int(0x0CF3), int(0x0CF4)];
            let caps = CAPS.map(|e| (gl.IsEnabled)(e) != 0);
            let clip_count = int(0x0D32).clamp(0, 32) as usize;
            let mut clips = [false; 32];
            for (i, value) in clips.iter_mut().enumerate().take(clip_count) {
                *value = (gl.IsEnabled)(0x3000 + i as u32) != 0;
            }
            Self {
                gl,
                indexed,
                program,
                vao,
                buffer,
                unpack_buffer,
                framebuffer,
                active_texture,
                texture,
                sampler,
                viewport,
                polygon,
                mask,
                blend,
                unpack,
                caps,
                clips,
                clip_count,
                blend_enabled: (gl.IsEnabledi)(0x0BE2, 0) != 0,
                scissor_enabled: (gl.IsEnabledi)(0x0C11, 0) != 0,
            }
        }
    }

    pub fn prepare(&self, width: i32, height: i32) {
        // Only Seraphium's draw scope mutates this state. Drop restores every
        // binding and enable touched here, including indexed buffer-zero state.
        unsafe {
            let gl = self.gl;
            (gl.BindFramebuffer)(0x8CA9, 0);
            (gl.Viewport)(0, 0, width, height);
            for cap in CAPS {
                (gl.Disable)(cap);
            }
            for i in 0..self.clip_count {
                (gl.Disable)(0x3000 + i as u32);
            }
            (gl.Enablei)(0x0BE2, 0);
            (gl.Disablei)(0x0C11, 0);
            (gl.ColorMaski)(0, 1, 1, 1, 1);
            if let Some((func, equation)) = self.indexed {
                func(0, 0x0302, 0x0303, 1, 0x0303);
                equation(0, 0x8006, 0x8006);
            } else {
                (gl.BlendFuncSeparate)(0x0302, 0x0303, 1, 0x0303);
                (gl.BlendEquationSeparate)(0x8006, 0x8006);
            }
            (gl.PolygonMode)(0x0408, 0x1B02);
            (gl.ActiveTexture)(0x84C0);
            (gl.BindSampler)(0, 0);
            (gl.BindBuffer)(0x88EC, 0);
            for (e, v) in [(0x0CF5, 1), (0x0CF2, 0), (0x0CF3, 0), (0x0CF4, 0)] {
                (gl.PixelStorei)(e, v);
            }
        }
    }
}

impl Drop for State<'_> {
    fn drop(&mut self) {
        // State never outlives its current-context draw call and owns no resources.
        unsafe {
            let gl = self.gl;
            (gl.UseProgram)(self.program as u32);
            (gl.BindVertexArray)(self.vao as u32);
            (gl.BindBuffer)(0x8892, self.buffer as u32);
            (gl.BindBuffer)(0x88EC, self.unpack_buffer as u32);
            (gl.BindFramebuffer)(0x8CA9, self.framebuffer as u32);
            (gl.ActiveTexture)(0x84C0);
            (gl.BindTexture)(0x0DE1, self.texture as u32);
            (gl.BindSampler)(0, self.sampler as u32);
            (gl.ActiveTexture)(self.active_texture as u32);
            (gl.Viewport)(
                self.viewport[0],
                self.viewport[1],
                self.viewport[2],
                self.viewport[3],
            );
            if self.polygon[0] == self.polygon[1] {
                (gl.PolygonMode)(0x0408, self.polygon[0] as u32);
            } else {
                (gl.PolygonMode)(0x0404, self.polygon[0] as u32);
                (gl.PolygonMode)(0x0405, self.polygon[1] as u32);
            }
            (gl.ColorMaski)(0, self.mask[0], self.mask[1], self.mask[2], self.mask[3]);
            let [src_rgb, dst_rgb, src_a, dst_a, eq_rgb, eq_a] = self.blend.map(|v| v as u32);
            if let Some((func, eq)) = self.indexed {
                func(0, src_rgb, dst_rgb, src_a, dst_a);
                eq(0, eq_rgb, eq_a);
            } else {
                (gl.BlendFuncSeparate)(src_rgb, dst_rgb, src_a, dst_a);
                (gl.BlendEquationSeparate)(eq_rgb, eq_a);
            }
            if self.blend_enabled {
                (gl.Enablei)(0x0BE2, 0);
            } else {
                (gl.Disablei)(0x0BE2, 0);
            }
            if self.scissor_enabled {
                (gl.Enablei)(0x0C11, 0);
            } else {
                (gl.Disablei)(0x0C11, 0);
            }
            for (i, cap) in CAPS.into_iter().enumerate() {
                if self.caps[i] {
                    (gl.Enable)(cap);
                } else {
                    (gl.Disable)(cap);
                }
            }
            for (i, enabled) in self.clips.iter().enumerate().take(self.clip_count) {
                if *enabled {
                    (gl.Enable)(0x3000 + i as u32);
                } else {
                    (gl.Disable)(0x3000 + i as u32);
                }
            }
            for (e, v) in [0x0CF5, 0x0CF2, 0x0CF3, 0x0CF4]
                .into_iter()
                .zip(self.unpack)
            {
                (gl.PixelStorei)(e, v);
            }
        }
    }
}

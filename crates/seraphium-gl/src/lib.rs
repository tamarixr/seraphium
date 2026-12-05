#![deny(unsafe_op_in_unsafe_fn)]
#[cfg(windows)]
mod api;
#[cfg(windows)]
mod font;
#[cfg(windows)]
mod state;

#[cfg(windows)]
pub use api::current_context;
#[cfg(not(windows))]
pub fn current_context() -> usize {
    0
}

#[cfg(windows)]
mod renderer {
    use super::{api, font, state::State};
    use api::Gl;
    use seraphium_render::{Backend, BatchKey, CommandQueue, Font, Quad, Resource, Vertex};
    use std::{
        ffi::{CStr, c_void},
        thread::ThreadId,
    };

    const VERTEX: &CStr = c"#version 330 core
layout(location=0) in vec2 position;
layout(location=1) in vec2 uv;
layout(location=2) in vec4 color;
layout(location=3) in vec4 shape;
uniform vec2 viewport;
out vec2 vUV;
out vec4 vColor;
flat out vec4 vShape;
void main() {
    gl_Position=vec4(position/viewport*vec2(2.0,-2.0)+vec2(-1.0,1.0),0.0,1.0);
    vUV=uv; vColor=color; vShape=shape;
}";
    const FRAGMENT: &CStr = c"#version 330 core
in vec2 vUV;
in vec4 vColor;
flat in vec4 vShape;
uniform sampler2D atlas;
out vec4 outputColor;
void main() {
    float coverage;
    if(vShape.w>0.5) {
        vec2 halfSize=vShape.xy*0.5;
        vec2 q=abs(vUV*vShape.xy-halfSize)-halfSize+vec2(vShape.z);
        float distance=length(max(q,0.0))+min(max(q.x,q.y),0.0)-vShape.z;
        float antialias=max(fwidth(distance),0.75);
        coverage=1.0-smoothstep(-antialias*0.5,antialias*0.5,distance);
    } else {
        coverage=texture(atlas,vUV).a;
    }
    outputColor=vec4(vColor.rgb,vColor.a*coverage);
}";

    pub struct Renderer {
        gl: Gl,
        context: usize,
        owner: ThreadId,
        indexed: Option<(api::BlendFuncIndexed, api::BlendEquationIndexed)>,
        program: u32,
        vao: u32,
        vbo: u32,
        ebo: u32,
        texture: u32,
        viewport_uniform: i32,
        capacity: usize,
        font: Font,
    }

    impl Renderer {
        pub fn new(capacity: usize) -> Result<Self, String> {
            if capacity == 0 || capacity > 65536 {
                return Err("invalid renderer capacity".into());
            }
            let gl = Gl::load()?;
            // GL returns a context-owned immutable NUL-terminated version string.
            let version = unsafe {
                let p = (gl.GetString)(0x1F02);
                if p.is_null() {
                    return Err("OpenGL version unavailable".into());
                }
                CStr::from_ptr(p.cast()).to_string_lossy().into_owned()
            };
            let mut numbers = version
                .split(['.', ' '])
                .filter_map(|s| s.parse::<u32>().ok());
            let major = numbers.next().unwrap_or(0);
            let minor = numbers.next().unwrap_or(0);
            if major < 3 || (major == 3 && minor < 3) {
                return Err(format!("OpenGL 3.3 is required; found {version}"));
            }
            let indexed = if major >= 4 {
                Some(api::indexed_blend()?)
            } else {
                None
            };
            let (font, pixels) = font::rasterize()?;
            let mut renderer = Self {
                gl,
                context: api::current_context(),
                owner: std::thread::current().id(),
                indexed,
                program: 0,
                vao: 0,
                vbo: 0,
                ebo: 0,
                texture: 0,
                viewport_uniform: -1,
                capacity,
                font,
            };
            {
                let state = State::capture(&renderer.gl, renderer.indexed);
                state.prepare(1, 1);
                // The current context/thread is owned by this renderer. Buffer and texture
                // source slices stay alive for synchronous GL copies; pointers into owned
                // VAO storage are byte offsets, never Rust allocations retained by GL.
                unsafe {
                    let gl = &renderer.gl;
                    let vertex = compile(gl, 0x8B31, VERTEX)?;
                    let fragment = match compile(gl, 0x8B30, FRAGMENT) {
                        Ok(s) => s,
                        Err(e) => {
                            (gl.DeleteShader)(vertex);
                            return Err(e);
                        }
                    };
                    renderer.program = (gl.CreateProgram)();
                    (gl.AttachShader)(renderer.program, vertex);
                    (gl.AttachShader)(renderer.program, fragment);
                    (gl.LinkProgram)(renderer.program);
                    (gl.DeleteShader)(vertex);
                    (gl.DeleteShader)(fragment);
                    let mut linked = 0;
                    (gl.GetProgramiv)(renderer.program, 0x8B82, &mut linked);
                    if linked == 0 {
                        return Err(program_log(gl, renderer.program));
                    }
                    (gl.UseProgram)(renderer.program);
                    renderer.viewport_uniform =
                        (gl.GetUniformLocation)(renderer.program, c"viewport".as_ptr());
                    let sampler = (gl.GetUniformLocation)(renderer.program, c"atlas".as_ptr());
                    if renderer.viewport_uniform < 0 || sampler < 0 {
                        return Err("shader uniforms unavailable".into());
                    }
                    (gl.Uniform1i)(sampler, 0);
                    (gl.GenVertexArrays)(1, &mut renderer.vao);
                    (gl.BindVertexArray)(renderer.vao);
                    (gl.GenBuffers)(1, &mut renderer.vbo);
                    (gl.BindBuffer)(0x8892, renderer.vbo);
                    let vertex_bytes = (capacity * std::mem::size_of::<Quad>()) as isize;
                    (gl.BufferData)(0x8892, vertex_bytes, std::ptr::null(), 0x88E0);
                    let mut allocated = 0;
                    (gl.GetBufferParameteriv)(0x8892, 0x8764, &mut allocated);
                    if allocated as isize != vertex_bytes {
                        return Err("vertex buffer allocation failed".into());
                    }
                    (gl.GenBuffers)(1, &mut renderer.ebo);
                    (gl.BindBuffer)(0x8893, renderer.ebo);
                    let indices: Vec<u32> = (0..capacity as u32)
                        .flat_map(|i| [4 * i, 4 * i + 1, 4 * i + 2, 4 * i, 4 * i + 2, 4 * i + 3])
                        .collect();
                    (gl.BufferData)(
                        0x8893,
                        (indices.len() * 4) as isize,
                        indices.as_ptr().cast(),
                        0x88E4,
                    );
                    (gl.GetBufferParameteriv)(0x8893, 0x8764, &mut allocated);
                    if allocated as usize != indices.len() * 4 {
                        return Err("index buffer allocation failed".into());
                    }
                    let stride = std::mem::size_of::<Vertex>() as i32;
                    for (index, size, kind, normalized, offset) in [
                        (0, 2, 0x1406, 0, std::mem::offset_of!(Vertex, position)),
                        (1, 2, 0x1406, 0, std::mem::offset_of!(Vertex, uv)),
                        (2, 4, 0x1401, 1, std::mem::offset_of!(Vertex, color)),
                        (3, 4, 0x1406, 0, std::mem::offset_of!(Vertex, shape)),
                    ] {
                        (gl.EnableVertexAttribArray)(index);
                        (gl.VertexAttribPointer)(
                            index,
                            size,
                            kind,
                            normalized,
                            stride,
                            offset as *const c_void,
                        );
                    }
                    (gl.GenTextures)(1, &mut renderer.texture);
                    (gl.BindTexture)(0x0DE1, renderer.texture);
                    for (name, value) in [
                        (0x2801, 0x2601),
                        (0x2800, 0x2601),
                        (0x2802, 0x812F),
                        (0x2803, 0x812F),
                    ] {
                        (gl.TexParameteri)(0x0DE1, name, value);
                    }
                    (gl.TexImage2D)(
                        0x0DE1,
                        0,
                        0x8058,
                        1024,
                        512,
                        0,
                        0x1908,
                        0x1401,
                        pixels.as_ptr().cast(),
                    );
                    let mut width = 0;
                    (gl.GetTexLevelParameteriv)(0x0DE1, 0, 0x1000, &mut width);
                    if width != 1024 || renderer.vao == 0 || renderer.vbo == 0 || renderer.ebo == 0
                    {
                        return Err("menu GPU resource allocation failed".into());
                    }
                }
            }
            Ok(renderer)
        }

        pub fn font(&self) -> &Font {
            &self.font
        }
        pub fn generation(&self) -> u64 {
            self.context as u64
        }
        pub fn is_current(&self) -> bool {
            self.context != 0
                && api::current_context() == self.context
                && self.owner == std::thread::current().id()
        }
        pub fn key(&self, width: i32, height: i32) -> BatchKey {
            let resource = |id| Resource {
                id,
                generation: self.generation(),
            };
            BatchKey {
                pipeline: resource(self.program as u64),
                texture: resource(self.texture as u64),
                sampler: 0,
                blend: 1,
                target: resource(0),
                scissor: [0, 0, width, height],
                stencil: 0,
                uniforms: resource(1),
            }
        }

        pub fn draw(
            &mut self,
            width: i32,
            height: i32,
            queue: &CommandQueue,
        ) -> Result<usize, String> {
            if !self.is_current() {
                return Err("OpenGL context or owner thread changed".into());
            }
            if width <= 0
                || height <= 0
                || width > 32768
                || height > 32768
                || queue.quads().len() > self.capacity
            {
                return Err("invalid framebuffer dimensions or draw capacity".into());
            }
            let key = self.key(width, height);
            if queue.batches().iter().any(|b| b.key != key) {
                return Err("unknown UI resource or state".into());
            }
            let state = State::capture(&self.gl, self.indexed);
            state.prepare(width, height);
            let gl = &self.gl;
            // Validated context and owned resources remain current until state restoration.
            // GL synchronously copies the immutable CPU vertex slice into the orphaned VBO.
            unsafe {
                (gl.UseProgram)(self.program);
                (gl.Uniform2f)(self.viewport_uniform, width as f32, height as f32);
                (gl.BindVertexArray)(self.vao);
                (gl.BindBuffer)(0x8892, self.vbo);
                (gl.BufferData)(
                    0x8892,
                    (self.capacity * std::mem::size_of::<Quad>()) as isize,
                    std::ptr::null(),
                    0x88E0,
                );
                if !queue.quads().is_empty() {
                    (gl.BufferSubData)(
                        0x8892,
                        0,
                        std::mem::size_of_val(queue.quads()) as isize,
                        queue.quads().as_ptr().cast(),
                    );
                }
                (gl.BindTexture)(0x0DE1, self.texture);
            }
            struct Submit<'a> {
                gl: &'a Gl,
                key: BatchKey,
                cursor: usize,
            }
            impl Backend for Submit<'_> {
                type Error = &'static str;
                fn validate(&self, key: &BatchKey, _: &[Quad]) -> Result<(), Self::Error> {
                    if key == &self.key {
                        Ok(())
                    } else {
                        Err("invalid resource")
                    }
                }
                fn submit(&mut self, _: &BatchKey, quads: &[Quad]) -> Result<(), Self::Error> {
                    // Index offsets address the preallocated private EBO; queue order is unchanged.
                    unsafe {
                        (self.gl.DrawElements)(
                            0x0004,
                            (quads.len() * 6) as i32,
                            0x1405,
                            (self.cursor * 6 * 4) as *const c_void,
                        );
                    }
                    self.cursor += quads.len();
                    Ok(())
                }
            }
            let result = queue
                .execute(&mut Submit { gl, key, cursor: 0 })
                .map_err(|e| format!("UI submission failed: {e:?}"));
            drop(state);
            result
        }
    }

    impl Drop for Renderer {
        fn drop(&mut self) {
            if !self.is_current() {
                return;
            }
            // Only private names in their original current owner context are deleted.
            unsafe {
                (self.gl.DeleteTextures)(1, &self.texture);
                (self.gl.DeleteBuffers)(1, &self.vbo);
                (self.gl.DeleteBuffers)(1, &self.ebo);
                (self.gl.DeleteVertexArrays)(1, &self.vao);
                if self.program != 0 {
                    (self.gl.DeleteProgram)(self.program);
                }
            }
        }
    }

    unsafe fn compile(gl: &Gl, kind: u32, source: &CStr) -> Result<u32, String> {
        // Source is static and NUL-terminated; all result storage has fixed bounded size.
        unsafe {
            let shader = (gl.CreateShader)(kind);
            if shader == 0 {
                return Err("cannot allocate shader".into());
            }
            (gl.ShaderSource)(shader, 1, &source.as_ptr(), std::ptr::null());
            (gl.CompileShader)(shader);
            let mut compiled = 0;
            (gl.GetShaderiv)(shader, 0x8B81, &mut compiled);
            if compiled != 0 {
                return Ok(shader);
            }
            let mut log = vec![0_u8; 4096];
            let mut length = 0;
            (gl.GetShaderInfoLog)(shader, 4096, &mut length, log.as_mut_ptr().cast());
            (gl.DeleteShader)(shader);
            Err(format!(
                "shader compilation failed: {}",
                String::from_utf8_lossy(&log[..(length.max(0) as usize).min(log.len())])
            ))
        }
    }
    unsafe fn program_log(gl: &Gl, program: u32) -> String {
        // The driver writes at most the explicitly supplied log capacity.
        unsafe {
            let mut log = vec![0_u8; 4096];
            let mut length = 0;
            (gl.GetProgramInfoLog)(program, 4096, &mut length, log.as_mut_ptr().cast());
            format!(
                "shader linking failed: {}",
                String::from_utf8_lossy(&log[..(length.max(0) as usize).min(log.len())])
            )
        }
    }
}
#[cfg(windows)]
pub use renderer::Renderer;

mod streaming;
pub use streaming::{Map as StreamMap, Unmap as StreamUnmap, stream_replace, stream_upload};

#[cfg(windows)]
pub mod sprites;

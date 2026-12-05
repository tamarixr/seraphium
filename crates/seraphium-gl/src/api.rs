use std::ffi::{CStr, c_char, c_void};

#[link(name = "opengl32")]
unsafe extern "system" {
    fn wglGetCurrentContext() -> *mut c_void;
    fn wglGetProcAddress(name: *const c_char) -> *const c_void;
}
#[link(name = "kernel32")]
unsafe extern "system" {
    fn GetModuleHandleA(name: *const c_char) -> *mut c_void;
    fn GetProcAddress(module: *mut c_void, name: *const c_char) -> *const c_void;
}

pub fn current_context() -> usize {
    // The WGL query takes no pointers and does not change context ownership.
    unsafe { wglGetCurrentContext() as usize }
}

fn address(name: &CStr) -> Result<*const c_void, String> {
    // Names are static NUL-terminated strings. opengl32 is linked into this module.
    unsafe {
        let p = wglGetProcAddress(name.as_ptr());
        let p = if p as usize <= 3 || p as isize == -1 {
            GetProcAddress(GetModuleHandleA(c"opengl32.dll".as_ptr()), name.as_ptr())
        } else {
            p
        };
        if p.is_null() {
            Err(format!(
                "missing OpenGL entry point: {}",
                name.to_string_lossy()
            ))
        } else {
            Ok(p)
        }
    }
}

macro_rules! api {
    ($( $name:ident ($($arg:ty),*) -> $ret:ty; )*) => {
        #[allow(non_snake_case)]
        pub struct Gl { $(pub $name: unsafe extern "system" fn($($arg),*) -> $ret,)* }
        impl Gl {
            pub fn load() -> Result<Self, String> {
                if current_context() == 0 { return Err("no current OpenGL context".into()); }
                Ok(Self { $($name: {
                    let name = CStr::from_bytes_with_nul(concat!("gl", stringify!($name), "\0").as_bytes()).unwrap();
                    let p = address(name)?;
                    // Each entry has the exact Khronos signature and system ABI.
                    unsafe { std::mem::transmute::<*const c_void, unsafe extern "system" fn($($arg),*) -> $ret>(p) }
                },)* })
            }
        }
    }
}

api! {
    GetString(u32) -> *const u8;
    GetIntegerv(u32, *mut i32) -> ();
    GetIntegeri_v(u32, u32, *mut i32) -> ();
    GetBooleani_v(u32, u32, *mut u8) -> ();
    IsEnabled(u32) -> u8;
    IsEnabledi(u32, u32) -> u8;
    Enable(u32) -> ();
    Disable(u32) -> ();
    Enablei(u32, u32) -> ();
    Disablei(u32, u32) -> ();
    ColorMaski(u32, u8, u8, u8, u8) -> ();
    BlendFuncSeparate(u32, u32, u32, u32) -> ();
    BlendEquationSeparate(u32, u32) -> ();
    Viewport(i32, i32, i32, i32) -> ();
    PolygonMode(u32, u32) -> ();
    ActiveTexture(u32) -> ();
    BindTexture(u32, u32) -> ();
    BindSampler(u32, u32) -> ();
    GenTextures(i32, *mut u32) -> ();
    DeleteTextures(i32, *const u32) -> ();
    TexParameteri(u32, u32, i32) -> ();
    TexImage2D(u32, i32, i32, i32, i32, i32, u32, u32, *const c_void) -> ();
    GetTexLevelParameteriv(u32, i32, u32, *mut i32) -> ();
    PixelStorei(u32, i32) -> ();
    GenBuffers(i32, *mut u32) -> ();
    BindBuffer(u32, u32) -> ();
    BufferData(u32, isize, *const c_void, u32) -> ();
    BufferSubData(u32, isize, isize, *const c_void) -> ();
    GetBufferParameteriv(u32, u32, *mut i32) -> ();
    DeleteBuffers(i32, *const u32) -> ();
    GenVertexArrays(i32, *mut u32) -> ();
    BindVertexArray(u32) -> ();
    DeleteVertexArrays(i32, *const u32) -> ();
    EnableVertexAttribArray(u32) -> ();
    VertexAttribPointer(u32, i32, u32, u8, i32, *const c_void) -> ();
    CreateShader(u32) -> u32;
    ShaderSource(u32, i32, *const *const c_char, *const i32) -> ();
    CompileShader(u32) -> ();
    GetShaderiv(u32, u32, *mut i32) -> ();
    GetShaderInfoLog(u32, i32, *mut i32, *mut c_char) -> ();
    DeleteShader(u32) -> ();
    CreateProgram() -> u32;
    AttachShader(u32, u32) -> ();
    LinkProgram(u32) -> ();
    GetProgramiv(u32, u32, *mut i32) -> ();
    GetProgramInfoLog(u32, i32, *mut i32, *mut c_char) -> ();
    DeleteProgram(u32) -> ();
    UseProgram(u32) -> ();
    GetUniformLocation(u32, *const c_char) -> i32;
    Uniform2f(i32, f32, f32) -> ();
    Uniform1i(i32, i32) -> ();
    BindFramebuffer(u32, u32) -> ();
    DrawElements(u32, i32, u32, *const c_void) -> ();
    DrawArrays(u32, i32, i32) -> ();
    MapBufferRange(u32, isize, isize, u32) -> *mut c_void;
    UnmapBuffer(u32) -> u8;
}

pub type BlendFuncIndexed = unsafe extern "system" fn(u32, u32, u32, u32, u32);
pub type BlendEquationIndexed = unsafe extern "system" fn(u32, u32, u32);
pub fn indexed_blend() -> Result<(BlendFuncIndexed, BlendEquationIndexed), String> {
    // These optional GL 4 functions are only used after a version check.
    unsafe {
        Ok((
            std::mem::transmute::<*const c_void, BlendFuncIndexed>(address(
                c"glBlendFuncSeparatei",
            )?),
            std::mem::transmute::<*const c_void, BlendEquationIndexed>(address(
                c"glBlendEquationSeparatei",
            )?),
        ))
    }
}

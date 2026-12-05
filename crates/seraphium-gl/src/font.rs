use seraphium_render::{Font, Glyph};
use std::ffi::c_void;

type Handle = *mut c_void;
#[repr(C)]
struct Header {
    size: u32,
    width: i32,
    height: i32,
    planes: u16,
    bits: u16,
    compression: u32,
    image_size: u32,
    xppm: i32,
    yppm: i32,
    colors: u32,
    important: u32,
}
#[repr(C)]
struct BitmapInfo {
    header: Header,
    colors: [u32; 1],
}
#[repr(C)]
struct Size {
    x: i32,
    y: i32,
}

#[link(name = "gdi32")]
unsafe extern "system" {
    fn CreateCompatibleDC(dc: Handle) -> Handle;
    fn DeleteDC(dc: Handle) -> i32;
    fn CreateDIBSection(
        dc: Handle,
        info: *const BitmapInfo,
        usage: u32,
        bits: *mut *mut c_void,
        section: Handle,
        offset: u32,
    ) -> Handle;
    fn CreateFontW(
        height: i32,
        width: i32,
        escapement: i32,
        orientation: i32,
        weight: i32,
        italic: u32,
        underline: u32,
        strikeout: u32,
        charset: u32,
        output: u32,
        clip: u32,
        quality: u32,
        family: u32,
        face: *const u16,
    ) -> Handle;
    fn SelectObject(dc: Handle, object: Handle) -> Handle;
    fn DeleteObject(object: Handle) -> i32;
    fn SetTextColor(dc: Handle, color: u32) -> u32;
    fn SetBkColor(dc: Handle, color: u32) -> u32;
    fn TextOutW(dc: Handle, x: i32, y: i32, text: *const u16, len: i32) -> i32;
    fn GetTextExtentPoint32W(dc: Handle, text: *const u16, len: i32, size: *mut Size) -> i32;
    fn GdiFlush() -> i32;
}

struct Canvas {
    dc: Handle,
    bitmap: Handle,
    font: Handle,
    old_bitmap: Handle,
    old_font: Handle,
}
impl Canvas {
    fn new() -> Self {
        Self {
            dc: std::ptr::null_mut(),
            bitmap: std::ptr::null_mut(),
            font: std::ptr::null_mut(),
            old_bitmap: std::ptr::null_mut(),
            old_font: std::ptr::null_mut(),
        }
    }
}
impl Drop for Canvas {
    fn drop(&mut self) {
        // Handles are exclusively owned; restore borrowed selections before deleting objects.
        unsafe {
            if !self.old_font.is_null() {
                SelectObject(self.dc, self.old_font);
            }
            if !self.old_bitmap.is_null() {
                SelectObject(self.dc, self.old_bitmap);
            }
            if !self.font.is_null() {
                DeleteObject(self.font);
            }
            if !self.bitmap.is_null() {
                DeleteObject(self.bitmap);
            }
            if !self.dc.is_null() {
                DeleteDC(self.dc);
            }
        }
    }
}

pub fn rasterize() -> Result<(Font, Vec<u8>), String> {
    let mut canvas = Canvas::new();
    // The DIB is a top-down 1024x512 BGRA image owned by Canvas. GDI only sees
    // initialized structures and valid one-character UTF-16 buffers. Bytes are copied
    // after GdiFlush and before the bitmap is deselected and destroyed.
    unsafe {
        canvas.dc = CreateCompatibleDC(std::ptr::null_mut());
        if canvas.dc.is_null() {
            return Err("cannot create font rasterizer".into());
        }
        let info = BitmapInfo {
            header: Header {
                size: 40,
                width: 1024,
                height: -512,
                planes: 1,
                bits: 32,
                compression: 0,
                image_size: 0,
                xppm: 0,
                yppm: 0,
                colors: 0,
                important: 0,
            },
            colors: [0],
        };
        let mut pixels = std::ptr::null_mut();
        canvas.bitmap = CreateDIBSection(canvas.dc, &info, 0, &mut pixels, std::ptr::null_mut(), 0);
        if canvas.bitmap.is_null() || pixels.is_null() {
            return Err("cannot allocate font atlas".into());
        }
        canvas.old_bitmap = SelectObject(canvas.dc, canvas.bitmap);
        let face: Vec<u16> = "Segoe UI\0".encode_utf16().collect();
        canvas.font = CreateFontW(-40, 0, 0, 0, 400, 0, 0, 0, 1, 0, 0, 4, 0, face.as_ptr());
        if canvas.font.is_null() {
            return Err("cannot create menu font".into());
        }
        canvas.old_font = SelectObject(canvas.dc, canvas.font);
        if canvas.old_font.is_null() || canvas.old_bitmap.is_null() {
            return Err("cannot select font atlas resources".into());
        }
        std::ptr::write_bytes(pixels.cast::<u8>(), 0, 1024 * 512 * 4);
        SetTextColor(canvas.dc, 0x00ff_ffff);
        SetBkColor(canvas.dc, 0);
        let mut glyphs = [Glyph::default(); 95];
        for (i, glyph) in glyphs.iter_mut().enumerate() {
            let c = (i + 32) as u16;
            let mut size = Size { x: 0, y: 0 };
            if GetTextExtentPoint32W(canvas.dc, &c, 1, &mut size) == 0
                || size.x <= 0
                || size.x > 60
                || size.y > 60
            {
                return Err("invalid menu glyph metrics".into());
            }
            let x = (i % 16 * 64 + 2) as i32;
            let y = (i / 16 * 64 + 2) as i32;
            if TextOutW(canvas.dc, x, y, &c, 1) == 0 {
                return Err("cannot rasterize menu glyph".into());
            }
            *glyph = Glyph {
                uv: [
                    x as f32 / 1024.0,
                    y as f32 / 512.0,
                    (x + size.x + 2) as f32 / 1024.0,
                    (y + size.y) as f32 / 512.0,
                ],
                size: [(size.x + 2) as f32, size.y as f32],
                advance: size.x as f32,
            };
        }
        GdiFlush();
        let source = std::slice::from_raw_parts(pixels.cast::<u8>(), 1024 * 512 * 4);
        let mut rgba = vec![255; source.len()];
        for (input, output) in source.chunks_exact(4).zip(rgba.chunks_exact_mut(4)) {
            output[3] = input[0].max(input[1]).max(input[2]);
        }
        Ok((Font::new(glyphs, 40.0).ok_or("invalid glyph atlas")?, rgba))
    }
}

#[cfg(test)]
mod tests {
    #[test]
    fn system_font_produces_visible_alpha_and_transparent_background() {
        let (_, image) = super::rasterize().unwrap();
        assert_eq!(image.len(), 1024 * 512 * 4);
        assert!(image.chunks_exact(4).any(|p| p[3] == 255));
        assert!(image.chunks_exact(4).any(|p| p[3] == 0));
        assert!(image.chunks_exact(4).any(|p| p[3] > 0 && p[3] < 255));
    }
}

use seraphium_gl::{StreamMap, StreamUnmap};

/// Uploads a borrowed atlas range on its owning GL thread/context.
///
/// # Safety
/// See seraphium_gl::stream_upload. The native shim validates the atlas range,
/// buffer identity, storage and mapping state before calling this boundary.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn sf_stream_upload(
    input: *const u8,
    offset: u64,
    bytes: u64,
    map: Option<StreamMap>,
    unmap: Option<StreamUnmap>,
) -> u8 {
    unsafe { seraphium_gl::stream_upload(input, offset, bytes, map, unmap) }
}

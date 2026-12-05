use std::ffi::c_void;

pub type Map = unsafe extern "system" fn(u32, isize, isize, u32) -> *mut c_void;
pub type Unmap = unsafe extern "system" fn(u32) -> u8;

/// Uploads an already validated Cocos vertex-buffer range without discarding its tail.
/// Returns 0 before copying on rejection/map failure, 1 on success, 2 on lost contents.
///
/// # Safety
/// The caller must own the current GL context, bind a writable unmapped ARRAY_BUFFER
/// covering offset+bytes, and supply its actual map/unmap entry points. Input covers
/// bytes readable host bytes, disjoint from the destination mapping, for this call.
pub unsafe fn stream_upload(
    input: *const u8,
    offset: u64,
    bytes: u64,
    map: Option<Map>,
    unmap: Option<Unmap>,
) -> u8 {
    let (Some(map), Some(unmap)) = (map, unmap) else {
        return 0;
    };
    if input.is_null()
        || !(256 * 1024..=64 * 1024 * 1024).contains(&bytes)
        || offset
            .checked_add(bytes)
            .is_none_or(|end| end > 128 * 1024 * 1024)
    {
        return 0;
    }
    // WRITE | INVALIDATE_RANGE preserves all bytes outside this exact range and
    // lets the driver manage hazards. Never use UNSYNCHRONIZED or invalidate-buffer.
    let destination = unsafe { map(0x8892, offset as isize, bytes as isize, 0x2 | 0x4) };
    if destination.is_null() {
        return 0;
    }
    // No allocation, indexing, callbacks or panic-capable operation occurs while mapped.
    unsafe { std::ptr::copy_nonoverlapping(input, destination.cast(), bytes as usize) };
    if unsafe { unmap(0x8892) } != 0 { 1 } else { 2 }
}

#[cfg(test)]
mod tests {
    use super::*;
    unsafe extern "system" fn forbidden_map(_: u32, _: isize, _: isize, _: u32) -> *mut c_void {
        panic!("rejected inputs must never reach OpenGL");
    }
    unsafe extern "system" fn forbidden_unmap(_: u32) -> u8 {
        panic!("not mapped")
    }
    #[test]
    fn invalid_ranges_are_rejected_before_gl() {
        let value = 0u8;
        for (offset, bytes) in [
            (0, 0),
            (0, 65536),
            (u64::MAX, 262144),
            (0, 67108865),
            (134217728, 262144),
        ] {
            assert_eq!(
                unsafe {
                    stream_upload(
                        &value,
                        offset,
                        bytes,
                        Some(forbidden_map),
                        Some(forbidden_unmap),
                    )
                },
                0
            );
        }
        assert_eq!(
            unsafe {
                stream_upload(
                    std::ptr::null(),
                    0,
                    262144,
                    Some(forbidden_map),
                    Some(forbidden_unmap),
                )
            },
            0
        );
        assert_eq!(unsafe { stream_upload(&value, 0, 262144, None, None) }, 0);
    }
}

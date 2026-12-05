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
    unsafe { copy_upload(input, offset, bytes, map, unmap, 6, 256 * 1024) }
}

/// Replaces every byte of a complete medium atlas buffer, allowing driver storage renaming.
///
/// # Safety
/// The stream_upload contract applies. In addition, the bound buffer's actual
/// storage size must equal bytes: no untouched prefix or tail may exist.
pub unsafe fn stream_replace(
    input: *const u8,
    bytes: u64,
    map: Option<Map>,
    unmap: Option<Unmap>,
) -> u8 {
    if bytes >= 256 * 1024 {
        return 0;
    }
    unsafe { copy_upload(input, 0, bytes, map, unmap, 10, 192_000) }
}

unsafe fn copy_upload(
    input: *const u8,
    offset: u64,
    bytes: u64,
    map: Option<Map>,
    unmap: Option<Unmap>,
    flags: u32,
    minimum: u64,
) -> u8 {
    let (Some(map), Some(unmap)) = (map, unmap) else {
        return 0;
    };
    if input.is_null()
        || !(minimum..=64 * 1024 * 1024).contains(&bytes)
        || offset
            .checked_add(bytes)
            .is_none_or(|end| end > 128 * 1024 * 1024)
    {
        return 0;
    }
    // Both strategies let the driver manage pending GPU reads. INVALIDATE_BUFFER
    // is permitted only by the whole-storage entry point; never use UNSYNCHRONIZED.
    let destination = unsafe { map(0x8892, offset as isize, bytes as isize, flags) };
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
        for bytes in [0, 65535, 191999, 262144, u64::MAX] {
            assert_eq!(
                unsafe {
                    stream_replace(&value, bytes, Some(forbidden_map), Some(forbidden_unmap))
                },
                0
            );
        }
    }
}

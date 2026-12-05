use std::panic::{AssertUnwindSafe, catch_unwind};

/// Checks a bounded borrowed byte slice before the adapter allocates output.
///
/// # Safety
/// A non-null input must cover length readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn sf_ascii_check(input: *const u8, length: u32) -> u8 {
    if input.is_null() || length > 4096 {
        return 0;
    }
    // The adapter has measured this live C string; the slice is not retained.
    u8::from(unsafe { std::slice::from_raw_parts(input, length as usize) }.is_ascii())
}

fn widen_ascii(input: &[u8], output: &mut [u16]) -> bool {
    if output.len() <= input.len() {
        return false;
    }
    let mut i = 0;
    #[cfg(target_arch = "x86_64")]
    {
        use std::arch::x86_64::*;
        while i + 16 <= input.len() {
            // x86_64 guarantees SSE2. The loop bounds cover both the unaligned
            // 16-byte input load and the two 8-word output stores.
            unsafe {
                let bytes = _mm_loadu_si128(input.as_ptr().add(i).cast());
                if _mm_movemask_epi8(bytes) != 0 {
                    return false;
                }
                let zero = _mm_setzero_si128();
                _mm_storeu_si128(
                    output.as_mut_ptr().add(i).cast(),
                    _mm_unpacklo_epi8(bytes, zero),
                );
                _mm_storeu_si128(
                    output.as_mut_ptr().add(i + 8).cast(),
                    _mm_unpackhi_epi8(bytes, zero),
                );
            }
            i += 16;
        }
    }
    for (index, &byte) in input.iter().enumerate().skip(i) {
        if byte >= 128 {
            return false;
        }
        output[index] = u16::from(byte);
    }
    output[input.len()] = 0;
    true
}

/// Widens ASCII into a caller-owned UTF-16 buffer.
///
/// # Safety
/// Input must cover length readable bytes; output must cover capacity writable,
/// aligned u16 values. The two regions must not overlap.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn sf_ascii_widen(
    input: *const u8,
    length: u32,
    output: *mut u16,
    capacity: u32,
) -> u8 {
    if input.is_null()
        || output.is_null()
        || length > 4096
        || capacity <= length
        || output as usize % std::mem::align_of::<u16>() != 0
    {
        return 0;
    }
    catch_unwind(AssertUnwindSafe(|| {
        // The native adapter owns disjoint readable input and writable malloc
        // output for these exact lengths. Neither allocation is retained by Rust.
        let input = unsafe { std::slice::from_raw_parts(input, length as usize) };
        let output = unsafe { std::slice::from_raw_parts_mut(output, capacity as usize) };
        u8::from(widen_ascii(input, output))
    }))
    .unwrap_or(0)
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn simd_and_tail_match_ascii_at_every_boundary() {
        for len in 0..=4096 {
            let input: Vec<u8> = (0..len).map(|i| (i % 127 + 1) as u8).collect();
            let mut out = vec![0xffff; len + 2];
            assert!(widen_ascii(&input, &mut out[..len + 1]));
            assert_eq!(
                out[..len],
                input.iter().map(|&b| u16::from(b)).collect::<Vec<_>>()
            );
            assert_eq!(out[len], 0);
            assert_eq!(out[len + 1], 0xffff);
        }
    }
    #[test]
    fn non_ascii_and_insufficient_output_are_rejected() {
        for pos in 0..64 {
            let mut input = [b'a'; 64];
            input[pos] = 0x80;
            assert!(!widen_ascii(&input, &mut [0; 65]));
        }
        assert!(!widen_ascii(b"abc", &mut [0; 3]));
    }
}

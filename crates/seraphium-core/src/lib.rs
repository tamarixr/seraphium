mod timing;

use std::panic::{AssertUnwindSafe, catch_unwind};
use std::sync::Mutex;
use std::sync::atomic::{AtomicBool, Ordering};
pub use timing::FrameStats;
use timing::Recorder;

static ACTIVE: AtomicBool = AtomicBool::new(false);
static RECORDER: Mutex<Recorder> = Mutex::new(Recorder::new());

fn boundary<T>(fallback: T, f: impl FnOnce() -> T) -> T {
    match catch_unwind(AssertUnwindSafe(f)) {
        Ok(value) => value,
        Err(_) => {
            ACTIVE.store(false, Ordering::Release);
            fallback
        }
    }
}

fn eligible(supported: u8, enabled: u8, safe_mode: u8, record: u8) -> bool {
    supported == 1 && enabled == 1 && safe_mode == 0 && record == 1
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_initialize(supported: u8, enabled: u8, safe_mode: u8, record: u8) -> u8 {
    ACTIVE.store(false, Ordering::Release);
    boundary(0, || {
        let Ok(mut recorder) = RECORDER.lock() else {
            return 0;
        };
        *recorder = Recorder::new();
        let active = eligible(supported, enabled, safe_mode, record);
        ACTIVE.store(active, Ordering::Release);
        u8::from(active)
    })
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_is_active() -> u8 {
    u8::from(ACTIVE.load(Ordering::Acquire))
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_disable() {
    ACTIVE.store(false, Ordering::Release);
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_record_frame(interval_ns: u64, draw_ns: u64) -> u8 {
    if sf_is_active() == 0 || interval_ns == 0 {
        return 0;
    }
    boundary(0, || {
        let Ok(mut recorder) = RECORDER.lock() else {
            sf_disable();
            return 0;
        };
        u8::from(recorder.record(interval_ns, draw_ns))
    })
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_frame_stats() -> FrameStats {
    boundary(FrameStats::default(), || {
        RECORDER.lock().map_or_else(
            |_| {
                sf_disable();
                FrameStats::default()
            },
            |r| r.stats(),
        )
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn safety_precedes_preferences() {
        assert!(eligible(1, 1, 0, 1));
        assert!(!eligible(0, 1, 0, 1));
        assert!(!eligible(1, 0, 0, 1));
        assert!(!eligible(1, 1, 1, 1));
        assert!(!eligible(1, 1, 0, 0));
        assert!(!eligible(2, 1, 0, 1));
    }

    #[test]
    fn panic_is_contained() {
        assert_eq!(boundary(7, || panic!("test panic")), 7);
        assert_eq!(sf_is_active(), 0);
    }
}

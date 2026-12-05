#[cfg(windows)]
mod menu;
mod performance;
#[cfg(windows)]
mod streaming;
mod timing;

use std::panic::{AssertUnwindSafe, catch_unwind};
use std::sync::atomic::{AtomicBool, AtomicU8, AtomicU64, Ordering};
use std::sync::{Mutex, TryLockError};
pub use timing::FrameStats;
use timing::Recorder;

#[repr(u8)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RecordingStatus {
    Active = 0,
    Unsupported = 1,
    Disabled = 2,
    SafeMode = 3,
    NotRequested = 4,
    Quarantined = 5,
}

fn status(supported: u8, enabled: u8, safe_mode: u8, record: u8) -> RecordingStatus {
    if supported != 1 {
        RecordingStatus::Unsupported
    } else if safe_mode != 0 {
        RecordingStatus::SafeMode
    } else if enabled != 1 {
        RecordingStatus::Disabled
    } else if record != 1 {
        RecordingStatus::NotRequested
    } else {
        RecordingStatus::Active
    }
}

struct Runtime {
    session: AtomicU64,
    status: AtomicU8,
    faulted: AtomicBool,
    dropped: AtomicU64,
    recorder: Mutex<Recorder>,
}

impl Runtime {
    const fn new() -> Self {
        Self {
            session: AtomicU64::new(0),
            status: AtomicU8::new(RecordingStatus::Disabled as u8),
            faulted: AtomicBool::new(false),
            dropped: AtomicU64::new(0),
            recorder: Mutex::new(Recorder::new()),
        }
    }

    fn disable(&self) {
        self.session.fetch_and(!1, Ordering::AcqRel);
    }

    fn quarantine(&self) {
        self.faulted.store(true, Ordering::Release);
        self.disable();
        self.status
            .store(RecordingStatus::Quarantined as u8, Ordering::Release);
    }

    fn boundary<T>(&self, fallback: T, f: impl FnOnce() -> T) -> T {
        match catch_unwind(AssertUnwindSafe(f)) {
            Ok(value) => value,
            Err(_) => {
                self.quarantine();
                fallback
            }
        }
    }

    fn configure(&self, supported: u8, enabled: u8, safe: u8, record: u8) -> u8 {
        self.disable();
        self.boundary(0, || {
            let requested = status(supported, enabled, safe, record);
            let Ok(mut recorder) = self.recorder.try_lock() else {
                self.quarantine();
                return 0;
            };
            *recorder = Recorder::new();
            self.dropped.store(0, Ordering::Release);
            let effective = if self.faulted.load(Ordering::Acquire) {
                RecordingStatus::Quarantined
            } else {
                requested
            };
            self.status.store(effective as u8, Ordering::Release);
            let active = effective == RecordingStatus::Active;
            let next = (self.session.load(Ordering::Acquire) & !1).wrapping_add(2);
            self.session
                .store(next | u64::from(active), Ordering::Release);
            u8::from(active)
        })
    }

    fn record(&self, session: u64, interval: u64, draw: u64) -> (bool, FrameStats) {
        if session & 1 == 0 || interval == 0 {
            return (false, FrameStats::default());
        }
        let mut recorder = match self.recorder.try_lock() {
            Ok(guard) => guard,
            Err(TryLockError::WouldBlock) => {
                self.dropped.fetch_add(1, Ordering::Relaxed);
                return (false, FrameStats::default());
            }
            Err(TryLockError::Poisoned(_)) => {
                self.quarantine();
                return (false, FrameStats::default());
            }
        };
        if self.session.load(Ordering::Acquire) != session {
            return (false, FrameStats::default());
        }
        if recorder.record(interval, draw) {
            (true, recorder.stats())
        } else {
            (false, FrameStats::default())
        }
    }

    fn snapshot(&self) -> Option<FrameStats> {
        match self.recorder.try_lock() {
            Ok(r) => Some(r.stats()),
            Err(TryLockError::WouldBlock) => None,
            Err(TryLockError::Poisoned(_)) => {
                self.quarantine();
                None
            }
        }
    }
}

static RUNTIME: Runtime = Runtime::new();

#[unsafe(no_mangle)]
pub extern "C" fn sf_initialize(supported: u8, enabled: u8, safe_mode: u8, record: u8) -> u8 {
    RUNTIME.configure(supported, enabled, safe_mode, record)
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_recording_status() -> u8 {
    RUNTIME.status.load(Ordering::Acquire)
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_dropped_samples() -> u64 {
    RUNTIME.dropped.load(Ordering::Acquire)
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_session() -> u64 {
    RUNTIME.session.load(Ordering::Acquire)
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_is_active() -> u8 {
    (sf_session() & 1) as u8
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_disable() {
    RUNTIME.disable();
    if !RUNTIME.faulted.load(Ordering::Acquire) {
        RUNTIME
            .status
            .store(RecordingStatus::Disabled as u8, Ordering::Release);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_record_frame(interval_ns: u64, draw_ns: u64) -> u8 {
    RUNTIME.boundary(0, || {
        u8::from(RUNTIME.record(sf_session(), interval_ns, draw_ns).0)
    })
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_record_frame_report(
    session: u64,
    interval_ns: u64,
    draw_ns: u64,
) -> FrameStats {
    RUNTIME.boundary(FrameStats::default(), || {
        RUNTIME.record(session, interval_ns, draw_ns).1
    })
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_frame_stats() -> FrameStats {
    RUNTIME.boundary(FrameStats::default(), || {
        RUNTIME.snapshot().unwrap_or_default()
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn safety_precedes_preferences_and_rejects_noncanonical_values() {
        assert_eq!(status(1, 1, 0, 1), RecordingStatus::Active);
        assert_eq!(status(0, 1, 0, 1), RecordingStatus::Unsupported);
        assert_eq!(status(1, 0, 0, 1), RecordingStatus::Disabled);
        assert_eq!(status(1, 1, 1, 1), RecordingStatus::SafeMode);
        assert_eq!(status(1, 1, 0, 0), RecordingStatus::NotRequested);
        assert_eq!(status(2, 1, 0, 1), RecordingStatus::Unsupported);
        assert_eq!(status(1, 1, 2, 1), RecordingStatus::SafeMode);
    }

    #[test]
    fn panic_quarantine_cannot_be_cleared_by_settings() {
        let r = Runtime::new();
        assert_eq!(r.configure(1, 1, 0, 1), 1);
        assert_eq!(r.boundary(7, || panic!("test panic")), 7);
        assert_eq!(r.session.load(Ordering::Acquire) & 1, 0);
        assert_eq!(r.configure(1, 1, 0, 1), 0);
        assert_eq!(
            r.status.load(Ordering::Acquire),
            RecordingStatus::Quarantined as u8
        );
    }

    #[test]
    fn disabled_samples_and_previous_sessions_are_not_recorded() {
        let r = Runtime::new();
        r.configure(1, 1, 0, 1);
        let old = r.session.load(Ordering::Acquire);
        r.record(old, 10, 5);
        r.disable();
        assert_eq!(r.record(old, 1000, 500), (false, FrameStats::default()));
        r.configure(1, 1, 0, 1);
        assert_eq!(r.record(old, 1000, 500), (false, FrameStats::default()));
        assert_eq!(r.snapshot().unwrap(), FrameStats::default());
    }

    #[test]
    fn contended_recorder_returns_immediately_without_quarantine() {
        let r = Runtime::new();
        r.configure(1, 1, 0, 1);
        let guard = r.recorder.lock().unwrap();
        assert_eq!(
            r.record(r.session.load(Ordering::Acquire), 10, 5),
            (false, FrameStats::default())
        );
        assert!(r.snapshot().is_none());
        assert_eq!(r.dropped.load(Ordering::Acquire), 1);
        assert!(!r.faulted.load(Ordering::Acquire));
        drop(guard);
    }

    #[test]
    fn poisoned_mutex_disables_feature() {
        let r = Runtime::new();
        r.configure(1, 1, 0, 1);
        let _ = catch_unwind(AssertUnwindSafe(|| {
            let _guard = r.recorder.lock().unwrap();
            panic!("poison");
        }));
        assert!(r.snapshot().is_none());
        assert!(r.faulted.load(Ordering::Acquire));
        assert_eq!(r.session.load(Ordering::Acquire) & 1, 0);
    }

    #[test]
    fn c_layout_is_stable() {
        assert_eq!(std::mem::size_of::<FrameStats>(), 48);
        assert_eq!(std::mem::align_of::<FrameStats>(), 8);
        assert_eq!(std::mem::offset_of!(FrameStats, mean_draw_ns), 40);
    }
}

#[cfg(windows)]
mod sprites;

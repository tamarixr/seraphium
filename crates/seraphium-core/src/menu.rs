use seraphium_gl::Renderer;
use seraphium_render::CommandQueue;
use seraphium_ui::{Control, Input, Layout, Menu, Preferences};
use std::panic::{AssertUnwindSafe, catch_unwind};
use std::sync::{
    Mutex, TryLockError,
    atomic::{AtomicBool, Ordering},
};
use std::time::{Duration, Instant};

const CAPACITY: usize = 8192;
static MENU: Mutex<Option<Host>> = Mutex::new(None);
static OPEN: AtomicBool = AtomicBool::new(false);
static FAILED: AtomicBool = AtomicBool::new(false);
static DIRTY: AtomicBool = AtomicBool::new(false);
static ALLOWED: AtomicBool = AtomicBool::new(false);

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct MenuFrame {
    pub flags: u32,
    pub preferences: u32,
    pub changed: u32,
    pub batches: u32,
}
#[repr(C)]
pub struct MenuError {
    pub bytes: [u8; 256],
}

struct Host {
    menu: Menu,
    preferences: Preferences,
    allowed: bool,
    changed: u32,
    layout: Option<Layout>,
    renderer: Option<Renderer>,
    queue: CommandQueue,
    error: String,
    metrics: [String; 4],
    last_metrics: Option<Instant>,
}

impl Host {
    fn new() -> Result<Self, String> {
        Ok(Self {
            menu: Menu::default(),
            preferences: Preferences::default(),
            allowed: false,
            changed: 0,
            layout: None,
            renderer: None,
            queue: CommandQueue::new(CAPACITY).map_err(|e| format!("UI queue: {e:?}"))?,
            error: String::new(),
            metrics: std::array::from_fn(|_| "unavailable".into()),
            last_metrics: None,
        })
    }

    fn input(&mut self, input: Input) -> bool {
        let layout = self
            .layout
            .or_else(|| Layout::new(1920.0, 1080.0, 1.0))
            .unwrap();
        let response = self.menu.input(input, &layout, &mut self.preferences);
        if let Some(control) = response.changed {
            DIRTY.store(true, Ordering::Release);
            self.changed |= match control {
                Control::Enabled => 1,
                Control::SafeMode => 2,
                Control::Recording => 4,
                Control::AsciiText => 8,
                Control::GeometryStreaming => 16,
                Control::SpriteRenderer => 32,
                Control::TriggerRemaps => 64,
            };
        }
        OPEN.store(self.menu.is_open(), Ordering::Release);
        response.consumed
    }

    fn fail(&mut self, error: String) {
        self.error = error;
        self.input(Input::Close);
        FAILED.store(true, Ordering::Release);
    }

    fn frame(&mut self, width: i32, height: i32, scale: f32) -> Result<u32, String> {
        if !self.allowed || !self.menu.is_open() {
            return Ok(0);
        }
        let layout =
            Layout::new(width as f32, height as f32, scale).ok_or("invalid menu dimensions")?;
        self.layout = Some(layout);
        if self.renderer.is_none() {
            self.renderer = Some(Renderer::new(CAPACITY)?);
        }
        let renderer = self.renderer.as_mut().unwrap();
        if !renderer.is_current() {
            return Err("menu context or render thread changed; restart required".into());
        }
        if self
            .last_metrics
            .is_none_or(|last| last.elapsed() >= Duration::from_millis(250))
        {
            let stats = super::RUNTIME.snapshot().unwrap_or_default();
            if stats.samples > 0 && stats.mean_interval_ns > 0 {
                self.metrics[0] = format!("{:.0} fps", 1e9 / stats.mean_interval_ns as f64);
                self.metrics[1] = format!("{:.2} ms", stats.mean_interval_ns as f64 / 1e6);
                self.metrics[2] = format!("{:.2} ms", stats.mean_draw_ns as f64 / 1e6);
            } else {
                for metric in &mut self.metrics[..3] {
                    *metric = "unavailable".into();
                }
            }
            self.metrics[3] = match super::sf_recording_status() {
                0 => "Recording locally  /  CPU observations, not GPU timings",
                1 => "Unsupported game version",
                2 => "Seraphium is disabled",
                3 => "Safe mode is active",
                4 => "Frame recording is off",
                _ => "Recording quarantined until restart",
            }
            .into();
            self.last_metrics = Some(Instant::now());
        }
        self.queue.begin(renderer.generation());
        self.menu
            .paint_complete(
                &layout,
                self.preferences,
                &mut self.queue,
                renderer.key(width, height),
                renderer.font(),
                std::array::from_fn(|i| self.metrics[i].as_str()),
            )
            .map_err(|e| format!("UI commands: {e:?}"))?;
        renderer.draw(width, height, &self.queue).map(|n| n as u32)
    }

    fn result(&self, batches: u32) -> MenuFrame {
        MenuFrame {
            flags: u32::from(self.menu.is_open())
                | (u32::from(FAILED.load(Ordering::Acquire)) << 1),
            preferences: u32::from(self.preferences.enabled)
                | (u32::from(self.preferences.safe_mode) << 1)
                | (u32::from(self.preferences.recording) << 2)
                | (u32::from(self.preferences.ascii_text) << 3)
                | (u32::from(self.preferences.geometry_streaming) << 4)
                | (u32::from(self.preferences.sprite_renderer) << 5)
                | (u32::from(self.preferences.trigger_remaps) << 6),
            changed: self.changed,
            batches,
        }
    }
}

fn boundary<T>(fallback: T, f: impl FnOnce() -> T) -> T {
    match catch_unwind(AssertUnwindSafe(f)) {
        Ok(value) => value,
        Err(_) => {
            OPEN.store(false, Ordering::Release);
            FAILED.store(true, Ordering::Release);
            fallback
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_menu_configure(
    supported: u8,
    forced_safe: u8,
    enabled: u8,
    safe: u8,
    record: u8,
    ascii_text: u8,
    geometry_streaming: u8,
    sprite_renderer: u8,
    trigger_remaps: u8,
) {
    ALLOWED.store(
        supported == 1 && forced_safe == 0 && safe == 0,
        Ordering::Release,
    );
    boundary((), || {
        let Ok(mut guard) = MENU.try_lock() else {
            return;
        };
        if guard.is_none() {
            match Host::new() {
                Ok(host) => *guard = Some(host),
                Err(_) => {
                    FAILED.store(true, Ordering::Release);
                    return;
                }
            }
        }
        let host = guard.as_mut().unwrap();
        host.allowed = supported == 1 && forced_safe == 0 && safe == 0;
        host.preferences = Preferences {
            enabled: enabled == 1,
            safe_mode: safe != 0,
            recording: record == 1,
            ascii_text: ascii_text == 1,
            geometry_streaming: geometry_streaming == 1,
            sprite_renderer: sprite_renderer == 1,
            trigger_remaps: trigger_remaps == 1,
        };
        host.last_metrics = None;
        if !host.allowed {
            host.input(Input::Close);
        }
    });
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_menu_is_open() -> u8 {
    u8::from(
        ALLOWED.load(Ordering::Acquire)
            && OPEN.load(Ordering::Acquire)
            && !FAILED.load(Ordering::Acquire),
    )
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_menu_toggle() -> u8 {
    if FAILED.load(Ordering::Acquire) || !ALLOWED.load(Ordering::Acquire) {
        return 0;
    }
    boundary(0, || {
        let Ok(mut guard) = MENU.try_lock() else {
            return 0;
        };
        let Some(host) = guard.as_mut() else {
            return 0;
        };
        if host.allowed {
            host.input(Input::ToggleMenu);
        }
        sf_menu_is_open()
    })
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_menu_event(kind: u32, x: f32, y: f32) -> u8 {
    boundary(0, || {
        let input = match kind {
            1 => Input::Next,
            2 => Input::Previous,
            3 => Input::Activate,
            4 => Input::Close,
            5 => Input::Click { x, y },
            6 => Input::Pointer { x, y },
            _ => return 0,
        };
        let Ok(mut guard) = MENU.try_lock() else {
            return 0;
        };
        guard.as_mut().map_or(0, |h| u8::from(h.input(input)))
    })
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_menu_frame(width: i32, height: i32, scale: f32) -> MenuFrame {
    if !OPEN.load(Ordering::Acquire) && !DIRTY.load(Ordering::Acquire) {
        return MenuFrame {
            flags: u32::from(FAILED.load(Ordering::Acquire)) << 1,
            ..MenuFrame::default()
        };
    }
    boundary(
        MenuFrame {
            flags: 2,
            ..MenuFrame::default()
        },
        || {
            let mut guard = match MENU.try_lock() {
                Ok(guard) => guard,
                Err(TryLockError::WouldBlock) => return MenuFrame::default(),
                Err(TryLockError::Poisoned(_)) => {
                    OPEN.store(false, Ordering::Release);
                    DIRTY.store(false, Ordering::Release);
                    FAILED.store(true, Ordering::Release);
                    return MenuFrame {
                        flags: 2,
                        ..MenuFrame::default()
                    };
                }
            };
            let Some(host) = guard.as_mut() else {
                return MenuFrame::default();
            };
            if !ALLOWED.load(Ordering::Acquire) {
                host.input(Input::Close);
            }
            let batches = if FAILED.load(Ordering::Acquire) {
                0
            } else {
                match host.frame(width, height, scale) {
                    Ok(batches) => batches,
                    Err(e) => {
                        host.fail(e);
                        0
                    }
                }
            };
            let result = host.result(batches);
            host.changed = 0;
            DIRTY.store(false, Ordering::Release);
            result
        },
    )
}

fn error_bytes(message: &str) -> MenuError {
    let mut result = MenuError { bytes: [0; 256] };
    for (out, byte) in result.bytes[..255].iter_mut().zip(message.bytes()) {
        *out = byte;
    }
    result
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_menu_error() -> MenuError {
    let fallback = "menu state unavailable; restart required";
    boundary(error_bytes(fallback), || {
        if let Ok(guard) = MENU.try_lock() {
            if let Some(host) = guard.as_ref() {
                if !host.error.is_empty() {
                    return error_bytes(&host.error);
                }
            }
        }
        error_bytes(fallback)
    })
}

#[unsafe(no_mangle)]
pub extern "C" fn sf_menu_release() {
    boundary((), || {
        if let Ok(mut guard) = MENU.try_lock() {
            if let Some(host) = guard.as_mut() {
                host.input(Input::Close);
                host.renderer = None;
                host.layout = None;
            }
        }
    });
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn host_controls_are_real_preferences_and_safety_closes_the_menu() {
        let mut host = Host::new().unwrap();
        host.allowed = true;
        host.input(Input::ToggleMenu);
        host.input(Input::Next);
        host.input(Input::Activate);
        assert!(host.preferences.safe_mode);
        assert_eq!(host.changed, 2);
        host.allowed = false;
        host.input(Input::Close);
        assert!(!host.menu.is_open());
    }
    #[test]
    fn frame_and_error_layouts_are_explicit() {
        assert_eq!(std::mem::size_of::<MenuFrame>(), 16);
        assert_eq!(std::mem::size_of::<MenuError>(), 256);
    }
    #[test]
    fn error_messages_are_bounded_and_nul_terminated() {
        let error = error_bytes(&"x".repeat(1024));
        assert!(error.bytes[..255].iter().all(|&b| b == b'x'));
        assert_eq!(error.bytes[255], 0);
    }
}

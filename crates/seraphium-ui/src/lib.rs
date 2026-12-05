#![forbid(unsafe_code)]

use seraphium_render::{BatchKey, CommandQueue, Quad, QueueError, Rect};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Control {
    Enabled,
    SafeMode,
    Recording,
}

impl Control {
    const ALL: [Self; 3] = [Self::Enabled, Self::SafeMode, Self::Recording];
    pub fn label(self) -> &'static str {
        match self {
            Self::Enabled => "enable seraphium",
            Self::SafeMode => "safe mode",
            Self::Recording => "record frame timings",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Preferences {
    pub enabled: bool,
    pub safe_mode: bool,
    pub recording: bool,
}

impl Default for Preferences {
    fn default() -> Self {
        Self {
            enabled: true,
            safe_mode: false,
            recording: false,
        }
    }
}

impl Preferences {
    pub fn value(self, control: Control) -> bool {
        match control {
            Control::Enabled => self.enabled,
            Control::SafeMode => self.safe_mode,
            Control::Recording => self.recording,
        }
    }

    fn toggle(&mut self, control: Control) {
        match control {
            Control::Enabled => self.enabled = !self.enabled,
            Control::SafeMode => self.safe_mode = !self.safe_mode,
            Control::Recording => self.recording = !self.recording,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Input {
    ToggleMenu,
    Close,
    Next,
    Previous,
    Activate,
    Click { x: f32, y: f32 },
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Response {
    pub consumed: bool,
    pub changed: Option<Control>,
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Layout {
    pub panel: Rect,
    pub rows: [Rect; 3],
    pub scale: f32,
}

impl Layout {
    pub fn new(width: f32, height: f32, scale: f32) -> Option<Self> {
        if ![width, height, scale].into_iter().all(f32::is_finite)
            || width <= 0.0
            || height <= 0.0
            || scale <= 0.0
        {
            return None;
        }
        let scale = scale.min(width / 440.0).min(height / 260.0);
        let panel = Rect {
            x: (width - 440.0 * scale) / 2.0,
            y: (height - 260.0 * scale) / 2.0,
            width: 440.0 * scale,
            height: 260.0 * scale,
        };
        if !panel.valid() || scale <= 0.0 {
            return None;
        }
        let rows = std::array::from_fn(|i| Rect {
            x: panel.x + 20.0 * scale,
            y: panel.y + (70.0 + i as f32 * 52.0) * scale,
            width: panel.width - 40.0 * scale,
            height: 44.0 * scale,
        });
        Some(Self { panel, rows, scale })
    }
}

#[derive(Default)]
pub struct Menu {
    open: bool,
    focus: usize,
}

impl Menu {
    pub fn is_open(&self) -> bool {
        self.open
    }
    pub fn focused(&self) -> Control {
        Control::ALL[self.focus]
    }

    pub fn input(
        &mut self,
        input: Input,
        layout: &Layout,
        preferences: &mut Preferences,
    ) -> Response {
        if input == Input::ToggleMenu {
            self.open = !self.open;
            return Response {
                consumed: true,
                changed: None,
            };
        }
        if !self.open {
            return Response::default();
        }
        let mut response = Response {
            consumed: true,
            changed: None,
        };
        match input {
            Input::Close => self.open = false,
            Input::Next => self.focus = (self.focus + 1) % Control::ALL.len(),
            Input::Previous => {
                self.focus = (self.focus + Control::ALL.len() - 1) % Control::ALL.len()
            }
            Input::Activate => {
                preferences.toggle(self.focused());
                response.changed = Some(self.focused());
            }
            Input::Click { x, y } => {
                if let Some(index) = layout.rows.iter().position(|row| row.contains(x, y)) {
                    self.focus = index;
                    preferences.toggle(self.focused());
                    response.changed = Some(self.focused());
                } else {
                    response.consumed = layout.panel.contains(x, y);
                }
            }
            Input::ToggleMenu => unreachable!(),
        }
        response
    }

    pub fn paint(
        &self,
        layout: &Layout,
        preferences: Preferences,
        queue: &mut CommandQueue,
        key: BatchKey,
    ) -> Result<(), QueueError> {
        if !self.open {
            return Ok(());
        }
        let mut quads =
            [Quad::solid(layout.panel, [21, 21, 21, 255]).ok_or(QueueError::InvalidGeometry)?; 7];
        for (index, row) in layout.rows.iter().enumerate() {
            let shade = if index == self.focus { 62 } else { 42 };
            quads[1 + index * 2] =
                Quad::solid(*row, [shade, shade, shade, 255]).ok_or(QueueError::InvalidGeometry)?;
            let indicator = Rect {
                x: row.x + row.width - 30.0 * layout.scale,
                y: row.y + 14.0 * layout.scale,
                width: 16.0 * layout.scale,
                height: 16.0 * layout.scale,
            };
            let shade = if preferences.value(Control::ALL[index]) {
                255
            } else {
                100
            };
            quads[2 + index * 2] = Quad::solid(indicator, [shade, shade, shade, 255])
                .ok_or(QueueError::InvalidGeometry)?;
        }
        queue.push_many(key, &quads)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use seraphium_render::Resource;

    #[test]
    fn closed_menu_leaves_input_alone() {
        let mut m = Menu::default();
        let mut p = Preferences::default();
        let l = Layout::new(1920.0, 1080.0, 1.0).unwrap();
        assert_eq!(m.input(Input::Activate, &l, &mut p), Response::default());
        assert_eq!(p, Preferences::default());
    }

    #[test]
    fn focus_wraps_activation_reports_actual_preference_change() {
        let mut m = Menu::default();
        let mut p = Preferences::default();
        let l = Layout::new(1920.0, 1080.0, 1.0).unwrap();
        m.input(Input::ToggleMenu, &l, &mut p);
        m.input(Input::Previous, &l, &mut p);
        assert_eq!(m.focused(), Control::Recording);
        assert_eq!(
            m.input(Input::Activate, &l, &mut p).changed,
            Some(Control::Recording)
        );
        assert!(p.recording);
        m.input(Input::Next, &l, &mut p);
        assert_eq!(m.focused(), Control::Enabled);
        m.input(Input::Close, &l, &mut p);
        assert!(!m.is_open());
    }

    #[test]
    fn dpi_layout_and_hit_testing_agree_at_edges() {
        for (w, h, dpi) in [
            (1920.0, 1080.0, 1.0),
            (3840.0, 2160.0, 2.0),
            (3440.0, 1440.0, 1.25),
            (320.0, 200.0, 1.0),
        ] {
            let l = Layout::new(w, h, dpi).unwrap();
            assert!(l.panel.x >= 0.0 && l.panel.x + l.panel.width <= w);
            assert!(l.panel.y >= 0.0 && l.panel.y + l.panel.height <= h);
            let mut m = Menu::default();
            let mut p = Preferences::default();
            m.input(Input::ToggleMenu, &l, &mut p);
            let r = l.rows[1];
            assert_eq!(
                m.input(Input::Click { x: r.x, y: r.y }, &l, &mut p).changed,
                Some(Control::SafeMode)
            );
            assert!(p.safe_mode);
            assert_eq!(
                m.input(
                    Input::Click {
                        x: r.x + r.width,
                        y: r.y
                    },
                    &l,
                    &mut p
                )
                .changed,
                None
            );
            assert!(
                !m.input(
                    Input::Click {
                        x: f32::NAN,
                        y: 0.0
                    },
                    &l,
                    &mut p
                )
                .consumed
            );
        }
        assert!(Layout::new(f32::NAN, 1080.0, 1.0).is_none());
        assert!(Layout::new(1920.0, 0.0, 1.0).is_none());
    }

    #[test]
    fn menu_surfaces_batch_into_one_ordered_command() {
        let resource = Resource {
            id: 1,
            generation: 1,
        };
        let key = BatchKey {
            pipeline: resource,
            texture: resource,
            target: resource,
            uniforms: resource,
            sampler: 0,
            blend: 0,
            scissor: [0, 0, 1920, 1080],
            stencil: 0,
        };
        let mut q = CommandQueue::new(7).unwrap();
        q.begin(1);
        let l = Layout::new(1920.0, 1080.0, 1.0).unwrap();
        let mut m = Menu::default();
        let mut p = Preferences::default();
        m.paint(&l, p, &mut q, key).unwrap();
        assert!(q.quads().is_empty());
        m.input(Input::ToggleMenu, &l, &mut p);
        m.paint(&l, p, &mut q, key).unwrap();
        assert_eq!(q.quads().len(), 7);
        assert_eq!(q.batches().len(), 1);
        assert_eq!(q.batches()[0].quads, 0..7);
        let mut small = CommandQueue::new(6).unwrap();
        small.begin(1);
        assert_eq!(m.paint(&l, p, &mut small, key), Err(QueueError::Capacity));
        assert!(small.quads().is_empty());
        let mut invalid = l;
        invalid.rows[2].width = -1.0;
        q.begin(1);
        assert_eq!(
            m.paint(&invalid, p, &mut q, key),
            Err(QueueError::InvalidGeometry)
        );
        assert!(q.quads().is_empty());
    }
}

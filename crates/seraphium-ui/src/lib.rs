#![forbid(unsafe_code)]

use seraphium_render::{BatchKey, CommandQueue, Font, Quad, QueueError, Rect};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Control {
    Enabled,
    SafeMode,
    Recording,
    AsciiText,
    GeometryStreaming,
    SpriteRenderer,
    TriggerRemaps,
}

impl Control {
    const ALL: [Self; 7] = [
        Self::Enabled,
        Self::SafeMode,
        Self::Recording,
        Self::AsciiText,
        Self::GeometryStreaming,
        Self::SpriteRenderer,
        Self::TriggerRemaps,
    ];
    pub fn label(self) -> &'static str {
        match self {
            Self::Enabled => "enable seraphium",
            Self::SafeMode => "safe mode",
            Self::Recording => "record frame timings",
            Self::AsciiText => "faster ASCII text",
            Self::GeometryStreaming => "geometry streaming",
            Self::SpriteRenderer => "Rust sprite renderer",
            Self::TriggerRemaps => "faster trigger remaps",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Preferences {
    pub enabled: bool,
    pub safe_mode: bool,
    pub recording: bool,
    pub ascii_text: bool,
    pub geometry_streaming: bool,
    pub sprite_renderer: bool,
    pub trigger_remaps: bool,
}

impl Default for Preferences {
    fn default() -> Self {
        Self {
            enabled: true,
            safe_mode: false,
            recording: false,
            ascii_text: true,
            geometry_streaming: false,
            sprite_renderer: false,
            trigger_remaps: false,
        }
    }
}

impl Preferences {
    pub fn value(self, control: Control) -> bool {
        match control {
            Control::Enabled => self.enabled,
            Control::SafeMode => self.safe_mode,
            Control::Recording => self.recording,
            Control::AsciiText => self.ascii_text,
            Control::GeometryStreaming => self.geometry_streaming,
            Control::SpriteRenderer => self.sprite_renderer,
            Control::TriggerRemaps => self.trigger_remaps,
        }
    }

    fn toggle(&mut self, control: Control) {
        match control {
            Control::Enabled => self.enabled = !self.enabled,
            Control::SafeMode => self.safe_mode = !self.safe_mode,
            Control::Recording => self.recording = !self.recording,
            Control::AsciiText => self.ascii_text = !self.ascii_text,
            Control::GeometryStreaming => self.geometry_streaming = !self.geometry_streaming,
            Control::SpriteRenderer => self.sprite_renderer = !self.sprite_renderer,
            Control::TriggerRemaps => self.trigger_remaps = !self.trigger_remaps,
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
    Pointer { x: f32, y: f32 },
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Response {
    pub consumed: bool,
    pub changed: Option<Control>,
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Layout {
    pub panel: Rect,
    pub rows: [Rect; 7],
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
        let scale = scale.min(width / 760.0).min(height / 888.0);
        let panel = Rect {
            x: (width - 720.0 * scale) / 2.0,
            y: (height - 848.0 * scale) / 2.0,
            width: 720.0 * scale,
            height: 848.0 * scale,
        };
        if !panel.valid() || scale <= 0.0 {
            return None;
        }
        let rows = std::array::from_fn(|i| Rect {
            x: panel.x + 32.0 * scale,
            y: panel.y + (194.0 + i as f32 * 82.0) * scale,
            width: panel.width - 64.0 * scale,
            height: 70.0 * scale,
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
                let close = Rect {
                    x: layout.panel.x + layout.panel.width - 62.0 * layout.scale,
                    y: layout.panel.y + 24.0 * layout.scale,
                    width: 32.0 * layout.scale,
                    height: 32.0 * layout.scale,
                };
                if close.contains(x, y) {
                    self.open = false;
                } else if let Some(index) = layout.rows.iter().position(|row| row.contains(x, y)) {
                    self.focus = index;
                    preferences.toggle(self.focused());
                    response.changed = Some(self.focused());
                } else {
                    response.consumed = layout.panel.contains(x, y);
                }
            }
            Input::Pointer { x, y } => {
                if let Some(i) = layout.rows.iter().position(|row| row.contains(x, y)) {
                    self.focus = i;
                }
                response.consumed = layout.panel.contains(x, y);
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
            [Quad::solid(layout.panel, [21, 21, 21, 255]).ok_or(QueueError::InvalidGeometry)?; 15];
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

    pub fn paint_complete(
        &self,
        layout: &Layout,
        preferences: Preferences,
        queue: &mut CommandQueue,
        key: BatchKey,
        font: &Font,
        info: [&str; 4],
    ) -> Result<(), QueueError> {
        if !self.open {
            return Ok(());
        }
        let s = layout.scale;
        let p = layout.panel;
        let rect = |x: f32, y: f32, w: f32, h: f32| Rect {
            x: p.x + x * s,
            y: p.y + y * s,
            width: w * s,
            height: h * s,
        };
        let mut fill = |r: Rect, radius: f32, color| {
            queue.push(
                key,
                Quad::rounded(r, radius * s, color).ok_or(QueueError::InvalidGeometry)?,
            )
        };
        fill(
            Rect {
                x: 0.0,
                y: 0.0,
                width: key.scissor[2] as f32,
                height: key.scissor[3] as f32,
            },
            0.0,
            [0, 0, 0, 105],
        )?;
        fill(rect(-7.0, 5.0, 734.0, 858.0), 27.0, [0, 0, 0, 70])?;
        fill(p, 22.0, [63, 63, 63, 255])?;
        fill(rect(1.0, 1.0, 718.0, 846.0), 21.0, [21, 21, 21, 255])?;
        fill(rect(32.0, 105.0, 656.0, 65.0), 12.0, [30, 30, 30, 255])?;
        fill(rect(658.0, 24.0, 32.0, 32.0), 9.0, [42, 42, 42, 255])?;
        for (i, row) in layout.rows.iter().enumerate() {
            let shade = if i == self.focus {
                [53, 53, 53, 255]
            } else {
                [34, 34, 34, 255]
            };
            fill(*row, 12.0, shade)?;
            let on = preferences.value(Control::ALL[i]);
            fill(
                Rect {
                    x: row.x + row.width - 76.0 * s,
                    y: row.y + 21.0 * s,
                    width: 52.0 * s,
                    height: 28.0 * s,
                },
                14.0,
                if on {
                    [223, 223, 223, 255]
                } else {
                    [68, 68, 68, 255]
                },
            )?;
            fill(
                Rect {
                    x: row.x + row.width - if on { 48.0 * s } else { 72.0 * s },
                    y: row.y + 25.0 * s,
                    width: 20.0 * s,
                    height: 20.0 * s,
                },
                10.0,
                if on {
                    [30, 30, 30, 255]
                } else {
                    [207, 207, 207, 255]
                },
            )?;
        }
        let mut text = |x: f32, y: f32, size: f32, value: &str, color| {
            font.text(
                queue,
                key,
                value,
                [p.x + x * s, p.y + y * s],
                size * s,
                color,
            )
        };
        text(32.0, 24.0, 32.0, "seraphium", [245, 245, 245, 255])?;
        text(
            34.0,
            70.0,
            12.0,
            "rendering & performance",
            [142, 142, 142, 255],
        )?;
        text(669.0, 29.0, 19.0, "x", [226, 226, 226, 255])?;
        for (i, label) in ["FRAME RATE", "FRAME TIME", "DRAW CPU"]
            .into_iter()
            .enumerate()
        {
            text(
                49.0 + i as f32 * 218.0,
                114.0,
                10.0,
                label,
                [143, 143, 143, 255],
            )?;
            text(
                49.0 + i as f32 * 218.0,
                134.0,
                18.0,
                info[i],
                [240, 240, 240, 255],
            )?;
        }
        for (i, description) in [
            "Master switch for performance features.",
            "Turn off optimizations and frame recording.",
            "Keep frame timings locally. Nothing gets uploaded.",
            "Speed up Cocos text conversion. Unicode stays original.",
            "Stream large sprite batches through the Rust backend.",
            "Replace atlas and single-sprite draws. Experimental.",
            "Skip empty remap tables. Keep trigger order and timing.",
        ]
        .into_iter()
        .enumerate()
        {
            text(
                51.0,
                205.0 + i as f32 * 82.0,
                18.0,
                Control::ALL[i].label(),
                [231, 231, 231, 255],
            )?;
            text(
                51.0,
                234.0 + i as f32 * 82.0,
                12.0,
                description,
                [150, 150, 150, 255],
            )?;
        }
        text(34.0, 791.0, 12.0, info[3], [155, 155, 155, 255])?;
        text(
            34.0,
            817.0,
            10.0,
            "F10 / ESC CLOSE     TAB / ARROWS NAVIGATE     ENTER / SPACE CHANGE",
            [112, 112, 112, 255],
        )?;
        Ok(())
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
        assert_eq!(m.focused(), Control::TriggerRemaps);
        assert_eq!(
            m.input(Input::Activate, &l, &mut p).changed,
            Some(Control::TriggerRemaps)
        );
        assert!(p.trigger_remaps);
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
        let mut q = CommandQueue::new(15).unwrap();
        q.begin(1);
        let l = Layout::new(1920.0, 1080.0, 1.0).unwrap();
        let mut m = Menu::default();
        let mut p = Preferences::default();
        m.paint(&l, p, &mut q, key).unwrap();
        assert!(q.quads().is_empty());
        m.input(Input::ToggleMenu, &l, &mut p);
        m.paint(&l, p, &mut q, key).unwrap();
        assert_eq!(q.quads().len(), 15);
        assert_eq!(q.batches().len(), 1);
        assert_eq!(q.batches()[0].quads, 0..15);
        let mut small = CommandQueue::new(14).unwrap();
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

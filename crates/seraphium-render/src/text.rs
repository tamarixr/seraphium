use crate::{BatchKey, CommandQueue, Quad, QueueError, Vertex};

#[derive(Clone, Copy, Default, Debug)]
pub struct Glyph {
    pub uv: [f32; 4],
    pub size: [f32; 2],
    pub advance: f32,
}

pub struct Font {
    glyphs: [Glyph; 95],
    nominal_size: f32,
}

impl Font {
    pub fn new(glyphs: [Glyph; 95], nominal_size: f32) -> Option<Self> {
        if !nominal_size.is_finite() || nominal_size <= 0.0 {
            return None;
        }
        if glyphs.iter().any(|g| {
            !g.uv
                .into_iter()
                .chain(g.size)
                .chain([g.advance])
                .all(f32::is_finite)
                || g.uv.iter().any(|v| !(0.0..=1.0).contains(v))
                || g.uv[2] < g.uv[0]
                || g.uv[3] < g.uv[1]
                || g.size.iter().any(|&v| v < 0.0)
                || g.advance < 0.0
        }) {
            return None;
        }
        Some(Self {
            glyphs,
            nominal_size,
        })
    }

    pub fn text(
        &self,
        queue: &mut CommandQueue,
        key: BatchKey,
        text: &str,
        origin: [f32; 2],
        size: f32,
        color: [u8; 4],
    ) -> Result<(), QueueError> {
        if !origin.into_iter().chain([size]).all(f32::is_finite) || size <= 0.0 {
            return Err(QueueError::InvalidGeometry);
        }
        let count = text.chars().filter(|&c| c != '\n').count();
        if count > queue.remaining() {
            return Err(QueueError::Capacity);
        }
        let scale = size / self.nominal_size;
        for emit in [false, true] {
            let [mut x, mut y] = origin;
            for c in text.chars() {
                if c == '\n' {
                    x = origin[0];
                    y += size * 1.4;
                    continue;
                }
                let c = if (' '..='~').contains(&c) { c } else { '?' };
                let g = self.glyphs[c as usize - 32];
                let right = x + g.size[0] * scale;
                let bottom = y + g.size[1] * scale;
                let next = x + g.advance * scale;
                if ![x, y, right, bottom, next].into_iter().all(f32::is_finite) {
                    return Err(QueueError::InvalidGeometry);
                }
                if emit {
                    let positions = [[x, y], [right, y], [right, bottom], [x, bottom]];
                    let [u0, v0, u1, v1] = g.uv;
                    let uv = [[u0, v0], [u1, v0], [u1, v1], [u0, v1]];
                    queue.push(
                        key,
                        Quad {
                            vertices: std::array::from_fn(|i| Vertex {
                                position: positions[i],
                                uv: uv[i],
                                color,
                                shape: [0.0; 4],
                            }),
                        },
                    )?;
                }
                x = next;
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{Rect, Resource};

    fn key() -> BatchKey {
        let r = Resource {
            id: 1,
            generation: 1,
        };
        BatchKey {
            pipeline: r,
            texture: r,
            sampler: 0,
            blend: 1,
            target: r,
            scissor: [0, 0, 100, 100],
            stencil: 0,
            uniforms: r,
        }
    }
    fn glyphs() -> [Glyph; 95] {
        [Glyph {
            uv: [0.0, 0.0, 0.1, 0.1],
            size: [10.0, 20.0],
            advance: 11.0,
        }; 95]
    }
    #[test]
    fn glyph_quads_keep_text_order_line_breaks_and_fallback() {
        let font = Font::new(glyphs(), 20.0).unwrap();
        let mut q = CommandQueue::new(4).unwrap();
        q.begin(1);
        font.text(&mut q, key(), "ab\n\u{2603}", [5.0, 7.0], 20.0, [255; 4])
            .unwrap();
        assert_eq!(q.quads().len(), 3);
        assert_eq!(q.quads()[0].vertices[0].position, [5.0, 7.0]);
        assert_eq!(q.quads()[1].vertices[0].position, [16.0, 7.0]);
        assert_eq!(q.quads()[2].vertices[0].position, [5.0, 35.0]);
        assert_eq!(q.batches().len(), 1);
        assert_eq!(q.quads()[0].vertices[0].shape, [0.0; 4]);
    }
    #[test]
    fn text_rejects_bad_atlases_sizes_and_capacity_before_writing() {
        let mut bad = glyphs();
        bad[0].advance = f32::NAN;
        assert!(Font::new(bad, 20.0).is_none());
        assert!(Font::new(glyphs(), 0.0).is_none());
        let font = Font::new(glyphs(), 20.0).unwrap();
        let mut q = CommandQueue::new(1).unwrap();
        q.begin(1);
        assert_eq!(
            font.text(&mut q, key(), "ab", [0.0, 0.0], 20.0, [255; 4]),
            Err(QueueError::Capacity)
        );
        assert!(q.quads().is_empty());
        assert_eq!(
            font.text(&mut q, key(), "a", [f32::NAN, 0.0], 20.0, [255; 4]),
            Err(QueueError::InvalidGeometry)
        );
        assert!(q.quads().is_empty());
    }
    #[test]
    fn rounded_geometry_is_bounded_and_has_stable_gpu_layout() {
        let q = Quad::rounded(
            Rect {
                x: 0.0,
                y: 0.0,
                width: 20.0,
                height: 10.0,
            },
            100.0,
            [255; 4],
        )
        .unwrap();
        assert_eq!(q.vertices[0].shape, [20.0, 10.0, 5.0, 1.0]);
        assert_eq!(std::mem::size_of::<Vertex>(), 36);
        assert_eq!(std::mem::offset_of!(Vertex, shape), 20);
        assert_eq!(std::mem::size_of::<Quad>(), 144);
    }
}

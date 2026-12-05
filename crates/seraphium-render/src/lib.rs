#![forbid(unsafe_code)]

use std::ops::Range;
mod text;
pub use text::{Font, Glyph};

#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Rect {
    pub x: f32,
    pub y: f32,
    pub width: f32,
    pub height: f32,
}

impl Rect {
    pub fn valid(self) -> bool {
        [
            self.x,
            self.y,
            self.width,
            self.height,
            self.x + self.width,
            self.y + self.height,
        ]
        .into_iter()
        .all(f32::is_finite)
            && self.width >= 0.0
            && self.height >= 0.0
    }

    pub fn contains(self, x: f32, y: f32) -> bool {
        self.valid()
            && x >= self.x
            && y >= self.y
            && x < self.x + self.width
            && y < self.y + self.height
    }

    pub fn intersection(self, other: Self) -> Option<Self> {
        if !self.valid() || !other.valid() {
            return None;
        }
        let x = self.x.max(other.x);
        let y = self.y.max(other.y);
        let right = (self.x + self.width).min(other.x + other.width);
        let bottom = (self.y + self.height).min(other.y + other.height);
        (right > x && bottom > y).then_some(Self {
            x,
            y,
            width: right - x,
            height: bottom - y,
        })
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Resource {
    pub id: u64,
    pub generation: u64,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct BatchKey {
    pub pipeline: Resource,
    pub texture: Resource,
    pub sampler: u64,
    pub blend: u64,
    pub target: Resource,
    pub scissor: [i32; 4],
    pub stencil: u64,
    pub uniforms: Resource,
}

#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Vertex {
    pub position: [f32; 2],
    pub uv: [f32; 2],
    pub color: [u8; 4],
    pub shape: [f32; 4],
}

#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Quad {
    pub vertices: [Vertex; 4],
}

impl Quad {
    pub fn solid(rect: Rect, color: [u8; 4]) -> Option<Self> {
        Self::rounded(rect, 0.0, color)
    }

    pub fn rounded(rect: Rect, radius: f32, color: [u8; 4]) -> Option<Self> {
        if !rect.valid() || !radius.is_finite() || radius < 0.0 {
            return None;
        }
        let radius = radius.min(rect.width / 2.0).min(rect.height / 2.0);
        let positions = [
            [rect.x, rect.y],
            [rect.x + rect.width, rect.y],
            [rect.x + rect.width, rect.y + rect.height],
            [rect.x, rect.y + rect.height],
        ];
        let uvs = [[0.0, 0.0], [1.0, 0.0], [1.0, 1.0], [0.0, 1.0]];
        Some(Self {
            vertices: std::array::from_fn(|i| Vertex {
                position: positions[i],
                uv: uvs[i],
                color,
                shape: [rect.width, rect.height, radius, 1.0],
            }),
        })
    }

    fn valid(self) -> bool {
        self.vertices.iter().all(|v| {
            v.position
                .into_iter()
                .chain(v.uv)
                .chain(v.shape)
                .all(f32::is_finite)
        })
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum QueueError {
    Capacity,
    InvalidGeometry,
    WrongGeneration,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Batch {
    pub key: BatchKey,
    pub quads: Range<usize>,
}

pub trait Backend {
    type Error;
    fn validate(&self, key: &BatchKey, quads: &[Quad]) -> Result<(), Self::Error>;
    fn submit(&mut self, key: &BatchKey, quads: &[Quad]) -> Result<(), Self::Error>;
}

#[derive(Debug, PartialEq, Eq)]
pub enum SubmitError<E> {
    Preflight(E),
    Submission { completed_batches: usize, source: E },
}

pub struct CommandQueue {
    generation: u64,
    limit: usize,
    quads: Vec<Quad>,
    batches: Vec<Batch>,
    barrier: bool,
}

impl CommandQueue {
    pub fn new(limit: usize) -> Result<Self, QueueError> {
        if limit == 0 || limit > 1_000_000 {
            return Err(QueueError::Capacity);
        }
        let mut quads = Vec::new();
        let mut batches = Vec::new();
        quads
            .try_reserve_exact(limit)
            .map_err(|_| QueueError::Capacity)?;
        batches
            .try_reserve_exact(limit)
            .map_err(|_| QueueError::Capacity)?;
        Ok(Self {
            generation: 0,
            limit,
            quads,
            batches,
            barrier: true,
        })
    }

    pub fn begin(&mut self, generation: u64) {
        self.generation = generation;
        self.quads.clear();
        self.batches.clear();
        self.barrier = true;
    }

    pub fn barrier(&mut self) {
        self.barrier = true;
    }

    pub fn push(&mut self, key: BatchKey, quad: Quad) -> Result<(), QueueError> {
        self.push_many(key, std::slice::from_ref(&quad))
    }

    pub fn push_many(&mut self, key: BatchKey, quads: &[Quad]) -> Result<(), QueueError> {
        if quads.len() > self.limit - self.quads.len() {
            return Err(QueueError::Capacity);
        }
        if quads.iter().any(|q| !q.valid()) {
            return Err(QueueError::InvalidGeometry);
        }
        if [key.pipeline, key.texture, key.target, key.uniforms]
            .iter()
            .any(|r| r.generation != self.generation)
        {
            return Err(QueueError::WrongGeneration);
        }
        if quads.is_empty() {
            return Ok(());
        }
        let start = self.quads.len();
        self.quads.extend_from_slice(quads);
        if !self.barrier {
            if let Some(last) = self.batches.last_mut().filter(|b| b.key == key) {
                last.quads.end += quads.len();
                return Ok(());
            }
        }
        self.batches.push(Batch {
            key,
            quads: start..start + quads.len(),
        });
        self.barrier = false;
        Ok(())
    }

    pub fn batches(&self) -> &[Batch] {
        &self.batches
    }
    pub fn quads(&self) -> &[Quad] {
        &self.quads
    }
    pub fn capacity(&self) -> usize {
        self.limit
    }
    pub fn remaining(&self) -> usize {
        self.limit - self.quads.len()
    }

    pub fn execute<B: Backend>(&self, backend: &mut B) -> Result<usize, SubmitError<B::Error>> {
        for batch in &self.batches {
            backend
                .validate(&batch.key, &self.quads[batch.quads.clone()])
                .map_err(SubmitError::Preflight)?;
        }
        for (completed_batches, batch) in self.batches.iter().enumerate() {
            backend
                .submit(&batch.key, &self.quads[batch.quads.clone()])
                .map_err(|source| SubmitError::Submission {
                    completed_batches,
                    source,
                })?;
        }
        Ok(self.batches.len())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    pub fn key(texture: u64) -> BatchKey {
        let resource = Resource {
            id: 1,
            generation: 7,
        };
        BatchKey {
            pipeline: resource,
            texture: Resource {
                id: texture,
                ..resource
            },
            sampler: 1,
            blend: 1,
            target: resource,
            scissor: [0, 0, 100, 100],
            stencil: 0,
            uniforms: resource,
        }
    }

    fn quad() -> Quad {
        Quad::solid(
            Rect {
                x: 0.0,
                y: 0.0,
                width: 10.0,
                height: 10.0,
            },
            [255; 4],
        )
        .unwrap()
    }

    #[test]
    fn adjacent_only_preserves_transparency_order() {
        let mut q = CommandQueue::new(8).unwrap();
        q.begin(7);
        for id in [1, 1, 2, 1, 1, 3, 3] {
            q.push(key(id), quad()).unwrap();
        }
        assert_eq!(
            q.batches()
                .iter()
                .map(|b| (b.key.texture.id, b.quads.clone()))
                .collect::<Vec<_>>(),
            [(1, 0..2), (2, 2..3), (1, 3..5), (3, 5..7)]
        );
    }

    #[test]
    fn every_state_dependency_splits_batches() {
        let a = key(1);
        let mut changes = [a; 8];
        changes[0].pipeline.id += 1;
        changes[1].texture.id += 1;
        changes[2].sampler += 1;
        changes[3].blend += 1;
        changes[4].target.id += 1;
        changes[5].scissor[0] += 1;
        changes[6].stencil += 1;
        changes[7].uniforms.id += 1;
        for b in changes {
            let mut q = CommandQueue::new(2).unwrap();
            q.begin(7);
            q.push(a, quad()).unwrap();
            q.push(b, quad()).unwrap();
            assert_eq!(q.batches().len(), 2);
        }
    }

    #[test]
    fn barriers_and_rejected_commands_do_not_corrupt_queue() {
        let mut q = CommandQueue::new(2).unwrap();
        q.begin(7);
        q.push(key(1), quad()).unwrap();
        q.barrier();
        let mut stale = key(1);
        stale.texture.generation = 6;
        assert_eq!(q.push(stale, quad()), Err(QueueError::WrongGeneration));
        q.push(key(1), quad()).unwrap();
        assert_eq!(q.batches().len(), 2);
        assert_eq!(q.push(key(1), quad()), Err(QueueError::Capacity));
        assert_eq!(q.quads().len(), 2);
        q.begin(8);
        assert!(q.quads().is_empty());
        assert!(q.batches().is_empty());
        assert_eq!(q.capacity(), 2);
        assert_eq!(q.push(key(1), quad()), Err(QueueError::WrongGeneration));
    }

    #[test]
    fn non_finite_geometry_and_bounds_are_rejected() {
        let mut q = CommandQueue::new(1).unwrap();
        q.begin(7);
        let mut v = quad();
        v.vertices[0].uv[0] = f32::NAN;
        assert_eq!(q.push(key(1), v), Err(QueueError::InvalidGeometry));
        assert!(q.quads().is_empty());
        assert!(
            !Rect {
                width: -1.0,
                ..Rect::default()
            }
            .valid()
        );
        assert!(
            !Rect {
                x: f32::MAX,
                width: f32::MAX,
                ..Rect::default()
            }
            .valid()
        );
    }

    #[test]
    fn multi_quad_preflight_is_atomic_and_storage_is_reused() {
        let mut q = CommandQueue::new(4).unwrap();
        let quad_storage = q.quads.as_ptr();
        let batch_storage = q.batches.as_ptr();
        for _ in 0..100 {
            q.begin(7);
            assert_eq!(q.push_many(key(1), &[quad(); 5]), Err(QueueError::Capacity));
            assert!(q.quads().is_empty());
            let mut bad = quad();
            bad.vertices[3].position[0] = f32::INFINITY;
            assert_eq!(
                q.push_many(key(1), &[quad(), bad]),
                Err(QueueError::InvalidGeometry)
            );
            assert!(q.quads().is_empty());
            q.push_many(key(1), &[quad(); 4]).unwrap();
            assert_eq!(q.batches().len(), 1);
            assert_eq!(q.quads.as_ptr(), quad_storage);
            assert_eq!(q.batches.as_ptr(), batch_storage);
        }
    }

    #[test]
    fn randomized_input_is_never_reordered_or_dropped() {
        let mut q = CommandQueue::new(4096).unwrap();
        q.begin(7);
        let mut random = 123_u64;
        let mut ids = Vec::new();
        for n in 0..4096 {
            random = random.wrapping_mul(6364136223846793005).wrapping_add(1);
            let id = (random >> 32) % 4;
            if n % 17 == 0 {
                q.barrier();
            }
            ids.push(id);
            q.push(key(id), quad()).unwrap();
        }
        let replay: Vec<_> = q
            .batches()
            .iter()
            .flat_map(|b| b.quads.clone().map(|_| b.key.texture.id))
            .collect();
        assert_eq!(ids, replay);
    }

    #[test]
    fn all_resources_are_validated_before_the_first_submission() {
        struct TestBackend {
            reject: Option<u64>,
            fail: Option<u64>,
            draws: Vec<u64>,
        }
        impl Backend for TestBackend {
            type Error = u64;
            fn validate(&self, key: &BatchKey, _: &[Quad]) -> Result<(), u64> {
                if self.reject == Some(key.texture.id) {
                    Err(key.texture.id)
                } else {
                    Ok(())
                }
            }
            fn submit(&mut self, key: &BatchKey, _: &[Quad]) -> Result<(), u64> {
                self.draws.push(key.texture.id);
                if self.fail == Some(key.texture.id) {
                    Err(key.texture.id)
                } else {
                    Ok(())
                }
            }
        }
        let mut q = CommandQueue::new(4).unwrap();
        q.begin(7);
        for id in [1, 1, 2, 3] {
            q.push(key(id), quad()).unwrap();
        }
        let mut backend = TestBackend {
            reject: Some(3),
            fail: None,
            draws: Vec::new(),
        };
        assert_eq!(q.execute(&mut backend), Err(SubmitError::Preflight(3)));
        assert!(backend.draws.is_empty());
        backend.reject = None;
        backend.fail = Some(2);
        assert_eq!(
            q.execute(&mut backend),
            Err(SubmitError::Submission {
                completed_batches: 1,
                source: 2
            })
        );
        assert_eq!(backend.draws, [1, 2]);
        backend.fail = None;
        backend.draws.clear();
        assert_eq!(q.execute(&mut backend), Ok(3));
        assert_eq!(backend.draws, [1, 2, 3]);
    }
}

const WINDOW: usize = 600;
const REPORT_EVERY: u64 = 300;

#[repr(C)]
#[derive(Clone, Copy, Default, Debug, PartialEq, Eq)]
pub struct FrameStats {
    pub samples: u64,
    pub total_samples: u64,
    pub mean_interval_ns: u64,
    pub p99_interval_ns: u64,
    pub p999_interval_ns: u64,
    pub mean_draw_ns: u64,
}

pub(crate) struct Recorder {
    intervals: [u64; WINDOW],
    draw_times: [u64; WINDOW],
    cursor: usize,
    len: usize,
    total: u64,
}

impl Recorder {
    pub(crate) const fn new() -> Self {
        Self {
            intervals: [0; WINDOW],
            draw_times: [0; WINDOW],
            cursor: 0,
            len: 0,
            total: 0,
        }
    }

    pub(crate) fn record(&mut self, interval_ns: u64, draw_ns: u64) -> bool {
        if interval_ns == 0 {
            return false;
        }
        self.intervals[self.cursor] = interval_ns;
        self.draw_times[self.cursor] = draw_ns;
        self.cursor = (self.cursor + 1) % WINDOW;
        self.len = (self.len + 1).min(WINDOW);
        self.total = self.total.saturating_add(1);
        self.total % REPORT_EVERY == 0
    }

    pub(crate) fn stats(&self) -> FrameStats {
        if self.len == 0 {
            return FrameStats::default();
        }
        let mut sorted = self.intervals;
        let values = &mut sorted[..self.len];
        values.sort_unstable();
        FrameStats {
            samples: self.len as u64,
            total_samples: self.total,
            mean_interval_ns: mean(values),
            p99_interval_ns: percentile(values, 99, 100),
            p999_interval_ns: percentile(values, 999, 1000),
            mean_draw_ns: mean(&self.draw_times[..self.len]),
        }
    }
}

fn mean(values: &[u64]) -> u64 {
    let sum: u128 = values.iter().map(|&v| u128::from(v)).sum();
    (sum / values.len() as u128) as u64
}

fn percentile(sorted: &[u64], numerator: usize, denominator: usize) -> u64 {
    let rank = (sorted.len() * numerator).div_ceil(denominator);
    sorted[rank.max(1) - 1]
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn empty_and_invalid_samples() {
        let mut r = Recorder::new();
        assert!(!r.record(0, 100));
        assert_eq!(r.stats(), FrameStats::default());
    }

    #[test]
    fn constant_rate_and_percentiles() {
        let mut r = Recorder::new();
        for n in 1..=300 {
            assert_eq!(r.record(4_000_000, 2_000_000), n == 300);
        }
        let s = r.stats();
        assert_eq!(s.samples, 300);
        assert_eq!(s.mean_interval_ns, 4_000_000);
        assert_eq!(s.p99_interval_ns, 4_000_000);
        assert_eq!(s.mean_draw_ns, 2_000_000);
    }

    #[test]
    fn ring_wrap_discards_old_samples() {
        let mut r = Recorder::new();
        r.record(99, 99);
        for _ in 0..WINDOW {
            r.record(10, 5);
        }
        let s = r.stats();
        assert_eq!(s.total_samples, 601);
        assert_eq!(s.samples, 600);
        assert_eq!(s.mean_interval_ns, 10);
        assert_eq!(s.mean_draw_ns, 5);
    }

    #[test]
    fn nearest_rank_and_overflow() {
        let mut r = Recorder::new();
        for value in 1..=600 {
            r.record(value, u64::MAX);
        }
        let s = r.stats();
        assert_eq!(s.p99_interval_ns, 594);
        assert_eq!(s.p999_interval_ns, 600);
        assert_eq!(s.mean_draw_ns, u64::MAX);
    }
}

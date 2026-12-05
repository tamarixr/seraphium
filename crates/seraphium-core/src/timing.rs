const WINDOW: usize = 600;
const REPORT_EVERY: u64 = 300;
const _: () = assert!(WINDOW > 0 && WINDOW < 1000);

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
    interval_sum: u128,
    draw_sum: u128,
}

impl Recorder {
    pub(crate) const fn new() -> Self {
        Self {
            intervals: [0; WINDOW],
            draw_times: [0; WINDOW],
            cursor: 0,
            len: 0,
            total: 0,
            interval_sum: 0,
            draw_sum: 0,
        }
    }

    pub(crate) fn record(&mut self, interval_ns: u64, draw_ns: u64) -> bool {
        if interval_ns == 0 {
            return false;
        }
        self.interval_sum -= u128::from(self.intervals[self.cursor]);
        self.draw_sum -= u128::from(self.draw_times[self.cursor]);
        self.interval_sum += u128::from(interval_ns);
        self.draw_sum += u128::from(draw_ns);
        self.intervals[self.cursor] = interval_ns;
        self.draw_times[self.cursor] = draw_ns;
        self.cursor = (self.cursor + 1) % WINDOW;
        self.len = (self.len + 1).min(WINDOW);
        self.total = self.total.saturating_add(1);
        self.total % REPORT_EVERY == 0
    }

    #[inline(never)]
    pub(crate) fn stats(&self) -> FrameStats {
        if self.len == 0 {
            return FrameStats::default();
        }
        let mut sorted = self.intervals;
        let values = &mut sorted[..self.len];
        let rank = (self.len * 99).div_ceil(100) - 1;
        let (_, selected, upper) = values.select_nth_unstable(rank);
        let p99 = *selected;
        let p999 = upper.iter().copied().max().unwrap_or(p99);
        FrameStats {
            samples: self.len as u64,
            total_samples: self.total,
            mean_interval_ns: (self.interval_sum / self.len as u128) as u64,
            p99_interval_ns: p99,
            p999_interval_ns: p999,
            mean_draw_ns: (self.draw_sum / self.len as u128) as u64,
        }
    }
}

#[cfg(test)]
fn mean(values: &[u64]) -> u64 {
    let sum: u128 = values.iter().map(|&v| u128::from(v)).sum();
    (sum / values.len() as u128) as u64
}

#[cfg(test)]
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

    #[test]
    fn selection_and_running_sums_match_sorted_reference_at_every_window_size() {
        let mut r = Recorder::new();
        let mut random = 17_u64;
        for _ in 0..1800 {
            random = random.wrapping_mul(6364136223846793005).wrapping_add(1);
            r.record(random.max(1), random.rotate_left(21));
            let mut reference = r.intervals[..r.len].to_vec();
            reference.sort_unstable();
            let s = r.stats();
            assert_eq!(s.p99_interval_ns, percentile(&reference, 99, 100));
            assert_eq!(s.p999_interval_ns, percentile(&reference, 999, 1000));
            assert_eq!(s.mean_interval_ns, mean(&reference));
            assert_eq!(s.mean_draw_ns, mean(&r.draw_times[..r.len]));
        }
    }

    #[test]
    #[ignore = "isolated CPU microbenchmark; run in release mode"]
    fn benchmark_statistics() {
        use std::{hint::black_box, time::Instant};
        let mut r = Recorder::new();
        let mut random = 17_u64;
        for _ in 0..WINDOW {
            random = random.wrapping_mul(6364136223846793005).wrapping_add(1);
            r.record(random.max(1), random.rotate_left(21));
        }
        let repetitions = 20_000;
        println!("pair,sorted_reference_ns,selection_ns");
        for pair in 0..10 {
            let old = || {
                let start = Instant::now();
                for _ in 0..repetitions {
                    let mut sorted = black_box(r.intervals);
                    sorted.sort_unstable();
                    black_box((
                        mean(&sorted),
                        percentile(&sorted, 99, 100),
                        percentile(&sorted, 999, 1000),
                        mean(black_box(&r.draw_times)),
                    ));
                }
                start.elapsed().as_nanos() / repetitions
            };
            let new = || {
                let start = Instant::now();
                for _ in 0..repetitions {
                    black_box(black_box(&r).stats());
                }
                start.elapsed().as_nanos() / repetitions
            };
            let (before, after) = if pair % 2 == 0 {
                (old(), new())
            } else {
                let after = new();
                (old(), after)
            };
            println!("{pair},{before},{after}");
        }
    }
}

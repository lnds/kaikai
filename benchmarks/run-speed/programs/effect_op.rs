use std::hint::black_box;

trait Metrics {
    fn bump(&mut self, k: i64);
}

struct Sum(i64);

impl Metrics for Sum {
    fn bump(&mut self, k: i64) {
        self.0 += k;
    }
}

fn run(n: i64, m: &mut dyn Metrics) {
    for i in 0..n {
        m.bump(i % 7);
    }
}

fn main() {
    let mut s = Sum(0);
    run(black_box(5_000_000), black_box(&mut s));
    println!("{}", s.0);
}

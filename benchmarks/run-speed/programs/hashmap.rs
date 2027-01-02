use std::collections::HashMap;
use std::hint::black_box;

fn main() {
    let n = black_box(100_000i64);
    let mut m = HashMap::new();
    for i in 0..n {
        m.insert((i * 7919) % n, i);
    }
    let mut acc = 0;
    for i in 0..black_box(1_000_000i64) {
        acc += m.get(&((i * 31) % 100_000)).copied().unwrap_or(0);
    }
    println!("{} {acc}", m.len());
}

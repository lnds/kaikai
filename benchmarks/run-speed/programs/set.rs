use std::collections::HashSet;
use std::hint::black_box;

fn main() {
    let mut s = HashSet::new();
    for i in 0..black_box(100_000i64) {
        s.insert((i * 7919) % 50_000);
    }
    let mut acc = 0;
    for i in 0..black_box(500_000i64) {
        if s.contains(&i) {
            acc += 1;
        }
    }
    println!("{} {acc}", s.len());
}

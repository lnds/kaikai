use std::hint::black_box;

fn main() {
    let mut h: i64 = 7;
    for i in 0..black_box(50_000_000i64) {
        h = (h * 31 + i / 3 + i % 7) % 1_000_000_007;
    }
    println!("{h}");
}

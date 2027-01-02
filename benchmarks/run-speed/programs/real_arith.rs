use std::hint::black_box;

fn main() {
    let mut x = black_box(1.0f64);
    let mut acc = 0.0f64;
    for i in 0..black_box(30_000_000i64) {
        let y = x * 1.0000001 + 0.5;
        acc += y / (1.0 + (i % 10) as f64);
        x = y;
    }
    println!("{}", acc > 1.0);
}

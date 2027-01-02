use std::hint::black_box;

fn main() {
    let mut x: i64 = 42;
    let mut v = Vec::new();
    for _ in 0..black_box(300_000) {
        v.push(x);
        x = (x.wrapping_mul(1103515245) + 12345) % 2147483648;
    }
    v.sort();
    let mut acc = 0i64;
    for h in &v {
        acc = (acc * 31 + h) % 1000000007;
    }
    println!("{acc}");
}

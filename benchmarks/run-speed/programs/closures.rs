use std::hint::black_box;

fn apply_n(n: i64, f: impl Fn(i64) -> i64) -> i64 {
    let mut acc = 0;
    for i in 0..n {
        acc = (acc + f(i)) % 1_000_003;
    }
    acc
}

fn main() {
    let k = black_box(7);
    let m = black_box(13);
    println!("{}", apply_n(black_box(20_000_000), |x| x * m + k));
}

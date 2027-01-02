use std::hint::black_box;

fn one(n: i64) -> i64 {
    (1..=n).filter(|x| x % 2 == 0).map(|x| x * x).sum()
}

fn main() {
    let n = black_box(1_000_000);
    let mut acc = 0;
    for i in (1..=10).rev() {
        acc += one(black_box(n + i % 2));
    }
    println!("{acc}");
}

use std::hint::black_box;

fn total(xs: &[i64]) -> i64 {
    match xs {
        [] => 0,
        [h, t @ ..] => h + total(t),
    }
}

fn main() {
    let v: Vec<i64> = (1..=black_box(50_000)).collect();
    let mut acc = 0;
    for _ in 0..100 {
        acc += total(black_box(&v));
    }
    println!("{acc}");
}

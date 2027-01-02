use std::hint::black_box;

fn main() {
    let xs: Vec<i64> = black_box((1..=10_000).collect());
    let mut acc = 0;
    let mut i = 0;
    while i < xs.len() {
        acc += xs[i];
        i += 1;
    }
    println!("{acc}");
}

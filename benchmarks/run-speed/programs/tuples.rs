use std::hint::black_box;

fn divmod(a: i64, b: i64) -> (i64, i64) {
    (a / b, a % b)
}

fn main() {
    let mut acc = 0;
    for i in 0..black_box(20_000_000i64) {
        let (q, r) = divmod(black_box(i), 7);
        acc += q + r;
    }
    println!("{acc}");
}

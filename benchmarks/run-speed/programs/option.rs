use std::hint::black_box;

fn check_pos(x: i64) -> Option<i64> {
    if x % 1000 == 999 {
        None
    } else {
        Some(x)
    }
}

fn main() {
    let mut acc = 0;
    for i in 0..black_box(10_000_000i64) {
        acc += check_pos(black_box(i)).unwrap_or(0) % 3;
    }
    println!("{acc}");
}

use std::hint::black_box;

fn label(i: i64) -> String {
    format!("user-{}:{}", i, i % 7)
}

fn main() {
    let mut acc = 0;
    for i in 0..black_box(2_000_000i64) {
        acc += black_box(label(i)).len();
    }
    println!("{acc}");
}

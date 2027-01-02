use std::hint::black_box;

fn main() {
    let mut acc = 0;
    for _ in 0..black_box(20_000_000) {
        acc += black_box("x-request-id").len();
    }
    println!("{acc}");
}

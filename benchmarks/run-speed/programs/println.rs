use std::hint::black_box;

fn main() {
    for i in 0..black_box(200_000) {
        println!("line {i}");
    }
}

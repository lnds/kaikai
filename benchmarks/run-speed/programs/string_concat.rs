use std::hint::black_box;

fn main() {
    let mut s = String::new();
    for i in 0..black_box(40_000) {
        s += &format!("item {i};");
    }
    println!("{}", black_box(&s).len());
}

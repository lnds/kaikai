use std::hint::black_box;

fn main() {
    let mut v = Vec::new();
    for i in 0..black_box(10_000i64) {
        v.push(i);
    }
    println!("{}", black_box(&v).iter().sum::<i64>());
}

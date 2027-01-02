use std::hint::black_box;

fn main() {
    let mut acc = 0i64;
    for _ in 0..10 {
        let mut v = Vec::new();
        for i in 0..black_box(1_000_000i64) {
            v.push(i * 3);
        }
        acc += black_box(&v).iter().sum::<i64>();
    }
    println!("{acc}");
}

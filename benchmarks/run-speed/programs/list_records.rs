use std::hint::black_box;

#[derive(Clone, Copy)]
struct Point {
    x: i64,
    y: i64,
    z: i64,
}

fn main() {
    let mut v = Vec::new();
    for i in 0..black_box(1_000_000i64) {
        v.push(Point { x: i, y: i * 2, z: i * 3 });
    }
    let mut acc = 0;
    for _ in 0..20 {
        acc += black_box(&v).iter().map(|p| p.x + p.y + p.z).sum::<i64>();
    }
    println!("{acc}");
}

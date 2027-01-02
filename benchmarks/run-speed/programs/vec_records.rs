use std::hint::black_box;

#[derive(Clone, Copy)]
struct Point {
    x: i64,
    y: i64,
    z: i64,
}

fn main() {
    let ps: Vec<Point> = (0..black_box(200_000i64))
        .map(|i| Point { x: i, y: i * 2, z: i * 3 })
        .collect();
    let mut acc = 0;
    for _ in 0..black_box(20) {
        for p in black_box(&ps) {
            acc += p.x + p.y + p.z;
        }
    }
    println!("{acc}");
}

use std::hint::black_box;

trait Area {
    fn area(&self) -> i64;
}

struct Sq {
    side: i64,
}

impl Area for Sq {
    fn area(&self) -> i64 {
        self.side * self.side
    }
}

fn biggest<T: Area>(a: &T, b: &T) -> i64 {
    let x = a.area();
    let y = b.area();
    if x > y { x } else { y }
}

fn max_of<T: Ord>(a: T, b: T) -> T {
    if a < b { b } else { a }
}

fn main() {
    let s = black_box(Sq { side: 3 });
    let t = black_box(Sq { side: 4 });
    let mut acc = 0i64;
    for i in 0..black_box(20_000_000i64) {
        acc += biggest(black_box(&s), black_box(&t)) + max_of(i, 1000) % 7;
    }
    println!("{acc}");
}

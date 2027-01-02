use std::collections::hash_map::DefaultHasher;
use std::hash::{Hash, Hasher};
use std::hint::black_box;

#[derive(PartialEq, Eq, Hash)]
struct Key {
    a: i64,
    b: i64,
    name: String,
}

fn main() {
    let probe = black_box(Key { a: 3, b: 2, name: "k".into() });
    let mut acc = 0u64;
    for i in 0..black_box(5_000_000i64) {
        let k = Key { a: i % 10, b: 2, name: "k".into() };
        if k == probe {
            acc += 1;
        }
        let mut h = DefaultHasher::new();
        k.hash(&mut h);
        acc += h.finish() % 3;
    }
    println!(
        "{} Key {{ a: {}, b: {}, name: {} }}",
        acc > 0,
        probe.a,
        probe.b,
        probe.name
    );
}

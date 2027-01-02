use std::collections::HashMap;
use std::hint::black_box;

fn main() {
    let text = (0..black_box(300000u64))
        .map(|i| format!("w{}", (i * 7919) % 5000))
        .collect::<Vec<_>>()
        .join(" ");
    let mut m: HashMap<&str, i64> = HashMap::new();
    for w in black_box(&text).split(' ') {
        *m.entry(w).or_insert(0) += 1;
    }
    let total: i64 = m.iter().map(|(k, v)| v * v + k.len() as i64).sum();
    println!("{} {total}", m.len());
}

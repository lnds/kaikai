use std::hint::black_box;

fn main() {
    let tasks: Vec<_> = (1..=black_box(10_000i64))
        .map(|i| std::thread::spawn(move || i * i % 1000))
        .collect();
    let total: i64 = tasks.into_iter().map(|t| t.join().unwrap()).sum();
    println!("{total}");
}

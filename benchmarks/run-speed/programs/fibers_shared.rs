use std::hint::black_box;

fn main() {
    let data: Vec<i64> = (1..=black_box(100000)).collect();
    let total: i64 = std::thread::scope(|s| {
        let hs: Vec<_> = (1..=64i64)
            .map(|i| {
                let d = &data;
                s.spawn(move || i * d.iter().sum::<i64>())
            })
            .collect();
        hs.into_iter().map(|h| h.join().unwrap()).sum()
    });
    println!("{total}");
}

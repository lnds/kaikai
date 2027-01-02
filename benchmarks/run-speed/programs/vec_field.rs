use std::hint::black_box;

struct Grid {
    cells: Vec<i64>,
    writes: i64,
}

fn main() {
    let mut g = Grid { cells: vec![0; 10_000], writes: 0 };
    for i in 0..black_box(50_000usize) {
        g.cells[i % 10_000] += 1;
        g.writes += 1;
        black_box(&mut g);
    }
    println!("{} {}", g.writes, g.cells[7]);
}

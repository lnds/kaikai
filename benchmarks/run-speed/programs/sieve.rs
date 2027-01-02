use std::hint::black_box;

fn main() {
    let n = black_box(10_000_000usize);
    let mut a = vec![true; n + 1];
    let mut count = 0;
    for i in 2..=n {
        if a[i] {
            count += 1;
            let mut j = i * i;
            while j <= n {
                a[j] = false;
                j += i;
            }
        }
    }
    println!("{count}");
}

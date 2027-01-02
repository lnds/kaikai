use std::hint::black_box;

fn count(text: &str) -> usize {
    text.chars().filter(|c| matches!(c, 'a' | 'e' | 'i' | 'o' | 'u')).count()
}

fn main() {
    let text = "the quick brown fox jumps over the lazy dog. ".repeat(black_box(2000));
    let mut acc = 0;
    for _ in 0..black_box(20) {
        acc += count(black_box(&text));
    }
    println!("{acc}");
}

use std::hint::black_box;

fn checked(x: i64) -> Result<i64, String> {
    if x < 0 {
        Err("negative".to_string())
    } else {
        Ok(x + 1)
    }
}

fn chain(x: i64) -> Result<i64, String> {
    let a = checked(x)?;
    let b = checked(a)?;
    Ok(b)
}

fn main() {
    let mut acc = 0;
    for i in 0..black_box(5_000_000i64) {
        acc += chain(black_box(i)).unwrap_or(0) % 5;
    }
    println!("{acc}");
}

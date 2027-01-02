use std::hint::black_box;

fn code(s: &str) -> i64 {
    match s {
        "GET" => 1,
        "PUT" => 2,
        "POST" => 3,
        "DELETE" => 4,
        "HEAD" => 5,
        _ => 0,
    }
}

fn pick(i: i64) -> &'static str {
    match i % 6 {
        0 => "GET",
        1 => "PUT",
        2 => "POST",
        3 => "DELETE",
        4 => "HEAD",
        _ => "OTHER",
    }
}

fn main() {
    let mut acc = 0;
    for i in 0..black_box(5_000_000i64) {
        acc += code(black_box(pick(i)));
    }
    println!("{acc}");
}

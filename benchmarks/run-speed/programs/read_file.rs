fn main() {
    let text = std::fs::read_to_string("nums.txt").unwrap();
    let total: i64 = text
        .lines()
        .map(|l| match l.split_once(',') {
            Some((a, _)) => a.parse::<i64>().unwrap_or(0),
            None => 0,
        })
        .sum();
    println!("{total}");
}

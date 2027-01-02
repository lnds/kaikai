use std::hint::black_box;

enum Json {
    Num(i64),
    Str(String),
    Arr(Vec<Json>),
    Obj(Vec<(String, Json)>),
}

fn user(i: i64) -> Json {
    Json::Obj(vec![
        ("id".to_string(), Json::Num(i)),
        ("name".to_string(), Json::Str(format!("user-{i}"))),
        ("tags".to_string(), Json::Arr(vec![Json::Num(i % 5), Json::Num(i % 7)])),
    ])
}

fn total(j: &Json) -> i64 {
    match j {
        Json::Num(n) => *n,
        Json::Str(s) => s.len() as i64,
        Json::Arr(items) => items.iter().map(total).sum(),
        Json::Obj(fields) => fields.iter().map(|f| total(&f.1)).sum(),
    }
}

fn render(j: &Json) -> String {
    match j {
        Json::Num(n) => n.to_string(),
        Json::Str(s) => format!("\"{s}\""),
        Json::Arr(items) => format!("[{}]", items.iter().map(render).collect::<Vec<_>>().join(",")),
        Json::Obj(fields) => format!(
            "{{{}}}",
            fields
                .iter()
                .map(|f| format!("\"{}\":{}", f.0, render(&f.1)))
                .collect::<Vec<_>>()
                .join(",")
        ),
    }
}

fn main() {
    let mut acc = 0;
    for _ in 0..black_box(20) {
        let doc = Json::Arr((0..black_box(1000)).map(user).collect());
        acc += total(black_box(&doc)) + render(black_box(&doc)).len() as i64;
    }
    println!("{acc}");
}

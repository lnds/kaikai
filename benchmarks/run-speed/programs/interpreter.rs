use std::hint::black_box;

enum Expr {
    Lit(i64),
    Var,
    Add(Box<Expr>, Box<Expr>),
    Mul(Box<Expr>, Box<Expr>),
    IfZero(Box<Expr>, Box<Expr>, Box<Expr>),
}

fn build(depth: i64, seed: i64) -> Expr {
    if depth == 0 {
        return if seed % 3 == 0 { Expr::Var } else { Expr::Lit(seed % 10) };
    }
    let left = Box::new(build(depth - 1, seed * 2 + 1));
    let right = Box::new(build(depth - 1, seed * 2 + 2));
    match seed % 3 {
        0 => Expr::Add(left, right),
        1 => Expr::Mul(left, right),
        _ => Expr::IfZero(Box::new(Expr::Var), left, right),
    }
}

fn eval(e: &Expr, x: i64) -> i64 {
    match e {
        Expr::Lit(v) => *v,
        Expr::Var => x,
        Expr::Add(a, b) => (eval(a, x) + eval(b, x)) % 10007,
        Expr::Mul(a, b) => eval(a, x) * eval(b, x) % 10007,
        Expr::IfZero(c, a, b) => {
            if eval(c, x) == 0 {
                eval(a, x)
            } else {
                eval(b, x)
            }
        }
    }
}

fn main() {
    let e = build(black_box(12), 1);
    let mut acc = 0;
    for i in 0..black_box(2000) {
        acc = (acc + eval(black_box(&e), i % 5)) % 1_000_003;
    }
    println!("{acc}");
}

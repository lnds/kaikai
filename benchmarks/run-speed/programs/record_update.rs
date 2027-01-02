use std::hint::black_box;

#[derive(Clone, Copy)]
struct Vel {
    dx: i64,
    dy: i64,
}

#[derive(Clone, Copy)]
struct Body {
    x: i64,
    y: i64,
    vel: Vel,
    ticks: i64,
}

fn step(b: Body) -> Body {
    Body { x: b.x + b.vel.dx, y: b.y + b.vel.dy, ticks: b.ticks + 1, ..b }
}

fn turn(b: Body) -> Body {
    Body { vel: Vel { dx: -b.vel.dx, ..b.vel }, ..b }
}

fn main() {
    let mut b = Body { x: 0, y: 0, vel: Vel { dx: 3, dy: 2 }, ticks: 0 };
    for i in 0..black_box(5_000_000i64) {
        let next = step(black_box(b));
        b = if i % 100 == 0 { turn(next) } else { next };
    }
    println!("{} {} {}", b.x, b.y, b.ticks);
}

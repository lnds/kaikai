# actors

Message-passing concurrency built on fibers — `Actor[msg]` effect
with `send` / `receive` / `self` ops.

## Description

Actors are fibers with a private mailbox parameterised by message
type. `Actor[msg]` is an effect; its ops are reached via the plain
`Actor.` prefix (the `[msg]` parameter lives in the handler binding,
not in the op call site).

Each actor has a private heap (BEAM-style isolation). A message
crosses by value: references do not alias, and above one thread the
runtime copies it.

Mailbox is unbounded by default; an explicit `MailboxPolicy`
(`Unbounded` or `Bounded(cap, DropOldest | DropNewest | BlockSender)`)
can be set per actor — `BlockSender` parks the sender on a full
mailbox (backpressure). `receive()` takes the oldest message; there
is no selective receive.

`send` takes its message type from the destination, not from the
sender's `msg`: `send[t](pid: Pid[t], msg: t)`. An actor with an
`Actor[Reply]` mailbox sends a `Request` to a `Pid[Request]` without a
`Request` mailbox of its own.

A `send` to an actor that has ended succeeds and the message is
dropped, as on the BEAM; use `Monitor` to learn that a peer is gone.

## Example

```kaikai
import actor

type Msg = Inc | Dec | Stop

fn loop_body() : Unit / Actor[Msg] + Stdout = {
  let m = Actor.receive()
  match m {
    Inc  -> { Stdout.print("inc");  loop_body() }
    Dec  -> { Stdout.print("dec");  loop_body() }
    Stop -> Stdout.print("stop")
  }
}

fn main() : Int / Spawn + Stdout = with_mailbox {
  Actor.send(Actor.self(), Inc)
  Actor.send(Actor.self(), Dec)
  Actor.send(Actor.self(), Stop)
  loop_body()
  0
}
```

`with_mailbox` is the stdlib helper that installs an `Actor[msg]`
handler over the current fiber (see `stdlib/actor.kai`). The full
spawn/install surface:

- `with_mailbox(body)` / `with_mailbox_policy(policy, body)` —
  mailbox for the *current* fiber.
- `spawn_actor(body)` / `spawn_actor_policy(policy, body)` — spawn
  a fresh actor fiber (returns its `Pid[msg]`); the `_policy` form
  sets an explicit `MailboxPolicy` on the spawned mailbox, e.g.
  `spawn_actor_policy(Bounded(1, BlockSender), () => consumer())`
  for sender-side backpressure.

An `Actor` instance never crosses a spawn. A spawned body (`n.spawn`,
`Spawn.spawn`, `spawn_actor`) handles every instance it performs, `send`
included, or the spawn is rejected at compile time. A child that only sends
carries no instance in its row; one that needs a mailbox installs its own
`with_mailbox`.

## Monitoring

`Monitor` lets one actor observe another's lifecycle:
`Monitor.monitor(target)` delivers `target` to the observer's mailbox
when its fiber ends, and `Monitor.demonitor(ref)` cancels that. `Link`
ties two fibers both ways. See `docs/actors.md` for the full surface.

## Testing: the mailbox is a handler

`Actor[msg]` is an effect and `with_mailbox` is an ordinary handler,
so a test can install its own and answer every receive from a
script — including letting a deadline expire with no time passing.
The test below runs instantly against a 5-second `receive_timeout`:

```kaikai
import actor
import time

type Msg = Tick(Int) | Done

fn gather(seen: [String]) : [String] / Actor[Msg] =
  match receive_timeout(seconds(5)) {
    None          -> seen ++ ["timeout"]
    Some(Tick(n)) -> gather(seen ++ ["tick #{n}"])
    Some(Done)    -> seen ++ ["done"]
  }

fn replay(script: [Option[Msg]]) : [String] =
  handle {
    gather([])
  } with Actor[Msg](script) {
    receive_timeout(ns, resume) -> match state {
      []              -> resume(Some(Done), [])
      [next, ...rest] -> resume(next, rest)
    }
    receive(resume)        -> panic("receive is not scripted")
    send(pid, msg, resume) -> resume((), state)
    self(resume)           -> panic("a scripted mailbox has no Pid")
    return(x)              -> x
  }

test "a deadline expires with no time passing" {
  assert replay([Some(Tick(1)), Some(Tick(2)), None]) == ["tick 1", "tick 2", "timeout"]
  assert replay([Some(Tick(7))]) == ["tick 7", "done"]
}

fn main() : Int = 0
```

The handler needs a clause for each of the four ops, even the ones
the code under test never calls. `receive`, `receive_timeout` and
`send` can be scripted; a `send` clause serves every message type, so
it may count, drop or forward the message but not inspect it. `self`
cannot — user code has no way to build
a `Pid[msg]`, and `Actor.self()` inside the clause has no handler to
reach. Code that calls `Actor.self()` cannot be driven by a scripted
mailbox.

The handler does not reach into `spawn_actor`: the spawned fiber gets
its own real mailbox, and the compiler does not warn. Run the actor's
body function (`gather` above) directly under the scripted handler
instead of spawning it. To test the spawned actors themselves without
waiting their deadlines out, run the test binary under
`KAI_TIME_SCALE` (`kai info fibers`).

## Parallelism

Actors run in parallel across OS threads by default — as many as the
host has cores, `KAI_THREADS=N` to override (see `kai info fibers`
§*Parallelism*).
The actor guarantee holds at any N: one mailbox, processed serially;
messages that cross a thread boundary are copied, so no actor ever
observes shared mutation.

## NOT IN KAIKAI

- Erlang `unlink`. `Link.link(peer)` ties two fibers both ways (a
  crash on either side cancels the other, unless it traps exits), but
  a link cannot be removed. A `Monitor` can (`Monitor.demonitor`).
- Process registry / named actors as primitive. Use a stdlib
  helper that wraps `Actor[msg]` handles.
- Distributed actors. Single-node only.
- `receive_match { ... }` selective receive.

## See also

`kai info fibers`, `kai info effects`, `docs/actors.md`

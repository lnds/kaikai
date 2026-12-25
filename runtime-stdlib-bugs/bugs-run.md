# Bugs: run

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## A handler installed by a clause is skipped when the dispatching handler is 255 or more nodes below the top

- id P238-B3, high, reproduced
- `stage2/runtime/evidence.h:618`

**Impact.** Silent wrong handler resolution. The clause's own inner handler is ignored and the op goes to an outer handler. It needs 254+ nested handlers above the dispatching one, for example a handle installed per recursion level.

**Cause.** stage2/runtime/evidence.h kai_disp_hops returns 0 when hops >= 255 (disp_hops is uint8_t). 0 also means 'no dispatch mask', so kai_ev_find's `cur != NULL && kai_disp_at_push(n) != cur` filter skips the nodes the clause pushed.

**First report.** kai_disp_hops returns 0, which means 'no dispatch mask', when the dispatching handler is 255 or more nodes below the top.

With 255+ handlers nested above handler H, H's clause installs a new handler and performs its effect. The new node gets disp_hops=0, so kai_disp_at_push returns NULL while in_dispatch_node is H. kai_ev_find then skips the new node (`cur != NULL && kai_disp_at_push(n) != cur`) and resolves to an outer handler or none.

Evidence: Line 618 `return hops < 255 ? (uint8_t) hops : 0;` against the filter at 651 (and 670 for fiber-local effects). Found by reading the code; not reproduced.

**Defence (confirmed-by-running).** A program where H's clause installs a Q handler and performs Q through a helper function printed 7 at nesting depth 10 and 100 at depth 300. It silently resolved to the outer handler instead of the one just installed.

**Reproduction.**

```
deep.kai (kai build, run):
effect Ask { ask() : Int }
effect Go { go() : Int }
effect Pad { pad() : Int }
fn under(n: Int) : Int / Go = if n == 0 { Go.go() } else { handle { under(n - 1) + 0 } with Pad { pad(resume) -> resume(0) } }
fn run(depth: Int) : Int = handle { handle { under(depth) } with Go { go(resume) -> { let v = handle { Ask.ask() } with Ask { ask(resume) -> resume(2) }
 resume(v) } } } with Ask { ask(resume) -> resume(1) }
fn main() : Unit / Stdout prints run(100), run(253), run(254), run(300).
Expected: 2 2 2 2. Actual: 2 2 1 1 (exit 0).
```


## Awaiting a cancelled fiber returns unit typed as T

- id P244-B2, high, reproduced
- `stage2/runtime/mn_boot.h:640`

**Impact.** Type soundness hole: a value of static type T is actually unit. It causes silent wrong output or a runtime type error, and possibly worse for records or variants (not tested).

**Cause.** stage2/runtime/mn_boot.h kai_fiber_result_for_awaiter returns kai_unit() when f->result is NULL. The comment shows this is a deliberate placeholder, but no doc allows it: docs/structured-concurrency.md types await as returning t. The select path uses the same helper (by reading).

**First report.** Awaiting a cancelled fiber yields unit typed as the fiber's result type T.

nursery { n -> let f = n.spawn(() => work()); n.cancel(f); let s = n.await(f) }, where work() calls Spawn.yield() and returns a value. With T = String, printing s shows an empty string. With T = Int, s + 1 aborts with 'kai: type mismatch in +'.

Evidence: Reproduced with installed kai 0.210.2: the String case printed 'got []'; the Int case printed 'kai: type mismatch in +' and exited 1. kai_fiber_result_for_awaiter returns kai_unit() when f->result is NULL, which the cancel landing in mn_worker.h leaves. kai_default_spawn_select returns through the same helper (line 803), so a trapped or cancelled winner behaves the same way.

**Defence (confirmed-by-running).** Ran the Int case on installed kai 0.210.2: spawn, cancel, await, then s + 1 aborts with 'kai: type mismatch in +'. The String case was not re-run. In the clone the cancel landing leaves result NULL and kai_fiber_result_for_awaiter returns kai_unit(). The comment at mn_boot.h:635-637 shows this is deliberate, but unit is not a well-typed T, and docs/structured-concurrency.md says await returns the child's value.

**Reproduction.**

```
import spawn
fn work() : String / Spawn + Cancel = { Spawn.yield()
 "value" }
fn main() : Unit / Spawn + Stdout + Cancel = { nursery { n -> let f = n.spawn(() => work())
 n.cancel(f)
 let s = n.await(f)
 Stdout.print("got [#{s}]") } }
Expected: Cancel propagates or a clear error. Actual: 'got []', exit 0. With Int (return 41, print s + 1): 'kai: type mismatch in +', exit 1.
```


## Flat read_line() reads through stdio and swallows the bytes a following read_bytes() expects

- id P235-B1, high, reproduced
- `stage2/runtime/core_fileio.h:867`

**Impact.** Input bytes are silently lost for header-line-plus-body protocols (the LSP-style use that read_bytes is documented for) when stdin is a pipe.

**Cause.** stage2/runtime/core_fileio.h kai_core_read_line uses getc_unlocked(stdin), whose read-ahead fills libc's buffer. kai_core_read_bytes uses the runtime's own buffer and read(2), against the shared-buffer contract stated in the comments of the same file.

**First report.** The flat read_line() reads through stdio (getc_unlocked), while read_bytes() uses read(2) and a separate buffer. stdio's read-ahead swallows bytes that read_bytes never sees.

A program doing read_line() then read_bytes(3), fed printf 'h\nabc', prints rest=[] instead of rest=[abc].

Evidence: Reproduced with the installed kai 0.210.2 using a small program in the audit tmp folder (p235/b.kai). Code: core_fileio.h 866-877 against 908-910; the shared-buffer contract is stated at 805-807 and 893-898.

**Defence (confirmed-by-running).** Built with installed kai 0.210.2: printf 'h\nabc' into read_line then read_bytes(3) prints rest=[]. The flat read_line uses stdio read-ahead while read_bytes uses read(2) and its own buffer. This breaks the framed-protocol use that the read_bytes comment describes.

**Reproduction.**

```
p235a.kai:
fn main() : Unit / Console + Stdin {
  match read_line() {
    Ok(l) -> Stdout.print("line=[" ++ l ++ "]")
    Err(e) -> Stdout.print(e)
  }
  Stdout.print("rest=[" ++ read_bytes(3) ++ "]")
}
Command: kai build p235a.kai -o p235a && printf 'h\nabc' | ./p235a
Expected: line=[h] / rest=[abc]
Actual: line=[h] / rest=[]
Control: the same program using Stdin.read_line() (Some/None) prints rest=[abc].
```


## write ignores the fclose result: a failed flush is reported as Ok

- id X-dups-runtime-B1, high, reproduced
- `stage2/runtime/core_ops_io.h:794`

**Impact.** Silent data loss on a full disk, quota or file-size limit for small writes. file.write_bytes has the same pattern (by reading, not run).

**Cause.** stage2/runtime/core_ops_io.h kai_core_write_file checks only the fwrite count, which just fills the stdio buffer, and calls fclose(fp) unchecked. core_fileio.h kai_core_file_write_bytes does the same.

**First report.** write_file and file_write_bytes ignore the fclose result, so a failed flush is reported as Ok.

On a full disk or quota (or writing a small string to /dev/full on Linux), fwrite only fills the stdio buffer and returns the full count, fclose fails with ENOSPC, and write_file returns Ok(()) although the data was lost.

Evidence: core_ops_io.h:792-799 checks only wrote != content->as.s.len and calls fclose(fp) unchecked. core_fileio.h:327-336 does the same for file_write_bytes. Established by reading the code, not reproduced.

**Defence (confirmed-by-running).** Ran with installed kai 0.210.2 (native) under 'ulimit -f 0' with SIGXFSZ ignored: file.write("out.txt","hello") reported Ok and out.txt was left at 0 bytes. core_ops_io.h ignores the fclose result. file_write_bytes has the same unchecked fclose (by reading; not run).

**Reproduction.**

```
dups.kai:
import fs.file
fn main() : Unit / Console + File {
  match file.write("out.txt", "hello") {
    Ok(_) -> Stdout.print("write Ok")
    Err(e) -> Stdout.print("write Err " ++ e)
  }
}
Command (stdout goes through a pipe so the program's own message survives the zero file-size limit): kai build dups.kai -o dups; out=$( (trap '' XFSZ; ulimit -f 0; ./dups 2>&1; echo "rc=$?") | cat ); echo "$out"; ls -l out.txt
Expected: write Err ...
Actual: write Ok / rc=0, and out.txt is 0 bytes.
```


## Cancelling a fiber parked on a file-pool operation lets the worker write into the reused stack; another fiber receives its result

- id P253-B2, high, reproduced
- `stage2/runtime/reactor.h:941`

**Impact.** Memory unsafety: a pool worker writes into the stack of a cancelled fiber after that stack has been reused. An unrelated read returns another operation's result, so data crosses between fibers.

**Cause.** kai_reactor_run_in_pool (stage2/runtime/reactor.h) keeps KaiFilepoolItem on the fiber stack and the handler keeps the argument struct there too. Cancel detaches the fiber from filepool_waiters, and kai_sched_park runs kai_check_cancel_yield_point, which longjmps away while the worker still holds both pointers. The re-park loop for a missing result does not protect against the longjmp.

**First report.** Cancelling a fiber parked on a file-pool operation unwinds its stack while a worker thread still holds pointers into it (the KaiFilepoolItem and the handler's argument struct).

A fiber in File.read_file on a slow source (a FIFO, say) is cancelled. kai_fiber_request_cancel detaches it from kai_reactor_filepool_waiters and unparks it. kai_sched_park then runs kai_check_cancel_yield_point, which longjmps to the cancel pad. The worker later executes item->work(item->arg) or item->result = r on the abandoned or freed stack.

Evidence: item is a local in kai_reactor_run_in_pool (925) and parks with kai_sched_park at 941 (N>1) or 956 (N=1). mn_worker.h:541-544: kai_sched_park checks cancel after resume. mn_boot.h:837 includes filepool_waiters in the detach walk. effects.h:392 passes the address of a stack-local argument. Read from code, not reproduced.

**Defence (confirmed-by-reading).** kai_reactor_detach_fiber walks filepool_waiters and unparks. kai_sched_park then runs the cancel yield point, which longjmps to the pad with no guard in kai_reactor_run_in_pool or the file handlers. At N>1 commit_park's cancel_abort reaches the same path. The while(!item.result) loop only covers spurious resumes. The worker still holds &item and the handler's stack-local argument. Not reproduced.

**Reproduction.**

```
fp2.kai:
import spawn
import time
fn reader(p: String) : Unit / File + Stdout + Cancel =
  match File.read_file(p) {
    Ok(s) -> Stdout.print("reader of #{p} got: #{s}")
    Err(e) -> Stdout.print("reader of #{p} err #{e}")
  }
fn main() : Int / Spawn + Stdout + File + Clock + Cancel = {
  nursery { n ->
    let f = n.spawn(() => reader("fifoA"))
    Clock.sleep_ns(200000000)
    n.cancel(f)
  }
  Stdout.print("A cancelled and joined")
  nursery { n ->
    let _ = n.spawn(() => reader("fifoB"))
    Clock.sleep_ns(10)
  }
  Stdout.print("done")
  0
}

kai build fp2.kai -o fp2
In a fresh directory: mkfifo fifoA fifoB; (sleep 1; printf FROM-A > fifoA; sleep 2; printf FROM-B > fifoB) & ./fp2
Expected (as in a control run without the fifoA reader): "reader of fifoB err fifoB: Illegal seek (os error 29)". Actual with KAI_THREADS=1 and 4: "reader of fifoB err fifoA: Illegal seek (os error 29)". B is handed A's result.
```


## Freed region arenas are never credited back to KAI_MAX_HEAP

- id P243-B1, medium, reproduced
- `stage2/runtime/heap.h:951`

**Impact.** With a heap cap set, a long-running program that uses regions aborts falsely after about 4000 region entries at 256m, although almost nothing is live.

**Cause.** stage2/runtime/heap.h: kai_arena_chunk_new calls kai_heap_charge, but kai_arena_free calls free() on the data and chunk without kai_heap_credit_slow. The comment saying arena chunks stay committed is false.

**First report.** Arena chunks are charged against KAI_MAX_HEAP but never credited when kai_arena_free releases them.

With KAI_MAX_HEAP=256m, a loop that enters and leaves a `region { }` a few thousand times adds at least 64 KiB to kai_heap_live per iteration. It aborts with 'heap limit exceeded' although almost nothing is live.

Evidence: kai_arena_chunk_new calls kai_heap_charge(sizeof(KaiArenaChunk)+cap) at line 896. kai_arena_free (951-963) calls free() on data and chunk with no kai_heap_credit_slow. The comment at lines 126-129 says arena chunks stay committed, which is false. Found by reading, not run.

**Defence (confirmed-by-running).** With installed kai 0.210.2, 20000 calls of a function wrapping a small region print 120000 normally, but with KAI_MAX_HEAP=256m abort with 'heap limit exceeded' (rc=1). kai_arena_free frees the chunks with no kai_heap_credit_slow. The comment at lines 126-127 saying arena chunks stay committed is false. Scratch: <tmp>

**Reproduction.**

```
arena.kai:
fn once(i: Int) : Int = region { let xs = [i, 2, 3]
 xs |> length }
fn loop(i: Int, acc: Int) : Int = if i == 0 { acc } else { loop(i - 1, acc + once(i)) }
fn main() : Unit / Stdout { Stdout.print("#{loop(20000, 0)}") }
KAI_MAX_HEAP=2g ./arena prints 60000. KAI_MAX_HEAP=256m ./arena: expected 60000, actual 'kai: heap limit exceeded (KAI_MAX_HEAP=256m, used 268435392 bytes)', exit 1.
```


## Cells returned to libc by the idle pool trim stay charged to KAI_MAX_HEAP

- id P243-B2, medium, reproduced
- `stage2/runtime/heap.h:552`

**Impact.** With a heap cap set, bursty programs (idle servers, periodic jobs) accumulate phantom usage and abort.

**Cause.** kai_alloc charges every fresh calloc (heap.h ~552). kai_cell_pool_release and the other free() paths on cells never credit, yet kai_cell_pool_trim returns cells to libc, so the next burst is charged again.

**First report.** Value cells are charged to the heap cap on every fresh calloc but are not credited when they are returned to libc.

With KAI_MAX_HEAP set, a program that repeatedly grows the cell pool, is trimmed while idle (kai_cell_pool_trim) and grows again accumulates kai_heap_live without bound, then aborts falsely.

Evidence: The charge is at lines 552 and 556. kai_cell_pool_release (line 389) and ctors.h:30 and 35 use plain free() on cells with no credit. The comment at lines 126-127 says cells stay committed once taken. Found by reading, not run.

**Defence (confirmed-by-running).** A copy of tools/cell-pool-trim-prog.kai at KAI_THREADS=1 completes all 6 equal rounds at 200m, but aborts with 'heap limit exceeded' after 4 peaks at 100m and after 2 at 70m, although each round's live set is the same. A traced C build shows 600009 cells trimmed per round. kai_cell_pool_release uses free() with no credit, so the refill is charged again.

**Reproduction.**

```
pool.kai:
import time
fn build(i: Int, acc: [Int]) : [Int] = if i == 0 { acc } else { build(i - 1, [i, ...acc]) }
fn cycle(k: Int) : Unit / Stdout + Clock = { if k > 0 { let n = length(build(100000, []))
 time.sleep(millis(120))
 if k % 10 == 0 { Stdout.print("cycles left #{k} len #{n}") }
 cycle(k - 1) } else { Stdout.print("done") } }
fn main() : Unit / Stdout + Clock = cycle(60)
KAI_MAX_HEAP=100m ./pool: expected 'done'. Actual: aborts after about 30 cycles with 'heap limit exceeded ... used 104857600 bytes' while peak memory footprint is 15 MB. Control with millis(0) (no trim) reaches 'done' at 7 MB.
```


## Out-of-range ports are truncated to 16 bits

- id P247-B1, medium, reproduced
- `stage2/runtime/net_handlers.h:221`

**Impact.** Binds or sends to a different port than requested, with no error. UDP bind uses the same cast (by reading).

**Cause.** stage2/runtime/net_handlers.h does htons((uint16_t) port) without a range check. UDP send only rejects a port below 0, and stdlib/net does not validate.

**First report.** Ports are cast to uint16_t without a range check in TCP listen, UDP bind (1006) and UDP send (1057).

NetTcp.listen("", 70000) returns Ok and binds port 4464. UDP send to port 65537 goes to port 1.

Evidence: htons((uint16_t) kai_intf(port)); UDP send only rejects dst_port < 0 (line 1052); stdlib/net/tcp.kai and udp.kai forward the op without validation.

**Defence (confirmed-by-running).** With installed kai 0.210.2, NetTcp.listen on 127.0.0.1:70000 returned Ok with port 4464, and NetUdp.bind 70000 did the same. UDP send was checked by reading only: it rejects just dst_port<0 before the uint16_t cast. Nothing in stdlib validates the range.

**Reproduction.**

```
NetTcp.listen("127.0.0.1", 70000) and print local_port; udp bind("127.0.0.1", 0) then send(s, addr("127.0.0.1", 65537), [1]).
Expected: Err for both. Actual: 'listen 70000 Ok port=4464' and 'udp send to 65537 Ok 1'.
```


## Cancelling a fiber parked in a socket recv leaks its buffer

- id P247-B2, medium, reproduced
- `stage2/runtime/net_handlers.h:159`

**Impact.** A server that times out reads by cancellation loses up to 1 MiB per cancel. By reading, not run: the connect paths also leak the fd (and addrinfo for TCP).

**Cause.** The reactor park ends in kai_sched_park, and cancellation longjmps to the cancel pad past free(buf), close(fd) and freeaddrinfo in net_handlers.h. No cleanup is registered.

**First report.** Cancelling a fiber parked in a socket op leaks its resources, because the park longjmps past the cleanup.

Cancel a fiber blocked in NetTcp.connect: the fd and the addrinfo list leak. Cancel a parked recv or send: the malloc'd buffer (up to 1 MiB for recv) leaks. A cancelled Unix connect leaks its fd (line 811). Repeated timeouts by cancellation exhaust fds or memory.

Evidence: kai_reactor_park_socket_read/write (reactor.h:855-887) and kai_reactor_park_timer end in kai_sched_park / kai_check_cancel_yield_point, which longjmps to the cancel pad. No cleanup is registered around lines 159, 333, 361 or 811.

**Defence (confirmed-by-reading).** request_cancel detaches the parked fiber from the reactor and unparks it. kai_sched_park then runs kai_cancel_deliver, which unwinds Kai children and evidence and jumps to the cancel pad, with no hook for C locals. The connect fd and addrinfo, the send and recv malloc buffers and the Unix connect fd (timer park also ends in kai_sched_park) are never released. The net handlers do not use kai_sched_park_linked.

**Reproduction.**

```
leak.kai: listen on port 0 and connect to it; 100 times: nursery { n -> let f = n.spawn(() => reader(c))
 Spawn.yield()
 n.cancel(f) } where reader does NetTcp.recv(c, 1048576). The program prints 'done'. Run `leaks --atExit -- ./leak`.
Expected: no leaks. Actual: '199 leaks for 103813824 total leaked bytes' with ROOT LEAK <malloc in kai_default_nettcp_recv>, 1.02M each (a second run reported 167 leaks, 71 MB).
```


## Trap message kept as a pointer to a shared static buffer: a late link reports another fiber's panic text

- id P232-B1, medium, reproduced
- `stage2/runtime/core_basic.h:679`

**Impact.** A supervisor that links to an already-dead peer gets another fiber's error message. The concurrent-scheduler race on the same buffers (mixed text) was not run; it follows from reading the code only.

**Cause.** stage2/runtime/core_basic.h:679-688 copies the panic message into `static char buf[256]` and passes it to kai_trap_abort, which stores the pointer (alloc.h f->trap_msg). evidence.h kai_fiber_detach_watchers copies the pointer into x->msg and kai_link_watch reads it later. The index and range trap sites (core_collections.h, core_parse.h, perceus_vec.h) use the same static-buffer pattern.

**First report.** Recoverable trap messages are built in shared function-static buffers, but the pointer is retained after the trap as the fiber's exit message.

Fiber A panics "a" and ends; later fiber B panics "b"; a trap_exit actor then links to A's pid and receives "Trapped: b". With more than one scheduler thread, concurrent panics or index traps also race on the buffer and can produce mixed text.

Evidence: core_basic.h:679-688 copies the message into `static char buf[256]` and passes it to kai_trap_abort. alloc.h:781 stores the pointer in f->trap_msg (documented at 178 as a static C string, never freed). evidence.h:193 copies the pointer to x->msg, and kai_link_watch (evidence.h:71-80) reads it after the peer has ended. Same pattern in core_collections.h:48-52, core_parse.h:396-409 and perceus_vec.h:491-509. Found by reading; not run.

**Defence (confirmed-by-running).** Ran with installed kai 0.210.2 (native): spawn_actor A panics "first-A", then B panics "second-B", then a trap_exit main links to A's pid. It received "Trapped: second-B". trap_msg and the exit record keep a pointer to the static buf in kai_core_panic. The multi-thread race on the buffer was not tested.

**Reproduction.**

```
p232.kai:
import actor
import spawn
fn boom_a() : Unit / Actor[String] = panic("message-A")
fn boom_b() : Unit / Actor[String] = panic("message-B")
fn main() : Int / Console + Spawn + Link {
  with_mailbox {
    let _ = spawn.set_trap_exit(true)
    let me = Actor.self()
    let a = spawn_actor(() => { Link.link(me); boom_a() })
    Stdout.print(Actor.receive())
    let b = spawn_actor(() => { Link.link(me); boom_b() })
    Stdout.print(Actor.receive())
    Link.link(a)
    Stdout.print("late link to A: " ++ Actor.receive())
  }
  0
}
Command (kai 0.210.2): kai build p232.kai -o p232 && ./p232
Expected last line: late link to A: Trapped: message-A
Actual output: Trapped: message-A / Trapped: message-B / late link to A: Trapped: message-B
```


## Deep computed top-level constant overflows the stack in kai_pin_walk on first read

- id P234-B1, medium, reproduced
- `stage2/runtime/core_collections.h:794`

**Impact.** A program with a large deep constant (non-cons chain) crashes on its first read, although the same value works and frees fine when it is not a constant. Rare use.

**Cause.** stage2/runtime/core_collections.h kai_pin_walk loops only on the KAI_CONS tail; the VARIANT, RECORD, ARRAY, CLOSURE and REF arms recurse with no depth bound. kai_const_once calls it on the whole value. The C compiler did not turn the recursion into a loop.

**First report.** kai_pin_walk recurses once per level on every non-cons structure (variant, record, array, closure, ref), with no depth bound.

A computed top-level constant holding a very deep user-defined chain (for example type L = Nil | Node(Int, L) built with about a million nodes) can overflow the C stack on first read, even though freeing the same structure is deliberately depth-bounded.

Evidence: Only the KAI_CONS arm loops (781-784); the KAI_VARIANT arm (790-797) recurses on each slot. kai_const_once calls it on the whole value (835) and is reached from KpConstOnce (kir_lower_walk.kai:286-288). alloc.h:469-475 states that a free must take bounded C stack. Plausible from reading; not reproduced, and an optimising C compiler might turn some of the recursion into a loop.

**Defence (confirmed-by-running).** `const BIG : L = build(3000000, Nil)` over a user variant aborts with 'fiber stack overflow' (rc 138), and lldb shows the faulting frame in kai_pin_walk. The control, with the same list built in a local let, runs and frees cleanly. Only the KAI_CONS arm loops, so the compiler did not remove the recursion.

**Reproduction.**

```
p234m.kai:
type L = Nil | Node(Int, L)
fn build(n: Int, acc: L) : L = if n == 0 { acc } else { build(n - 1, Node(n, acc)) }
fn head(l: L) : Int = match l { Nil -> 0  Node(x, _) -> x }
const DEEP : L = build(1000000, Nil)
fn main() : Int / Console {
  Stdout.print("main: start")
  let f = head(DEEP)
  Stdout.print("head=" ++ int_to_string(f))
  0
}
Command: KAI_MAX_HEAP=2g kai build p234m.kai -o p234m && ./p234m
Expected: head=1
Actual: 'kai: fiber stack overflow at 0x...', rc=138. lldb stops with EXC_BAD_ACCESS in kai_pin_walk. Reading the constant from a spawned fiber also overflows.
Controls: the same chain without the const (head(build(1000000, Nil))) prints head=1; the const with 10000 nodes prints head=1.
```


## NetTcp.send returns Ok(partial count) when the send fails after writing part of the data

- id P247-B3, medium, reproduced
- `stage2/runtime/net_handlers.h:345`

**Impact.** The error from a reset mid-transfer is dropped. A caller that treats Ok as fully sent, as the contract allows, loses the rest without notice. The count is truthful, so a caller that compares it with the length can detect the loss.

**Cause.** _kai_net_send_result (stage2/runtime/net_handlers.h) returns Err only when err != 0 && total == 0, otherwise Ok(total). This contradicts the handler comment and docs/effects-stdlib.md:1034 ("send loops internally on partial writes so user code never sees a short write").

**First report.** A send that fails after writing part of the data returns Ok(partial count), though the comment says user code never sees a short write.

The peer resets mid-transfer: NetTcp.send of 1 MiB returns Ok(65536); a caller that treats Ok as fully sent loses the rest silently and the error is dropped.

Evidence: if (err != 0 && total == 0) return err; otherwise Ok(total). Contradicts lines 419-421.

**Defence (confirmed-by-reading).** _kai_net_send_result returns Ok(total) when err!=0 and total>0, discarding the errno. docs/effects-stdlib.md (around lines 607 and 1034) and the send comment promise that all bytes are written and no short write is seen. A caller can still detect it by comparing the count.

**Reproduction.**

```
In a fresh folder, peer.py (run with python3 -I peer.py &):
import socket, struct, time
s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.settimeout(120); s.bind(("127.0.0.1", 47392)); s.listen(1)
c, _ = s.accept(); time.sleep(0.5); c.recv(65536)
c.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0)); c.close()

send.kai:
import net.tcp
fn build(n: Int, acc: [Int]) : [Int] = if n <= 0 { acc } else { build(n - 1, [65, ...acc]) }
fn main() : Int / NetTcp + Stdout = {
  match NetTcp.connect("127.0.0.1", 47392) {
    Err(e) -> Stdout.print(e)
    Ok(c) -> {
      match NetTcp.send(c, build(4000000, [])) {
        Ok(n) -> Stdout.print("send returned Ok(#{n}) of 4000000")
        Err(e) -> Stdout.print("Err #{e}")
      }
      NetTcp.close(c)
    }
  }
  0
}

kai build send.kai -o send && ./send
Expected: Err (the peer reset the connection). Actual: "send returned Ok(1063088) of 4000000", exit 0.
```


## The strict RC report never prints DOUBLE, so the detector's DOUBLE check cannot fail

- id P253-B1, medium, reproduced
- `stage2/runtime/rc_trace.h:351`

**Impact.** The ledger check in tools/rc-selfhost-detector.sh:123 can never fire, and an over-free is labelled LEAK, which the script treats as expected. The detector is part of the CI aggregate when in scope. Its ASAN pass and strict-run crash check still catch most real double frees.

**Cause.** (live != 0) ? LEAK is tested before (f > a) ? DOUBLE, and f > a implies live != 0. The arena line (rc_trace.h:364-366) has the same ordering, as does stage0/runtime.h:796-798.

**First report.** The strict report can never print DOUBLE, so the DOUBLE check in tools/rc-selfhost-detector.sh can never fail.

A tag freed more often than allocated (allocs=1, frees=2) has live=-1. '(live != 0) ? " LEAK"' matches first, so it prints LEAK. The arena line (364-366) has the same ordering. The detector runs grep -q 'DOUBLE' and reports OK unless the program also crashes.

Evidence: Lines 349-351: flag = (live != 0) ? LEAK : (f > a) ? DOUBLE : "". f > a implies live != 0. tools/rc-selfhost-detector.sh:123 greps only DOUBLE, and its header says 'frees > allocs prints a DOUBLE flag = FAIL'. Read from code, not run.

**Defence (confirmed-by-reading).** f > a implies live != 0, so the LEAK branch always wins and DOUBLE is unreachable, both per tag (rc_trace.h:349-351) and for the arena (364-366). tools/rc-selfhost-detector.sh:123 greps only DOUBLE. No other line prints it. The detector can still fail through ASAN, the output diff or a crash; only the ledger check is dead. Not run.

**Reproduction.**

```
Copy the flag expression from stage2/runtime/rc_trace.h (lines 349-351) into a C file:
#include <stdio.h>
int main(void){ long a=1,f=2,live=a-f;
  <sed -n 349,351p stage2/runtime/rc_trace.h>
  printf("allocs=%ld frees=%ld live=%ld%s\n",a,f,live,flag); return 0; }
cc flag.c -o flag && ./flag | head -1 | grep -q DOUBLE; echo $?
Expected: the line ends in DOUBLE and grep returns 0. Actual: "allocs=1 frees=2 live=-1 LEAK" and grep returns 1. The copied fragment was run, not a full strict kaikai build.
```


## At N>1 commit_park appends to the reactor's ready batch while the reactor flushes it without a lock

- id P253-B3, medium, confirmed-by-reading
- `stage2/runtime/reactor_thread.h:384`

**Impact.** A rare hang of Signal.await at N>1. It is also a data race on the batch, and a concurrent realloc on growth could free the array being read.

**Cause.** reactor.h:52-55 declares the batch single-owner (reactor thread only), so flush_ready takes no lock. commit_park breaks that ownership through signal_try_wake. No guard in sched_base.h covers it.

**First report.** At N>1, commit_park on a scheduler thread appends to the ready batch that is documented as owned by the reactor thread, which flushes it without any lock.

A signal is pending when Signal.await commits. kai_reactor_signal_try_wake calls kai_reactor_mark_ready, which appends to kai_reactor_ready_batch, while the reactor thread is in kai_reactor_flush_ready outside the lock. If the append lands after the loop's last check and before 'kai_reactor_ready_n = 0', the fiber is never unparked and the program hangs. A concurrent realloc can also free the array being read.

Evidence: reactor_thread.h:384 (under reactor_mu), reactor.h:509 and 135-143 (append), reactor.h:151-154 with reactor_thread.h:243 (unlocked flush). reactor.h:52-55 claims 'Single-owner (only the reactor thread touches it)'. Read from code, not reproduced.

**Defence (confirmed-by-reading).** commit_park runs on a scheduler root and, holding reactor_mu, calls signal_try_wake and then mark_ready, which appends or reallocs ready_batch. The reactor thread runs flush_ready after unlocking (reactor_thread.h:243), so the two are unsynchronised. The window is narrow: the signal must be drained between park_signal's pending check and the commit. Not reproduced.

**Reproduction.**

```
Not run; the window is too narrow to force cheaply. Interleaving: (1) Signal.await passes its pending check in kai_reactor_park_signal. (2) A signal arrives; the reactor thread drains it with no waiter linked, sets kai_reactor_signal_pending and unlocks. (3) kai_sched_commit_park on a scheduler thread takes reactor_mu, links the waiter and calls kai_reactor_signal_try_wake, then mark_ready, which appends to kai_reactor_ready_batch (reactor_thread.h:384). (4) The reactor, in the unlocked kai_reactor_flush_ready (reactor_thread.h:243), has already passed its loop test and then stores ready_n = 0, discarding the entry. Expected: Signal.await returns. Actual by reading: the fiber is never unparked, and the later kai_reactor_wake finds neither a waiter nor a pending signal.
```


## [low, confirmed once] stage2/runtime/core_parse.h:19

string_to_int and string_to_real treat an embedded NUL as the end of input, so trailing junk is accepted.

string_to_int("12" + NUL + "junk") returns Some(12) instead of None.

Evidence: Reproduced with kai 0.210.2 (prints Some(12)). The check is *end == '\0' rather than end == buf + len, at lines 19 and 48.

Defence (confirmed-by-running): string_to_int("12\0junk") returns Some(12), and string_to_real("1.5\0junk") returns Some(1.5). The end check compares *end to NUL instead of buf+len.


## [low, confirmed once] stage2/runtime/core_fileio.h:797

dir_walk builds its result with kai_str, which interns short strings and pins them immortal, although kai_str_dyn exists for data-derived strings such as directory entries.

A long-running process that walks a tree with changing file names keeps one immortal String per distinct path until the intern table fills, and dir_walk strings are never freed.

Evidence: ctors.h 746-764 interns in kai_str (rc = INT32_MAX at 718). The comment at 766-769 says this is only sound for program-bounded literals and names paths and dir entries. dir_list_dir and dir_list_entries use kai_str_dyn.

Defence (confirmed-by-reading): dir_walk uses kai_str, which interns and pins strings of 64 bytes or less. The claim is narrower than stated: the table has 1024 entries, so the leak is bounded, and longer paths or a full table are not pinned. A full table also costs later uncached kai_str calls a full probe.


## [low, confirmed once] stage2/runtime/core_ops_io.h:518

kai_core_abspath leaks its argument on the success path.

Every abspath(p) call on an existing path returns a new String and never decrefs p, so a loop of such calls grows memory.

Evidence: Lines 506-520: the failure paths return path itself (ownership transferred back), but the success path returns kai_str_dyn(resolved) with no kai_decref(path), against the callee-consumes convention of the neighbouring primitives. Found by reading; not measured.

Defence (confirmed-by-running): A loop of abspath on a fresh String peaked at 28 MB for 200k iterations and 105 MB for 800k, against 2 MB for the same loop without abspath. No caller-side compensation: the success path never decrefs path.


## [low, confirmed once] stage2/runtime/ctors.h:623

kai_js_take_str uses the malloc result without a check.

On the JS/wasm host, an out-of-memory malloc returns NULL, and kai_js_take then writes the host string at linear address 0, silently corrupting memory instead of reporting 'out of memory'.

Evidence: Lines 623-625 call malloc, kai_js_take(buf, n) and buf[n] = 0 with no NULL test. Other allocation sites in this file abort with 'kai: out of memory'.

Defence (confirmed-by-reading): kai_js_take_str passes the unchecked malloc result to the imported kai_js_take and writes buf[n]. No malloc wrapper is defined in the runtime headers. Only reachable on the JS/wasm host under out-of-memory; not run.


## [low, confirmed once] stage2/runtime/rc_trace.h:84

Per-tag ledgers hold only 16 tags while KaiTag has about 25, so Int32, UInt32, UInt64, Int128, Foreign, Vec, Range, continuation and Seq never appear in the per-tag tables, strict LEAK check included.

A leaked Vec shows in leaked= but has no 'tag=vec' line in the strict report.

Evidence: alloc_by_tag[16] and free_by_tag[16]. types.h:784 and ctors.h:5 count only tag < 16. types.h places KAI_INT32 onwards at index 16 and above. kai_rc_tag_name has names for them.

Defence (confirmed-by-reading): KaiTag has 25 values with INT32 at index 16 through SEQ at 24. Alloc and free counting both guard tag < 16 (types.h:784, ctors.h:5) and the arrays have 16 slots. Totals still count them. kai_rc_tag_name also has no FOREIGN case. Diagnostic-only.


## [low, confirmed once] stage2/runtime/rc_trace.h:143

kai_rc_tag_name has no case for KAI_FIBER or KAI_PID, which are inside the 16-tag table.

KAI_TRACE_RC=1 on a program that spawns fibers or actors prints 'tag ?' lines for tags 13 and 14.

Evidence: Cases at lines 145-167 omit KAI_FIBER and KAI_PID; types.h lists them right after KAI_REF.

Defence (confirmed-by-reading): FIBER is 13 and PID 14. Both are allocated with kai_alloc (mn_infra.h:236 and 1017), so they are counted, and kai_rc_tag_name has no case for either, so they print as '?'. Not run.


## [low, confirmed once] stage2/runtime/rc_trace.h:550

The site report is registered once per thread and reads a thread-local table.

A -DKAI_TRACE_RC build with KAI_THREADS>1 registers kai_rc_site_report once per allocating thread. At exit it prints the exiting thread's table repeatedly, and leak sites recorded on other workers never appear.

Evidence: kai_rc_site_registered and kai_rc_sites are KAI_TLS (lines 427-429, 549). heap.h:567 calls register_once on allocation, and atexit handlers all run on the exiting thread.

Defence (confirmed-by-reading): kai_rc_site_registered and kai_rc_sites are KAI_TLS, and heap.h registers the atexit handler on each allocating thread. The handlers all read the exiting thread's table, so it repeats and other workers' sites are lost. The strict report's registration is TLS too, so it can repeat as well. Affects only -DKAI_TRACE_RC builds.


## [low, confirmed once] stage2/runtime/sched_base.h:508

An invalid KAI_MAIN_STACK_SIZE is ignored without a warning, unlike KAI_FIBER_STACK_SIZE and KAI_WORKER_STACK_SIZE.

KAI_MAIN_STACK_SIZE=8M or KAI_MAIN_STACK_SIZE=65536 runs with the compiled default (32 MiB, or 1 GiB for kaic2) and prints nothing, so the user believes the limit took effect.

Evidence: 'if (parsed >= 1024 * 1024 && *end == '\0') want = (size_t) parsed;' has no else branch, while lines 262-264 and 292-293 print a warning. Found by reading the code, not run.

Defence (confirmed-by-running): Built a small program with installed kai 0.210.2. KAI_MAIN_STACK_SIZE=8M and =65536 ran with no warning, while KAI_FIBER_STACK_SIZE=8M printed an out-of-range warning. The code at sched_base.h has no else branch. docs/info/fibers.md says bytes and at least 1 MiB, but not that other values are silently ignored.


## [low, confirmed once] stage2/runtime/net_handlers.h:563

recv_timeout and recv_bytes_timeout return a bare Err on the invalid-conn and out-of-memory paths, but the op returns Option[Result].

If malloc of the max-sized buffer fails (lines 572, 610), the caller's match on Some/None receives an Err variant: wrong-type value instead of Some(Err(msg)).

Evidence: _kai_net_err_msg resumes with Err directly (lines 52-56), while the transport error path correctly wraps with _kai_net_some_err.

Defence (confirmed-by-reading): Both timeout handlers call _kai_net_err_msg, which resumes a bare Err although the op type is Option[Result]. It is nearly unreachable from typed code: Conn.fd is priv and set by the runtime, and the failing malloc is capped at 1 MiB.


## [low, confirmed once] stage2/runtime/types.h:784

The per-tag RC histograms have 16 entries, but KaiTag runs to 24 (KAI_SEQ). Allocations of tags 16 and above are silently left out of the KAI_TRACE_RC by-tag report.

Run a program that allocates Vec (tag 21), ranges (22) or Int32 (16) with KAI_TRACE_RC=1. No 'tag vec allocs=' or similar line appears, although alloc_total counts them.

Evidence: alloc_by_tag[16] (735), guard 'tag < 16' (784), free_by_tag[16] (882). rc_trace.h loops i < 16 yet its kai_rc_tag_name has cases for KAI_VEC, KAI_INT32 and others that can never be printed.

Defence (confirmed-by-running): Ran installed kai 0.210.2 with KAI_TRACE_RC=1 on a program using a range and a Vec. It reported alloc_total=714, but the only per-tag lines were str=205 and cons=408 (613), with no vec or range line. The source agrees: KAI_SEQ is 24, the arrays have 16 entries, and alloc and free are guarded by tag < 16. This affects diagnostics only; the guard prevents any out-of-bounds write.


## [low, confirmed once] stage2/runtime/signal_process.h:135

The signal handler is installed before the reactor self-pipe is created, so a signal arriving in between is silently dropped. The comment states the opposite order is ensured.

Single-threaded run where Signal.on is the first reactor use: SIGTERM delivered between _kai_signal_install_handler and kai_reactor_init finds the pipe fd < 0 and is swallowed. It neither terminates the process nor reaches await(). The window is very small.

Evidence: Line 135 installs and line 139 calls kai_reactor_init (same order at 187-188). kai_reactor_signal_handler writes only if kai_reactor_signal_pipe[1] >= 0. mn_boot.h calls kai_reactor_init eagerly only for the multi-thread boot and notes that at N=1 it is lazy.

Defence (confirmed-by-reading): The pipe fds start at {-1,-1}, and the handler writes only if the write end is >= 0. on() and await() install the handler before kai_reactor_init. mn_boot.h calls init eagerly only when nthreads > 1. So the window exists only at N=1, when nothing else has initialised the reactor, and a signal landing in it is swallowed. Calling init first closes it. Not reproduced, because the window is too narrow.


## [low, confirmed once] stage2/runtime/heap.h:519

The realloc of the slab list is unchecked. kai_caps_alloc (lines 782 and 785) also returns unchecked malloc results.

Under memory exhaustion realloc returns NULL, the old list is lost and `kai_slab_list[kai_slab_count++] = slab` dereferences NULL: a segfault instead of the 'out of memory' message used elsewhere.

Evidence: Lines 517-522 have no NULL check, unlike the slab malloc at line 516.

Defence (confirmed-by-reading): Lines 517-522 assign realloc straight to kai_slab_list and then index it, with no NULL check. kai_caps_alloc (lines 782 and 785) returns malloc unchecked to callers that write through it. No guard found. It only happens on real memory exhaustion.


## [low, confirmed once] stage2/runtime/harness_extra.h:453

KAI_CHECK_SHRINK_ITERS is parsed with atoi, so an unparseable value becomes 0 rather than the default 200.

`KAI_CHECK_SHRINK_ITERS=abc kai check file.kai` silently disables shrinking and reports the unshrunk counterexample.

Evidence: Lines 452-455: atoi returns 0 for non-numeric text, and `parsed >= 0` accepts it.

Defence (confirmed-by-running): A check 'x < 10' reports 'x=46, shrunk to x=11' by default. With KAI_CHECK_SHRINK_ITERS=abc it reports only 'x=46', because atoi returns 0 and parsed >= 0 accepts it. Scratch: <tmp>


## [low, confirmed once] stage2/runtime/vec_ops.h:435

Tail-call bounce storage uses unchecked malloc and realloc.

Under memory exhaustion, a tail call through a closure with more than 8 arguments writes through a NULL dst. kai_bounce_keep (line 468) likewise stores into a NULL posts array. The result is a segfault instead of an out-of-memory diagnostic.

Evidence: Lines 435-438 assign the malloc result to b->big and write dst[i] with no check. Lines 468-470 assign the realloc result and index it at once.

Defence (confirmed-by-reading): vec_ops.h kai_bounce_put and kai_bounce_keep use the malloc/realloc results with no NULL check, and no guard exists in callers. It only triggers under memory exhaustion (the first also needs more than 8 arguments).


## [low, confirmed once] stage2/runtime/vec_ops.h:273

kai_vec_slice_impl consumes v but traps on an out-of-range slice without releasing it, unlike the read and write traps in the same file.

A vec slice with start or length out of range inside a fiber that has a cancel pad (the trap unwinds instead of exiting) leaves the source vec's reference unreleased, so the vec and its elements leak.

Evidence: kai_core_vec_slice (core_collections.h:170-175) passes v through with the note 'consumes v' and no range check. Lines 268-273 call kai_trap_abort with no kai_decref(v). kai_trap_abort (alloc.h:779-786) unwinds and lands in the fiber rather than exiting. Found by reading, not reproduced.

Defence (confirmed-by-running): Installed kai 0.210.2, native, 30 linked fibers each slicing a 100-element vec, KAI_TRACE_RC=1: out-of-range start gives leaked=34, in-range start gives leaked=5. The difference of 29 matches about one unreleased vec per trapped fiber. kai_vec_slice_impl traps without decref of the consumed v.


## [low, confirmed once] stage2/runtime/effects.h:266

Env handlers silently truncate variable names longer than 1023 bytes (also the set and unset handlers near 294 and 327; stage0/runtime.h:7965, 7994, 8031).

Env.var on a 1100-byte name returns the value of the variable named by its first 1023 bytes; set_var and unset_var act on that other name and report success.

Evidence: nlen is clamped to sizeof(nbuf) - 1 with no error path.

Defence (confirmed-by-running): Env.set_var on a 1027-byte name returned Ok, and Env.get on its 1023-byte prefix then returned the value. unset_var was checked by reading only.


## [low, confirmed once] stage2/runtime/core_ops_io.h:763

read_file and file_read_bytes never check ferror after fread, so a read error yields Ok with truncated or empty contents.

An EIO partway through reading a file on a failing disk or network mount returns Ok(partial) instead of Err, and the caller cannot tell the data is incomplete.

Evidence: core_ops_io.h:763-767 takes got from fread and returns Ok with len=got. core_fileio.h:277-285 does the same. Every earlier step (fopen, fseek, ftell) reports errors, but this one does not.

Defence (confirmed-by-reading): core_ops_io.h:763-767 and core_fileio.h:277-285 take the fread count and return Ok without calling ferror, and no ferror exists anywhere in stage2/runtime. An I/O error mid-read therefore yields truncated Ok data. I did not inject an EIO.

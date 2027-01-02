# `Real` without a box

A value is one machine word. A `Real` is 64 bits, so in the uniform word it is a pointer to a
reference-counted cell. This note records where that box is avoided, and why the word keeps its
encoding.

## Where a `Real` is raw

Locals, parameters and returns of a function; variant and record slots declared `Real`;
`Vec[Real]` elements; the specialised copy of a generic function at `Real`. Arithmetic over a
`Real` read out of a generic container folds to registers, and makes no box of its own.

## Where a box remains

A cell that holds words holds a `Real` as a box: a list head, an `Array[Real]` slot, a `Map` or
`HashMap` value, a closure capture, a `Ref`, a slot of a generic variant built by shared code.

## Decision: specialise, keep the word

Two ways to remove the remaining boxes were weighed.

**A float encoded in the word** (NaN-boxing, or a self-tagged double).

- NaN-boxing puts every other value in a NaN payload of about 51 bits. An `Int` immediate is 63
  bits today, so integer arithmetic would lose range or gain a decode, and every pointer a mask.
- A self-tagged double keeps `Int` and claims low-bit patterns an 8-aligned pointer leaves free.
  "Is a pointer" then tests three bits instead of one. Changing only that test in the runtime
  costs between nothing and 0.6 % more instructions on pointer-walking programs and nothing on
  integer loops. That is a lower bound: it leaves out the tag tests the emitters write, the
  decode on every `Real` read, and the doubles whose exponent falls outside the encoded window,
  which still need a box.
- On `wasm32` the word is 32 bits and cannot carry a double at all, so the box and both
  representations of it would have to stay.

**Specialisation.** A generic function used at a scalar gets its own copy, bounded by the copy
budget, and its parameters and accumulators travel raw. The box stays only where a value is
stored in a cell of words, or reaches shared generic code. Chosen: code that holds no `Real`
is unchanged, on every target.

A box that remains is removed by giving its container a flat layout, as `Vec[Real]` and the
typed variant and record slots have, without touching the word.

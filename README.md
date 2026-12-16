# Turing Machine Simulator

An interactive, educational command-line simulator for deterministic,
single-tape Turing machines that recognise regular languages. Written in C++17
with no external dependencies.

## Build and run

```
make
./tm_sim
```

Or without make: `g++ -std=c++17 -O2 -Wall -o tm_sim tm_sim.cpp`

## Built-in machines

| # | Machine      | Language                         | Regex            |
|---|--------------|----------------------------------|------------------|
| 1 | a^n b^m      | a's followed by b's              | `a*b*`           |
| 2 | Even parity  | even number of 1s                | `(0*10*1)*0*`    |
| 3 | Ends in abb  | strings ending in the token abb  | `(a\|b)*abb`     |

## Usage

Pick a machine, then enter a test string. The program prints the allowed
alphabet, length bounds and initial configuration before execution.

| Command        | Action                                   |
|----------------|------------------------------------------|
| `s` / Enter    | step one transition                      |
| `r`            | run to completion (per-step trace)       |
| `t`            | show the transition table                |
| `x`            | reset to the initial configuration       |
| `n`            | enter a new string                       |
| `m`            | choose another machine                   |
| `l`            | show limitations                         |
| `h`            | help                                     |
| `q`            | quit                                     |

Each step displays the tape, head position, current state, the last rule
applied, and the next rule.

## Example session

```
Select machine [1-3]: 3
Enter test string: abb
  Step 0   State: s0
  idx    0  1  2  3  4  5  6  7
  tape   _  a  b  b  _  _  _  _
           ^                      <- head at cell 1
  Next rule:         δ(s0, a) = (s1, a, R)
```

## Limitations

- **Tape:** fixed at 64 cells (not infinite). Cell 0 is blank and input starts
  at cell 1. Moving the head off either end rejects.
- **Input length:** 0 to 40 symbols.
- **Alphabet:** only the selected machine's input symbols; the blank `_`
  cannot be typed.
- **Determinism:** exactly one rule per (state, symbol). The loader rejects
  duplicate keys, so non-deterministic transitions are unsupported. A pair
  with no rule halts in reject.
- **Step cap:** 1000 steps; exceeding it forces a reject (infinite-loop guard).
- **Scope:** the built-in machines never move left, so they behave as DFAs in
  Turing-machine form. The engine supports L, R and S moves.

## Adding a machine

Append a `Machine` to `makeMachines()` in `tm_sim.cpp` with its alphabet,
start/accept/reject states and rule list. Menu, validation and stepping pick
it up automatically.

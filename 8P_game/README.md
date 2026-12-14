# 8-Puzzle Solver

A command-line 8-puzzle solver written in C. The program creates a random,
guaranteed-solvable 3×3 puzzle, solves it with a **greedy best-first search**,
and animates the blank tile step by step until the goal arrangement is reached.

## Build and Run

```bash
gcc -std=c11 -O2 -Wall -Wextra -o 8p_solver main.c
```

Any C11 compiler works; `cc` or `clang` can replace `gcc` in the command.

```bash
./8p_solver
```

By default the animation pauses for one second between moves. To replay the
solution without delays:

```bash
gcc -std=c11 -O2 -DDELAY=0 -Wall -Wextra -o 8p_solver main.c
./8p_solver
```

## Game Rules

1. The board is a 3×3 grid containing eight numbered tiles (`1`–`8`) and one
   empty square, shown as `0`.
2. Only a tile directly adjacent to the empty square (up, down, left, or right)
   may be moved, and it slides into the empty square.
3. A move swaps the chosen tile with the blank; no tile jumps over another and
   diagonal moves are not allowed.
4. The puzzle is solved when every tile is on its goal cell and the blank is in
   the centre:

   ```text
   1 2 3
   8 0 4
   7 6 5
   ```

5. Not every arrangement is reachable. The program only generates solvable
   starting boards (see below).

Each frame shows the current step, the number of tiles already in their goal
position, and the board itself:

```text
Step 3/14  (score 5/9)
...
```

## How the Solver Works

### Board representation

The board is a global `int tile[3][3]`. Numbered cells hold `1`–`8` and the
blank holds `0`. The goal is stored in `goal[3][3]` in the spiral order above.

### Heuristic

`count()` returns how many cells already match the goal, from `0` to `9`.
`is_solved()` is simply `count() == 9`, checked cell by cell.

This "number of misplaced tiles" score is used as the priority of a board:
more matching tiles means the board looks more promising.

### Guaranteeing a solvable start

`init()` places the blank at a random cell, and `filler()` fills the remaining
cells with a random permutation of `1`–`8`. A random permutation is not
necessarily reachable, so `make_solvable()` checks the parity invariant and, if
needed, swaps two numbered tiles.

The check in `is_solvable()` builds a permutation `p[]` by replacing every tile
with the index of that tile in the goal layout (the blank is included). Let
`inv` be the inversion count of `p[]` and let `blank` be the cell index of the
blank. The board is solvable exactly when:

```text
(inv + blank) is even
```

A legal move swaps the blank with an adjacent tile. That swaps two entries of
the permutation, which flips the inversion parity, and it moves the blank by one
cell, which also flips the blank-index parity. The sum therefore keeps the same
parity on every reachable board. The goal has `inv = 0` and blank index `4`, so
its sum is even, and only even-sum boards are reachable from it.

A single swap of two numbered tiles flips the parity, so one swap is enough to
repair an unreachable board.

### Greedy best-first search

`solve()` performs a best-first search over board states:

- Every explored board is stored in a `node_t` with its full grid, the index of
  its parent node, and the move that produced it.
- Nodes are kept in ten FIFO buckets (`head`/`tail`), one for each possible
  `count()` score from `0` to `9`.
- `take_best()` always removes a node from the highest non-empty bucket, so the
  search expands the board with the most tiles in place first. Ties are broken
  in insertion order.
- For the expanded board, the blank's legal neighbours are found with
  `direction()` and each neighbour is swapped into the blank to produce a
  successor.
- Each successor is encoded as a 36-bit key (4 bits per cell) and hashed with a
  mixed 64-bit hash. An open-addressed `visited` table rejects boards that have
  already been seen, which prevents cycles and repeated work.
- When a popped node satisfies `is_solved()`, `build_path()` follows the parent
  links, reverses the recorded moves, and returns the solution.

Move codes match the direction arrays:

| Code | Direction |
| ---- | --------- |
| `0`  | right     |
| `1`  | left      |
| `2`  | up        |
| `3`  | down      |

The search is **complete for reachable states** (the visited set prevents loops
and the state space is finite), so it always terminates with a solution for a
solvable start. Because the priority is only the number of correctly placed
tiles, it is **not guaranteed to find the shortest solution**; it finds a valid
one quickly in practice.

Limits are `MAX_NODES = 200000` (the reachable state space of the 3×3 puzzle is
`9! / 2 = 181440`) and a `2^20`-entry visited table.

### Animating the solution

`solver()` saves the start board, runs `solve()`, then restores the start and
replays each recorded move with `slide()`. `DELAY` (default `1` second)
controls the pause between frames; compiling with `-DDELAY=0` makes the replay
instant.

## Source File

- `main.c` — board setup, solvability check, best-first solver, path
  reconstruction, and animation.

# N-Queens Solver

A command-line solver for the classic **N-Queens** problem, written in C. It
places N non-attacking queens on an N×N chessboard using backtracking and can
print the first solution, every solution, or just the solution count.

## Build and Run

```bash
gcc -std=c11 -O2 -Wall -Wextra -o nqueens nqueens.c
```

Any C11 compiler works; `cc` or `clang` can replace `gcc` in the command.

```bash
./nqueens                 # 8x8 board, stop after the first solution
./nqueens 4 --all         # print all solutions for a 4x4 board
./nqueens 8 --count       # print only how many solutions exist for 8x8
./nqueens 6 --all         # board size 6, print every solution
./nqueens --help          # show usage
```

Board sizes from `1` to `64` are accepted. For the standard 8×8 board there
are 92 solutions.

## Game Rules

1. The board is an N×N grid of squares.
2. Exactly N queens must be placed on the board.
3. No two queens may share a row.
4. No two queens may share a column.
5. No two queens may share a diagonal. A diagonal is any set of squares whose
   row and column change together, in either the `\` direction or the `/`
   direction.
6. The puzzle is solved when all N queens are placed under those constraints.
7. Some sizes have no solution: N = 2 and N = 3 are impossible. N = 1 has one
   solution, N = 4 has two, N = 8 has 92.

A solution is drawn with `Q` for a queen and `.` for an empty square:

```text
.Q..
...Q
Q...
..Q.

Solution #1
```

## How the Solver Works

### Board representation

Queens are stored one per row:

```c
int queens[row] = column;
```

Because the search places exactly one queen in each row and never revisits a
row, **row conflicts are impossible by construction**. Only columns and the two
diagonal directions need to be checked.

Three lookup arrays make each conflict test O(1):

| Array          | Index          | Meaning                          |
| -------------- | -------------- | -------------------------------- |
| `col[c]`       | column `c`     | a queen already uses column `c`  |
| `diag[r + c]`  | `0 .. 2N-2`    | the `\` diagonal through `(r,c)` |
| `anti[r - c + N]` | `0 .. 2N-1` | the `/` diagonal through `(r,c)` |

Squares on the same `\` diagonal have the same `r + c`, and squares on the same
`/` diagonal have the same `r - c`. Adding `N` keeps the `anti` index
non-negative.

### Backtracking search

`solve(s, row)` processes one row at a time:

1. If `row == N`, every queen has been placed. Increment the solution counter,
   optionally print the board, and report success so the caller can stop early
   unless `--all` was given.
2. Otherwise, try every column `c` from `0` to `N-1`:
   - Skip the column if `col[c]`, `diag[row + c]`, or `anti[row - c + N]` is
     set.
   - Place the queen by recording `queens[row] = c` and marking the three
     arrays.
   - Recurse to `row + 1`.
   - If the recursion asks to stop (first solution already printed), propagate
     that request immediately.
   - Otherwise **backtrack**: unmark the column and both diagonals and try the
     next column.
3. If no column works, return failure so the previous row tries another
   position.

This is a depth-first search with constraint pruning. A partial placement is
abandoned as soon as it creates a column or diagonal conflict, so large parts of
the `N!` search space are never visited. Memory use is O(N), and the search is
complete: with `--all` or `--count` every valid placement is eventually
enumerated.

### Command-line options

- `N` — board size, default `8`.
- `--all` — print every solution and its board.
- `--count` — suppress boards and print only the final count. The search still
  visits all solutions.
- Without `--all` or `--count`, the solver stops after the first solution.

`N = 1` is handled directly, and `N = 2` or `N = 3` print that no solution
exists.

## Source File

- `nqueens.c` — argument parsing, board printing, and the backtracking solver.

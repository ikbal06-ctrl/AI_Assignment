# Tic-Tac-Toe

A command-line Tic-Tac-Toe game in C. You play against a computer that uses
the **minimax algorithm**, so it examines every possible continuation and never
loses. The best result a perfect human player can achieve is a draw.

## Build and Run

```bash
gcc -std=c11 -O2 -Wall -Wextra -o tic_tac_toe tic_tac_toe.c
```

Any C11 compiler works; `cc` or `clang` can replace `gcc` in the command.

```bash
./tic_tac_toe              # You play X; the computer plays O
./tic_tac_toe --human O    # You play O; the computer plays X and moves first
./tic_tac_toe --demo       # Computer plays both sides
./tic_tac_toe --help       # Show usage
```

## Board Positions

Moves are entered as numbers from `1` to `9`:

```text
 1 | 2 | 3
---+---+---
 4 | 5 | 6
---+---+---
 7 | 8 | 9
```

After each move, the board is displayed with `X` and `O` in occupied squares.
Empty squares keep their position numbers.

## Game Rules

1. The game is played on a 3×3 board.
2. `X` always moves first. Players alternate turns after that.
3. On each turn, a player places one mark in an empty square.
4. A mark cannot be moved, removed, or placed on an occupied square.
5. The first player to get three marks in a straight line wins. A line may be:
   - any of the 3 horizontal rows,
   - any of the 3 vertical columns,
   - either of the 2 diagonals.
6. If all nine squares are filled and neither player has three in a row, the
   game ends in a draw.
7. The game ends immediately when a player wins; no further moves are made.

## How the Solver Works

### Board representation

The board is a one-dimensional array of nine characters:

```c
char board[9];
```

Each element is `' '` for an empty square, `'X'`, or `'O'`.

### Detecting a finished game

`game_result()` checks the eight possible winning lines. It returns:

- `'X'` if X has three in a row,
- `'O'` if O has three in a row,
- `'D'` if the board is full with no winner,
- `' '` if the game should continue.

### Minimax search

The computer evaluates each legal move with `minimax()`. Minimax explores the
game tree recursively, assuming that both players always choose their best
available move:

- On the computer's turn, it selects the move with the **maximum** score.
- On the opponent's turn, it assumes the opponent selects the move with the
  **minimum** score.
- Once a terminal position is reached, the position is scored from the
  computer's point of view:
  - a computer win gives a large positive score,
  - a computer loss gives a large negative score,
  - a draw gives `0`.

The search also tracks depth:

- A win is slightly better if it happens sooner.
- A loss is slightly less bad if it can be delayed.

This prevents the computer from making pointless moves after the outcome has
already been decided.

### Choosing a move

`choose_ai_move()` tries every empty square, calls minimax for each resulting
position, and plays the move with the highest score.

When several moves are equally good, the search tries positions in a natural
order: centre first, then corners, then edges. This provides deterministic
tie-breaking without weakening the computer's play.

### Why the computer cannot lose

Tic-Tac-Toe has only nine squares, so the entire game tree is small. The
computer searches every reachable position rather than relying on heuristics.
If any move can prevent a loss, minimax finds it; if a forced win exists, the
computer takes it. Therefore:

- the computer wins if the human makes a mistake,
- the game is drawn if the human plays perfectly,
- the human cannot force a win against the computer.

Running `./tic_tac_toe --demo` shows this in practice: both sides play
perfectly, so the game ends in a draw.

## Source File

- `tic_tac_toe.c` — game loop, board display, input handling, result detection,
  and minimax solver.

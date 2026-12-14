/*
 * N-Queens Problem Solver
 * -----------------------
 * Places N non-attacking queens on an N x N chessboard.
 *
 * Build:   cc -O2 -Wall -Wextra -o nqueens nqueens.c
 * Usage:   ./nqueens [N] [--all | --count]
 *
 *   N        Board size (default 8)
 *   --all    Print every solution (default: stop after the first)
 *   --count  Only print the number of solutions
 *
 * Board representation: queens[r] = column of the queen in row r.
 * Only one queen can occupy a row, and we place them row by row,
 * so row conflicts are impossible by construction. We only need to
 * test column and diagonal conflicts.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int n;         /* board size                     */
    int *queens;   /* queens[row] = column            */
    int *col;      /* col[c]         : column used?   */
    int *diag;     /* diag[r + c]    : "\" diagonal    */
    int *anti;     /* anti[r - c + n] : "/" diagonal  */
    long solutions;
} Solver;

static int g_print_all = 0;
static int g_count_only = 0;

static void print_board(const Solver *s)
{
    for (int r = 0; r < s->n; r++) {
        for (int c = 0; c < s->n; c++)
            putchar(c == s->queens[r] ? 'Q' : '.');
        putchar('\n');
    }
    putchar('\n');
}

/*
 * Try to place a queen in the given row. Returns 1 if the search
 * should stop early (a solution was printed and we only want one).
 */
static int solve(Solver *s, int row)
{
    if (row == s->n) {
        s->solutions++;
        if (g_count_only)
            return 0;
        print_board(s);
        printf("Solution #%ld\n\n", s->solutions);
        return g_print_all ? 0 : 1;   /* stop after first unless --all */
    }

    for (int c = 0; c < s->n; c++) {
        int d  = row + c;
        int ad = row - c + s->n;

        if (s->col[c] || s->diag[d] || s->anti[ad])
            continue;

        /* Place queen */
        s->queens[row] = c;
        s->col[c] = s->diag[d] = s->anti[ad] = 1;

        if (solve(s, row + 1))
            return 1;                 /* propagate early stop */

        /* Backtrack */
        s->col[c] = s->diag[d] = s->anti[ad] = 0;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int n = 8;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--all") == 0) {
            g_print_all = 1;
        } else if (strcmp(argv[i], "--count") == 0) {
            g_count_only = 1;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s [N] [--all | --count]\n", argv[0]);
            return 0;
        } else {
            char *end;
            long v = strtol(argv[i], &end, 10);
            if (*end != '\0' || v < 1 || v > 64) {
                fprintf(stderr, "Invalid board size: %s (expected 1..64)\n", argv[i]);
                return 1;
            }
            n = (int)v;
        }
    }

    Solver s;
    s.n         = n;
    s.solutions = 0;
    s.queens    = calloc((size_t)n, sizeof *s.queens);
    s.col       = calloc((size_t)n, sizeof *s.col);
    s.diag      = calloc((size_t)(2 * n), sizeof *s.diag);
    s.anti      = calloc((size_t)(2 * n), sizeof *s.anti);

    if (!s.queens || !s.col || !s.diag || !s.anti) {
        fprintf(stderr, "Out of memory\n");
        free(s.queens); free(s.col); free(s.diag); free(s.anti);
        return 1;
    }

    if (n == 1) {
        s.solutions = 1;
        if (!g_count_only) { print_board(&s); printf("Solution #1\n\n"); }
    } else if (n >= 2 && n <= 3 && !g_count_only) {
        printf("No solution exists for N = %d.\n", n);
    } else {
        solve(&s, 0);
    }

    printf("N = %d: %ld solution(s) found\n", n, s.solutions);

    free(s.queens); free(s.col); free(s.diag); free(s.anti);
    return 0;
}

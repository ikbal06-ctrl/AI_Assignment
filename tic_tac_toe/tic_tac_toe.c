/*
 * Tic-Tac-Toe with an unbeatable minimax AI
 * -----------------------------------------
 * A human plays against a computer that examines every possible
 * continuation of the game. Because tic-tac-toe is small, the computer
 * can choose the best move by complete search and therefore never loses.
 *
 * Build:   cc -std=c11 -O2 -Wall -Wextra -o tic_tac_toe tic_tac_toe.c
 * Usage:   ./tic_tac_toe [--human X|O] [--demo]
 *
 *   --human X   Human plays X (default; X moves first)
 *   --human O   Human plays O, so the computer moves first
 *   --demo      Computer plays both sides (useful for a quick demo)
 *   --help      Show usage
 *
 * Board positions:
 *
 *      1 | 2 | 3
 *     ---+---+---
 *      4 | 5 | 6
 *     ---+---+---
 *      7 | 8 | 9
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EMPTY ' '
#define DRAW  'D'

/* Search results are returned from the AI's point of view. */
#define WIN_SCORE  1000
#define LOSE_SCORE (-WIN_SCORE)

/* Trying the centre first, then corners, then edges gives natural-looking
 * tie-breaking among moves that are all equally good. */
static const int move_order[9] = {4, 0, 2, 6, 8, 1, 3, 5, 7};

static char opponent(char player)
{
    return player == 'X' ? 'O' : 'X';
}

/*
 * Returns:
 *   'X'     if X has won
 *   'O'     if O has won
 *   DRAW    if the board is full with no winner
 *   EMPTY   if the game is still in progress
 */
static char game_result(const char board[9])
{
    static const int lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8}, /* rows      */
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, /* columns   */
        {0, 4, 8}, {2, 4, 6}             /* diagonals */
    };

    for (int i = 0; i < 8; i++) {
        int a = lines[i][0];
        int b = lines[i][1];
        int c = lines[i][2];

        if (board[a] != EMPTY && board[a] == board[b] && board[a] == board[c])
            return board[a];
    }

    for (int i = 0; i < 9; i++) {
        if (board[i] == EMPTY)
            return EMPTY;       /* at least one move is still available */
    }
    return DRAW;
}

static void print_board(const char board[9])
{
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            int i = row * 3 + col;
            char cell = board[i] == EMPTY ? (char)('1' + i) : board[i];
            putchar(cell);
            if (col < 2)
                fputs(" | ", stdout);
        }
        putchar('\n');
        if (row < 2)
            fputs("---+---+---\n", stdout);
    }
    putchar('\n');
}

/*
 * Exhaustive minimax search.
 *
 * board : current position
 * ai    : the computer's symbol (maximising player)
 * turn  : whose turn it is in this search node
 * depth : number of moves already made from the current position
 *
 * The returned score is from the AI's point of view:
 *   positive = good for the AI, negative = bad for the AI, 0 = draw.
 *
 * Subtracting depth from a win score makes the AI prefer winning sooner,
 * and adding depth to a loss score makes it prefer losing later.
 */
static int minimax(char board[9], char ai, char turn, int depth)
{
    char result = game_result(board);

    if (result == ai)
        return WIN_SCORE - depth;
    if (result == opponent(ai))
        return LOSE_SCORE + depth;
    if (result == DRAW)
        return 0;

    if (turn == ai) {
        int best = LOSE_SCORE;

        for (int k = 0; k < 9; k++) {
            int i = move_order[k];
            if (board[i] != EMPTY)
                continue;

            board[i] = turn;
            int score = minimax(board, ai, opponent(turn), depth + 1);
            board[i] = EMPTY;

            if (score > best)
                best = score;
        }
        return best;
    } else {
        int best = WIN_SCORE;

        for (int k = 0; k < 9; k++) {
            int i = move_order[k];
            if (board[i] != EMPTY)
                continue;

            board[i] = turn;
            int score = minimax(board, ai, opponent(turn), depth + 1);
            board[i] = EMPTY;

            if (score < best)
                best = score;
        }
        return best;
    }
}

/* Return the best move (0..8) for the given symbol. */
static int choose_ai_move(char board[9], char ai)
{
    int best_move = -1;
    int best_score = LOSE_SCORE;

    for (int k = 0; k < 9; k++) {
        int i = move_order[k];
        if (board[i] != EMPTY)
            continue;

        board[i] = ai;
        int score = minimax(board, ai, opponent(ai), 1);
        board[i] = EMPTY;

        if (score > best_score) {
            best_score = score;
            best_move = i;
        }
    }

    return best_move;
}

/* Read a move from stdin. Returns 0 on EOF, -1 on invalid input. */
static int read_human_move(int *move)
{
    char line[128];

    if (fgets(line, sizeof line, stdin) == NULL)
        return 0;

    char *end;
    long value = strtol(line, &end, 10);

    while (isspace((unsigned char)*end))
        end++;

    if (end == line || *end != '\0' || value < 1 || value > 9)
        return -1;

    *move = (int)value - 1;
    return 1;
}

static void print_usage(const char *program)
{
    printf("Usage: %s [--human X|O] [--demo]\n", program);
    printf("  --human X   You play X; X moves first (default)\n");
    printf("  --human O   You play O; the computer moves first\n");
    printf("  --demo      Let the computer play both sides\n");
}

int main(int argc, char **argv)
{
    char human = 'X';
    int demo = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--demo") == 0) {
            demo = 1;
        } else if (strcmp(argv[i], "--human") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Missing symbol after --human (use X or O)\n");
                return 1;
            }
            const char *symbol = argv[++i];
            human = (char)toupper((unsigned char)symbol[0]);
            if (symbol[1] != '\0' || (human != 'X' && human != 'O')) {
                fprintf(stderr, "Invalid symbol '%s' (use X or O)\n", symbol);
                return 1;
            }
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if (demo)
        printf("Demo: computer (X) vs computer (O).\n\n");
    else
        printf("You are %c. The computer is %c. Enter a number 1-9.\n\n",
               human, opponent(human));

    char board[9];
    memset(board, EMPTY, sizeof board);

    char ai = opponent(human);
    char turn = 'X';
    int move_count = 0;

    print_board(board);

    for (;;) {
        char result = game_result(board);
        if (result != EMPTY)
            break;

        int move;

        if (demo || turn == ai) {
            char computer = turn;   /* in demo mode both sides are computer */
            move = choose_ai_move(board, computer);
            printf("Computer (%c) plays %d\n", computer, move + 1);
        } else {
            for (;;) {
                printf("Your move (%c): ", human);
                fflush(stdout);

                int status = read_human_move(&move);
                if (status == 0) {
                    printf("\nInput closed; game stopped.\n");
                    return 0;
                }
                if (status < 0) {
                    printf("Please enter a number from 1 to 9.\n");
                    continue;
                }
                if (board[move] != EMPTY) {
                    printf("That square is already taken.\n");
                    continue;
                }
                break;
            }
        }

        board[move] = turn;
        turn = opponent(turn);
        move_count++;

        print_board(board);
    }

    char result = game_result(board);

    if (result == DRAW)
        printf("Draw! The board is full and neither side has three in a row.\n");
    else if (demo)
        printf("Computer (%c) wins after %d moves.\n", result, move_count);
    else if (result == human)
        printf("You win! (This should not happen against perfect play.)\n");
    else
        printf("Computer (%c) wins after %d moves.\n", result, move_count);

    return 0;
}

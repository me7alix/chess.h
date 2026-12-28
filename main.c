#include <stdio.h>
#include <unistd.h>

#define CHESS_IMPLEMENTATION
#include "chess.h"

void render_board(FILE *f, ChessPos *from, ChessBoard *cb) {
	ChessMoves moves;
	if (from) moves = chess_get_moves(cb, *from);

	for (int i = 0; i < 8; i++) {
		fprintf(f, "\033[90m%d\033[0m", 8 - i);

		for (int j = 0; j < 8; j++) {
			ChessPiece p = cb->board[i][j];

			if (p.kind != CHS_EMPTY) {
				fprintf(f, p.side == CHS_WHITE ? "\033[36m" : "\033[34m");
			}

			if (from) {
				for (int k = 0; k < moves.count; k++) {
					if (moves.to[k].row == i && moves.to[k].col == j) {
						fprintf(f, "\033[33m");
					}
				}
			}

			char c;
			switch (p.kind) {
				case CHS_KING:   c = 'K'; break;
				case CHS_KNIGHT: c = 'N'; break;
				case CHS_QUEEN:  c = 'Q'; break;
				case CHS_ROOK:   c = 'R'; break;
				case CHS_BISHOP: c = 'B'; break;
				case CHS_EMPTY:  c = 'o'; break;
				case CHS_PAWN:   c = 'i'; break;
			}

			fprintf(f, " %c\033[0m", c);
		}

		fprintf(f, "\n");
	}

	fprintf(f, "\033[90m  a b c d e f g h\n\033[0m");
}

static void wait_enter() {
	static int c;
	while ((c = getchar()) != '\n' && c != EOF);
}

static ChessPos get_pos() {
	int col = getchar();
	int row = getchar();
	return (ChessPos){
		7 - (row - '1'),
		col - 'a'
	};
}

static void render_all(ChessBoard *cb, ChessPos *from, char *last_move) {
	printf("\033[H");
	printf("\033[2J");
	render_board(stdout, from, cb);
	printf("\n");
	printf("last move: %s\n", last_move);
	printf("%s: ", !from ? "from" : "to");
}

int main() {
	ChessBoard cb = chess_new_board();
	char last_move[256] = "_";

	while (true) {
		render_all(&cb, NULL, last_move);

		ChessPos from = get_pos();
		wait_enter();

		render_all(&cb, &from, last_move);

		ChessPos to = get_pos();
		wait_enter();

		ChessMoveResult res = chess_move(&cb, from, to);
		switch (res) {
		case CHS_MOVE_OK:
			cb.side_to_move = !cb.side_to_move;
			sprintf(last_move, "ok");
			break;
		case CHS_MOVE_NOT_IN_BOUNDS:
			sprintf(last_move, "not in bounds");
			break;
		case CHS_MOVE_WRONG_SIDE:
			sprintf(last_move, "wrong side");
			break;
		case CHS_MOVE_INVALID:
			sprintf(last_move, "invalid");
		}

		if (res == CHS_MOVE_OK) {
			ChessMinimaxResult mm_res = chess_minimax(cb, CHS_BLACK);
			if (chess_move(&cb, mm_res.from, mm_res.to) != CHS_MOVE_OK) {
				sprintf(last_move, "bot cannot move");
			}
			cb.side_to_move = !cb.side_to_move;
		}
	}

	return 0;
}

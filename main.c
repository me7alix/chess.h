#include <stdio.h>
#include <unistd.h>

#define CHESS_IMPLEMENTATION
#include "chess.h"

void render_board(ChessPos *from, ChessBoard *cb) {
	ChessMoves moves;
	if (from) moves = chess_get_moves(cb, *from);

	for (int i = 0; i < 8; i++) {
		printf("\033[90m%d\033[0m", 8 - i);

		for (int j = 0; j < 8; j++) {
			ChessPiece p = cb->board[i][j];

			if (p.kind != CHS_EMPTY) {
				printf(p.side == CHS_WHITE ? "\033[38;5;54m" : "\033[30m");
			}

			if ((i + j) % 2 == 0) {
				printf("\033[47m");
			} else {
				printf("\033[100m");
			}

			if (from) {
				for (int k = 0; k < moves.count; k++) {
					if (moves.to[k].row == i && moves.to[k].col == j) {
						printf("\033[43m");
						break;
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
				case CHS_EMPTY:  c = ' '; break;
				case CHS_PAWN:   c = 'i'; break;
			}

			printf(" %c\033[0m", c);
		}

		printf("\n");
	}

	printf("\033[90m  a b c d e f g h\n\033[0m");
	printf("\033[49m");
}

static void wait_enter() {
	int c;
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

static void render_all(ChessBoard *cb, ChessPos *from, char *msg) {
	printf("\033[H");
	printf("\033[2J");
	render_board(from, cb);
	printf("\n");
	printf("msg: %s\n", msg);
	printf("%s: ", !from ? "from" : "to");
}

int main() {
	ChessBoard cb = chess_new_board();
	char *msg = "your turn";

	for (;;) {
		render_all(&cb, NULL, msg);

		ChessPos from = get_pos();
		wait_enter();

		render_all(&cb, &from, msg);

		ChessPos to = get_pos();
		wait_enter();

		ChessBoard scb = cb;
		ChessMoveResult res = chess_move(&cb, from, to);

		switch (res.code) {
			case CHS_MOVE_OK:            msg = "your turn";        break;
			case CHS_MOVE_NOT_IN_BOUNDS: msg = "invalid position"; break;
			case CHS_MOVE_WRONG_SIDE:    msg = "not your piece";   break;
			case CHS_MOVE_INVALID:       msg = "invalid move";     break;
		}

		if (res.code == CHS_MOVE_OK) {
			if (chess_is_in_check(&cb)) {
				msg = "your king is in check";
				cb = scb;
				continue;
			}

			cb.side_to_move = !cb.side_to_move;

			if (chess_is_checkmate(cb)) {
				render_all(&cb, NULL, "checkmate! you win!");
				printf("\n");
				return 0;
			}

			render_all(&cb, NULL, "bot is thinking...");

			ChessMinimaxResult mm_res = chess_minimax(cb);
			if (chess_move(&cb, mm_res.from, mm_res.to).code != CHS_MOVE_OK) {
				render_all(&cb, NULL, "bot cannot move");
				printf("\n");
				return 0;
			}

			cb.side_to_move = !cb.side_to_move;

			if (chess_is_checkmate(cb)) {
				render_all(&cb, NULL, "checkmate! bot wins!");
				printf("\n");
				return 0;
			}
		}
	}

	return 0;
}

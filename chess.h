#ifndef CHESS_H_
#define CHESS_H_

typedef struct {
	unsigned char row;
	unsigned char col;
} ChessPos;

typedef enum {
	CHS_MOVE_OK,
	CHS_MOVE_INVALID,
	CHS_MOVE_NOT_IN_BOUNDS,
	CHS_MOVE_WRONG_SIDE,
} ChessMoveResult;

typedef unsigned char
	ChessSide;
enum {
	CHS_WHITE = 0,
	CHS_BLACK = 1,
};

typedef unsigned char
	ChessPieceKind;
enum {
	CHS_EMPTY = 0,
	CHS_KING,
	CHS_QUEEN,
	CHS_ROOK,
	CHS_BISHOP,
	CHS_KNIGHT,
	CHS_PAWN,
};

typedef struct {
	ChessSide side;
	ChessPieceKind kind;
} ChessPiece;

typedef struct {
	ChessPos to[32];
	unsigned count;
} ChessMoves;

typedef struct {
	ChessPiece board[8][8];
	ChessSide side_to_move;
} ChessBoard;

ChessBoard chess_new_board();
ChessMoveResult chess_move(ChessBoard *cb, ChessPos from, ChessPos to);

#endif

#ifdef CHESS_IMPLEMENTATION

static inline int chess_in_bounds(ChessPos pos) {
	return pos.row >= 0 && pos.row < 8 && pos.col >= 0 && pos.col < 8;
}

ChessBoard chess_new_board() {
	ChessBoard cb = {0};
	cb.side_to_move = CHS_WHITE;

	static ChessPieceKind line[] = {
		CHS_ROOK, CHS_KNIGHT, CHS_BISHOP, CHS_QUEEN,
		CHS_KING, CHS_BISHOP, CHS_KNIGHT, CHS_ROOK
	};

	for (int i = 0; i < 8; i++) {
		cb.board[1][i] = (ChessPiece){CHS_BLACK, CHS_PAWN};
		cb.board[6][i] = (ChessPiece){CHS_WHITE, CHS_PAWN};
		cb.board[0][i] = (ChessPiece){CHS_BLACK, line[i]};
		cb.board[7][i] = (ChessPiece){CHS_WHITE, line[i]};
	}

	return cb;
}

static inline ChessMoveResult chess_valid_side_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessPiece fp = cb->board[from.row][from.col];
	ChessPiece tp = cb->board[to.row][to.col];

	if (cb->side_to_move != fp.side) {
		return CHS_MOVE_WRONG_SIDE;
	}

	if (fp.side == tp.side && tp.kind != CHS_EMPTY) {
		return CHS_MOVE_INVALID;
	}

	return CHS_MOVE_OK;
}

ChessMoveResult chess_valid_pawn_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res != CHS_MOVE_OK) return res;

	ChessPiece fp = cb->board[from.row][from.col];
	ChessPiece tp = cb->board[to.row][to.col];
	int white = fp.side == CHS_WHITE;
	int move = white ? -1 : +1;

	if (tp.kind == CHS_EMPTY) {
		if (from.row == (white ? 6 : 1)) {
			if (from.row + move == to.row && from.col == to.col) {
				return CHS_MOVE_OK;
			} else if (from.row + move * 2 == to.row && from.col == to.col) {
				return CHS_MOVE_OK;
			}
		} else if (from.row + move == to.row && from.col == to.col) {
			return CHS_MOVE_OK;
		}
	} else {
		int dc = to.col - from.col;
		if (dc < 0) dc *= -1;
		if (from.row + move == to.row && dc == 1 && tp.kind != CHS_EMPTY) {
			return CHS_MOVE_OK;
		}
	}

	return CHS_MOVE_INVALID;
}

ChessMoveResult chess_valid_knight_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	if ((dr == 2 && dc == 1) || (dr == 1 && dc == 2)) {
		return CHS_MOVE_OK;
	}

	return CHS_MOVE_INVALID;
}

#define CHS_MIN(a, b) ((a) < (b) ? (a) : (b))
#define CHS_MAX(a, b) ((a) > (b) ? (a) : (b))

ChessMoveResult chess_valid_rook_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	if (dr == 0 || dc == 0) {
		if (dr == 0) {
			int minc = CHS_MIN(from.col, to.col);
			int maxc = CHS_MAX(from.col, to.col);
			for (int i = minc + 1; i < maxc; i++) {
				if (cb->board[from.row][i].kind != CHS_EMPTY) {
					return CHS_MOVE_INVALID;
				}
			}
		} else if (dc == 0) {
			int minr = CHS_MIN(from.row, to.row);
			int maxr = CHS_MAX(from.row, to.row);
			for (int i = minr + 1; i < maxr; i++) {
				if (cb->board[i][from.col].kind != CHS_EMPTY) {
					return CHS_MOVE_INVALID;
				}
			}
		}
		return CHS_MOVE_OK;
	}

	return CHS_MOVE_INVALID;
}

ChessMoveResult chess_valid_bishop_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	int dx = ((int)to.col - from.col) > 0 ? 1 : -1;
	int dy = ((int)to.row - from.row) > 0 ? 1 : -1;

	if (dr == dc) {
		for (int i = from.row + dy, j = from.col + dx; i != to.row; i+=dy, j+=dx) {
			if (cb->board[i][j].kind != CHS_EMPTY) {
				return CHS_MOVE_INVALID;
			}
		}
		return CHS_MOVE_OK;
	}

	return CHS_MOVE_INVALID;
}

ChessMoveResult chess_valid_king_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	if (dr <= 1 && dc <= 1) {
		return CHS_MOVE_OK;
	}

	return CHS_MOVE_INVALID;
}

ChessMoveResult chess_valid_queen_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	int dx = ((int)to.col - from.col) > 0 ? 1 : -1;
	int dy = ((int)to.row - from.row) > 0 ? 1 : -1;

	if (dr == dc) {
		for (int i = from.row + dy, j = from.col + dx; i != to.row; i+=dy, j+=dx) {
			if (cb->board[i][j].kind != CHS_EMPTY) {
				return CHS_MOVE_INVALID;
			}
		}
		return CHS_MOVE_OK;
	} else if (dr == 0 || dc == 0) {
		if (dr == 0) {
			int minc = CHS_MIN(from.col, to.col);
			int maxc = CHS_MAX(from.col, to.col);
			for (int i = minc + 1; i < maxc; i++) {
				if (cb->board[from.row][i].kind != CHS_EMPTY) {
					return CHS_MOVE_INVALID;
				}
			}
		} else if (dc == 0) {
			int minr = CHS_MIN(from.row, to.row);
			int maxr = CHS_MAX(from.row, to.row);
			for (int i = minr + 1; i < maxr; i++) {
				if (cb->board[i][from.col].kind != CHS_EMPTY) {
					return CHS_MOVE_INVALID;
				}
			}
		}
		return CHS_MOVE_OK;
	}

	return CHS_MOVE_INVALID;
}

ChessMoves chess_get_moves(ChessBoard *cb, ChessPos from) {
	ChessPiece *fp = &cb->board[from.row][from.col];
	ChessMoves moves = {0};

	ChessMoveResult (*valf)(ChessBoard*, ChessPos, ChessPos);
	switch (fp->kind) {
		case CHS_PAWN:   valf = chess_valid_pawn_move;   break;
		case CHS_KNIGHT: valf = chess_valid_knight_move; break;
		case CHS_ROOK:   valf = chess_valid_rook_move;   break;
		case CHS_BISHOP: valf = chess_valid_bishop_move; break;
		case CHS_KING:   valf = chess_valid_king_move;   break;
		case CHS_QUEEN:  valf = chess_valid_queen_move;  break;
		default: return moves;
	}

	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			ChessPos to = {i, j};
			ChessMoveResult res = valf(cb, from, to);
			if (res == CHS_MOVE_OK) {
				moves.to[moves.count++] = to;
			}
		}
	}

	return moves;
}

ChessMoveResult chess_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	if (!chess_in_bounds(from) || !chess_in_bounds(to)) {
		return CHS_MOVE_NOT_IN_BOUNDS;
	}

	ChessPiece *fp = &cb->board[from.row][from.col];
	ChessPiece *tp = &cb->board[to.row][to.col];

	ChessMoveResult res;
	switch (fp->kind) {
		case CHS_PAWN:   res = chess_valid_pawn_move   (cb, from, to); break;
		case CHS_KNIGHT: res = chess_valid_knight_move (cb, from, to); break;
		case CHS_ROOK:   res = chess_valid_rook_move   (cb, from, to); break;
		case CHS_BISHOP: res = chess_valid_bishop_move (cb, from, to); break;
		case CHS_KING:   res = chess_valid_king_move   (cb, from, to); break;
		case CHS_QUEEN:  res = chess_valid_queen_move  (cb, from, to); break;
		default: return CHS_MOVE_INVALID;
	}

	if (res != CHS_MOVE_OK) {
		return res;
	}

	*tp = *fp;
	fp->kind = CHS_EMPTY;

	return CHS_MOVE_OK;
}

#endif

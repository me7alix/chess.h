#ifndef CHESS_H_
#define CHESS_H_

typedef struct {
	unsigned char row;
	unsigned char col;
} ChessPos;

typedef struct {
	enum {
		CHS_MOVE_OK = 0,
		CHS_MOVE_INVALID,
		CHS_MOVE_NOT_IN_BOUNDS,
		CHS_MOVE_WRONG_SIDE,
	} code;
	enum {
		CHS_CSTL_NONE,
		CHS_CSTL_LEFT,
		CHS_CSTL_RIGHT,
	} castling;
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
	_CHS_PIECE_CNT,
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
	ChessPiece arr[16];
	unsigned count;
} ChessPieces;

typedef unsigned char
	ChessCastlingState;
enum {
	CHS_CSTLST_NONE       = 0,
	CHS_CSTLST_LEFT_ROOK  = 1 << 0,
	CHS_CSTLST_RIGHT_ROOK = 1 << 1,
	CHS_CSTLST_KING       = 1 << 2,
};

typedef struct {
	ChessPiece board[8][8];
	ChessSide side_to_move;
	ChessCastlingState white_castling;
	ChessCastlingState black_castling;
} ChessBoard;

typedef struct {
	float score;
	ChessPos from;
	ChessPos to;
} ChessMinimaxResult;

ChessBoard chess_new_board();
ChessMoveResult chess_move(ChessBoard *cb, ChessPos from, ChessPos to);
ChessMoves chess_get_moves(ChessBoard *cb, ChessPos from);
ChessMinimaxResult chess_minimax(ChessBoard cb);
int chess_calc_material(ChessBoard *cb, ChessSide side);
int chess_is_in_check(ChessBoard *cb);
int chess_is_checkmate(ChessBoard cb);

#endif

#ifdef CHESS_IMPLEMENTATION

#define CHS_MRES(code) ((ChessMoveResult){code})

static inline int chess_in_bounds(ChessPos pos) {
	return pos.row >= 0 && pos.row < 8 && pos.col >= 0 && pos.col < 8;
}

ChessBoard chess_new_board() {
	ChessBoard cb = {0};
	cb.side_to_move = CHS_WHITE;
	cb.white_castling = CHS_CSTLST_KING | CHS_CSTLST_LEFT_ROOK | CHS_CSTLST_RIGHT_ROOK;
	cb.black_castling = CHS_CSTLST_KING | CHS_CSTLST_LEFT_ROOK | CHS_CSTLST_RIGHT_ROOK;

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
	if (!chess_in_bounds(from) || !chess_in_bounds(to)) {
		return CHS_MRES(CHS_MOVE_NOT_IN_BOUNDS);
	}

	ChessPiece fp = cb->board[from.row][from.col];
	ChessPiece tp = cb->board[to.row][to.col];

	if (cb->side_to_move != fp.side) {
		return CHS_MRES(CHS_MOVE_WRONG_SIDE);
	}

	if (fp.side == tp.side && tp.kind != CHS_EMPTY) {
		return CHS_MRES(CHS_MOVE_INVALID);
	}

	return CHS_MRES(CHS_MOVE_OK);
}

ChessMoveResult chess_valid_pawn_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res.code != CHS_MOVE_OK) return res;

	ChessPiece fp = cb->board[from.row][from.col];
	ChessPiece tp = cb->board[to.row][to.col];
	int white = fp.side == CHS_WHITE;
	int move = white ? -1 : +1;

	if (tp.kind == CHS_EMPTY) {
		if (from.row == (white ? 6 : 1)) {
			if (from.row + move == to.row && from.col == to.col) {
				return CHS_MRES(CHS_MOVE_OK);
			} else if (from.row + move * 2 == to.row && from.col == to.col) {
				if (cb->board[from.row + move][from.col].kind == CHS_EMPTY) {
					return CHS_MRES(CHS_MOVE_OK);
				}
			}
		} else if (from.row + move == to.row && from.col == to.col) {
			return CHS_MRES(CHS_MOVE_OK);
		}
	} else {
		int dc = to.col - from.col;
		if (dc < 0) dc *= -1;
		if (from.row + move == to.row && dc == 1 && tp.kind != CHS_EMPTY) {
			return CHS_MRES(CHS_MOVE_OK);
		}
	}

	return CHS_MRES(CHS_MOVE_INVALID);
}

ChessMoveResult chess_valid_knight_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res.code != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	if ((dr == 2 && dc == 1) || (dr == 1 && dc == 2)) {
		return CHS_MRES(CHS_MOVE_OK);
	}

	return CHS_MRES(CHS_MOVE_INVALID);
}

#define CHS_MIN(a, b) ((a) < (b) ? (a) : (b))
#define CHS_MAX(a, b) ((a) > (b) ? (a) : (b))

ChessMoveResult chess_valid_rook_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res.code != CHS_MOVE_OK) return res;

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
					return CHS_MRES(CHS_MOVE_INVALID);
				}
			}
		} else if (dc == 0) {
			int minr = CHS_MIN(from.row, to.row);
			int maxr = CHS_MAX(from.row, to.row);
			for (int i = minr + 1; i < maxr; i++) {
				if (cb->board[i][from.col].kind != CHS_EMPTY) {
					return CHS_MRES(CHS_MOVE_INVALID);
				}
			}
		}
		return CHS_MRES(CHS_MOVE_OK);
	}

	return CHS_MRES(CHS_MOVE_INVALID);
}

ChessMoveResult chess_valid_bishop_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res.code != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	int dx = ((int)to.col - from.col) > 0 ? 1 : -1;
	int dy = ((int)to.row - from.row) > 0 ? 1 : -1;

	if (dr == dc) {
		for (int i = from.row + dy, j = from.col + dx; i != to.row; i+=dy, j+=dx) {
			if (cb->board[i][j].kind != CHS_EMPTY) {
				return CHS_MRES(CHS_MOVE_INVALID);
			}
		}
		return CHS_MRES(CHS_MOVE_OK);
	}

	return CHS_MRES(CHS_MOVE_INVALID);
}

ChessMoveResult chess_valid_king_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res.code != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	if (dr <= 1 && dc <= 1) {
		return CHS_MRES(CHS_MOVE_OK);
	}

	unsigned char row = cb->side_to_move == CHS_WHITE ? 7 : 0;
	ChessCastlingState cstl = cb->side_to_move == CHS_WHITE ? cb->white_castling : cb->black_castling;

	if (cstl & CHS_CSTLST_KING && cstl & CHS_CSTLST_RIGHT_ROOK) {
		if (to.row == row && to.col == 6) {
			if (
				cb->board[row][6].kind == CHS_EMPTY &&
				cb->board[row][5].kind == CHS_EMPTY
			) {
				if (chess_is_in_check(cb))
					return CHS_MRES(CHS_MOVE_INVALID);
				return (ChessMoveResult){
					.code = CHS_MOVE_OK,
					.castling = CHS_CSTL_RIGHT,
				};
			}
		}
	}

	if (cstl & CHS_CSTLST_KING && cstl & CHS_CSTLST_LEFT_ROOK) {
		if (to.row == row && to.col == 2) {
			if (
				cb->board[row][1].kind == CHS_EMPTY &&
				cb->board[row][2].kind == CHS_EMPTY &&
				cb->board[row][3].kind == CHS_EMPTY
			) {
				if (chess_is_in_check(cb))
					return CHS_MRES(CHS_MOVE_INVALID);
				return (ChessMoveResult){
					.code = CHS_MOVE_OK,
					.castling = CHS_CSTL_LEFT,
				};
			}
		}
	}

	return CHS_MRES(CHS_MOVE_INVALID);
}

ChessMoveResult chess_valid_queen_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessMoveResult res = chess_valid_side_move(cb, from, to);
	if (res.code != CHS_MOVE_OK) return res;

	int dr = to.row - from.row;
	if (dr < 0) dr *= -1;
	int dc = to.col - from.col;
	if (dc < 0) dc *= -1;

	int dx = ((int)to.col - from.col) > 0 ? 1 : -1;
	int dy = ((int)to.row - from.row) > 0 ? 1 : -1;

	if (dr == dc) {
		for (int i = from.row + dy, j = from.col + dx; i != to.row; i+=dy, j+=dx) {
			if (cb->board[i][j].kind != CHS_EMPTY) {
				return CHS_MRES(CHS_MOVE_INVALID);
			}
		}
		return CHS_MRES(CHS_MOVE_OK);
	} else if (dr == 0 || dc == 0) {
		if (dr == 0) {
			int minc = CHS_MIN(from.col, to.col);
			int maxc = CHS_MAX(from.col, to.col);
			for (int i = minc + 1; i < maxc; i++) {
				if (cb->board[from.row][i].kind != CHS_EMPTY) {
					return CHS_MRES(CHS_MOVE_INVALID);
				}
			}
		} else if (dc == 0) {
			int minr = CHS_MIN(from.row, to.row);
			int maxr = CHS_MAX(from.row, to.row);
			for (int i = minr + 1; i < maxr; i++) {
				if (cb->board[i][from.col].kind != CHS_EMPTY) {
					return CHS_MRES(CHS_MOVE_INVALID);
				}
			}
		}
		return CHS_MRES(CHS_MOVE_OK);
	}

	return CHS_MRES(CHS_MOVE_INVALID);
}

typedef ChessMoveResult (*ChessValidF)(ChessBoard*, ChessPos, ChessPos);

static inline ChessValidF chess_get_validf(ChessPieceKind kind) {
	switch (kind) {
		case CHS_PAWN:   return chess_valid_pawn_move;
		case CHS_KNIGHT: return chess_valid_knight_move;
		case CHS_ROOK:   return chess_valid_rook_move;
		case CHS_BISHOP: return chess_valid_bishop_move;
		case CHS_KING:   return chess_valid_king_move;
		case CHS_QUEEN:  return chess_valid_queen_move;
		default:         return NULL;
	}
}

static inline int chess_clamp(int n, int min, int max) {
	if (n < min) return min;
	if (n > max) return max;
	return n;
}

ChessMoves chess_get_moves(ChessBoard *cb, ChessPos from) {
	ChessPiece *fp = &cb->board[from.row][from.col];
	ChessMoves moves = {0};

	switch (fp->kind) {
		case CHS_PAWN: {
			int to_i = chess_clamp(from.row + 2, 0, 7);
			int to_j = chess_clamp(from.col + 1, 0, 7);
			for (int i = chess_clamp(from.row - 2, 0, 7); i <= to_i; i++) {
				for (int j = chess_clamp(from.col - 1, 0, 7); j <= to_j; j++) {
					ChessPos to = {i, j};
					ChessMoveResult res = chess_valid_pawn_move(cb, from, to);
					if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
				}
			}
		} break;

		case CHS_KNIGHT: {
			int to_i = chess_clamp(from.row+2, 0, 7);
			int to_j = chess_clamp(from.col+2, 0, 7);

			for (int i = chess_clamp(from.row-2, 0, 7); i <= to_i; i++) {
				for (int j = chess_clamp(from.col-2, 0, 7); j <= to_j; j++) {
					ChessPos to = {i, j};
					ChessMoveResult res = chess_valid_knight_move(cb, from, to);
					if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
				}
			}
		} break;

		case CHS_ROOK: {
			ChessPos to;
			ChessMoveResult res;

			for (int i = 0; i < 8; i++) {
				to = (ChessPos){from.row, i};
				res = chess_valid_rook_move(cb, from, to);
				if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;

				to = (ChessPos){i, from.col};
				res = chess_valid_rook_move(cb, from, to);
				if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
			}
		} break;

		case CHS_BISHOP: {
			ChessPos to;
			ChessMoveResult res;

			for (int i = 0; i < 8; i++) {
				int row = (i - from.col) + from.row;
				if (row >= 0 && row < 8) {
					to = (ChessPos){row, i};
					res = chess_valid_bishop_move(cb, from, to);
					if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
				}

				int col = -(i - from.col) + from.row;
				if (col >= 0 && col < 8) {
					to = (ChessPos){col, i};
					res = chess_valid_bishop_move(cb, from, to);
					if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
				}
			}
		} break;

		case CHS_KING: {
			ChessPos to;
			ChessMoveResult res;

			int to_i = chess_clamp(from.row+1, 0, 7);
			int to_j = chess_clamp(from.col+1, 0, 7);

			for (int i = chess_clamp(from.row-1, 0, 7); i <= to_i; i++) {
				for (int j = chess_clamp(from.col-1, 0, 7); j <= to_j; j++) {
					to = (ChessPos){i, j};
					res = chess_valid_king_move(cb, from, to);
					if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
				}
			}

			res = chess_valid_king_move(cb, from, to = (ChessPos){0, 2});
			if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;

			res = chess_valid_king_move(cb, from, to = (ChessPos){0, 6});
			if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;

			res = chess_valid_king_move(cb, from, to = (ChessPos){7, 2});
			if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;

			res = chess_valid_king_move(cb, from, to = (ChessPos){7, 6});
			if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
		} break;

		case CHS_QUEEN: {
			ChessPos to;
			ChessMoveResult res;

			for (int i = 0; i < 8; i++) {
				to = (ChessPos){from.row, i};
				res = chess_valid_rook_move(cb, from, to);
				if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;

				to = (ChessPos){i, from.col};
				res = chess_valid_rook_move(cb, from, to);
				if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;

				int row = (i - from.col) + from.row;
				if (row >= 0 && row < 8) {
					to = (ChessPos){row, i};
					res = chess_valid_bishop_move(cb, from, to);
					if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
				}

				int col = -(i - from.col) + from.row;
				if (col >= 0 && col < 8) {
					to = (ChessPos){col, i};
					res = chess_valid_bishop_move(cb, from, to);
					if (res.code == CHS_MOVE_OK) moves.to[moves.count++] = to;
				}
			}
		}
	}

	return moves;
}

void chess_apply_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessPiece *fp = &cb->board[from.row][from.col];
	ChessPiece *tp = &cb->board[to.row][to.col];

	if (fp->kind == CHS_KING) {
		ChessMoveResult res = chess_valid_king_move(cb, from, to);
		if (res.castling == CHS_CSTL_LEFT) {
			int row = cb->side_to_move == CHS_WHITE ? 7 : 0;
			cb->board[row][3] = cb->board[row][0];
			cb->board[row][0].kind = CHS_EMPTY;
		} else if (res.castling == CHS_CSTL_RIGHT) {
			int row = cb->side_to_move == CHS_WHITE ? 7 : 0;
			cb->board[row][5] = cb->board[row][7];
			cb->board[row][7].kind = CHS_EMPTY;
		}
	}

	*tp = *fp;
	fp->kind = CHS_EMPTY;

	ChessCastlingState *cstl = cb->side_to_move == CHS_WHITE ? &cb->white_castling : &cb->black_castling;
	if (tp->kind == CHS_PAWN) {
		if (tp->side == CHS_WHITE) {
			if (to.row == 0) tp->kind = CHS_QUEEN;
		} else if (tp->side == CHS_BLACK) {
			if (to.row == 7) tp->kind = CHS_QUEEN;
		}
	} else if (tp->kind == CHS_KING && *cstl & CHS_CSTLST_KING) {
		*cstl ^= CHS_CSTLST_KING;
	} else if (tp->kind == CHS_ROOK && from.col == 0 && *cstl & CHS_CSTLST_LEFT_ROOK) {
		*cstl ^= CHS_CSTLST_LEFT_ROOK;
	} else if (tp->kind == CHS_ROOK && from.col == 7 && *cstl & CHS_CSTLST_RIGHT_ROOK) {
		*cstl ^= CHS_CSTLST_RIGHT_ROOK;
	}
}

ChessMoveResult chess_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessPiece *fp = &cb->board[from.row][from.col];
	ChessPiece *tp = &cb->board[to.row][to.col];

	ChessValidF valf = chess_get_validf(fp->kind);
	if (!valf) return CHS_MRES(CHS_MOVE_INVALID);

	ChessMoveResult res = valf(cb, from, to);
	if (res.code != CHS_MOVE_OK) {
		return res;
	}

	if (res.castling == CHS_CSTL_LEFT) {
		int row = cb->side_to_move == CHS_WHITE ? 7 : 0;
		cb->board[row][3] = cb->board[row][0];
		cb->board[row][0].kind = CHS_EMPTY;
	} else if (res.castling == CHS_CSTL_RIGHT) {
		int row = cb->side_to_move == CHS_WHITE ? 7 : 0;
		cb->board[row][5] = cb->board[row][7];
		cb->board[row][7].kind = CHS_EMPTY;
	}

	*tp = *fp;
	fp->kind = CHS_EMPTY;

	ChessCastlingState *cstl = cb->side_to_move == CHS_WHITE ? &cb->white_castling : &cb->black_castling;
	if (tp->kind == CHS_PAWN) {
		if (tp->side == CHS_WHITE) {
			if (to.row == 0) tp->kind = CHS_QUEEN;
		} else if (tp->side == CHS_BLACK) {
			if (to.row == 7) tp->kind = CHS_QUEEN;
		}
	} else if (tp->kind == CHS_KING && *cstl & CHS_CSTLST_KING) {
		*cstl ^= CHS_CSTLST_KING;
	} else if (tp->kind == CHS_ROOK && from.col == 0 && *cstl & CHS_CSTLST_LEFT_ROOK) {
		*cstl ^= CHS_CSTLST_LEFT_ROOK;
	} else if (tp->kind == CHS_ROOK && from.col == 7 && *cstl & CHS_CSTLST_RIGHT_ROOK) {
		*cstl ^= CHS_CSTLST_RIGHT_ROOK;
	}

	return CHS_MRES(CHS_MOVE_OK);
}

static const int chess_piece_value[] = {
	[CHS_EMPTY]  = 0,
	[CHS_KING]   = 10000,
	[CHS_QUEEN]  = 900,
	[CHS_ROOK]   = 500,
	[CHS_BISHOP] = 300,
	[CHS_KNIGHT] = 300,
	[CHS_PAWN]   = 100,
};

static const int chess_piece_square_table[_CHS_PIECE_CNT][8][8] = {
	[CHS_KING] = {
		{-30,-40,-40,-50,-50,-40,-40,-30},
		{-30,-40,-40,-50,-50,-40,-40,-30},
		{-30,-40,-40,-50,-50,-40,-40,-30},
		{-30,-40,-40,-50,-50,-40,-40,-30},
		{-20,-30,-30,-40,-40,-30,-30,-20},
		{-10,-20,-20,-20,-20,-20,-20,-10},
		{ 20, 20,  0,  0,  0,  0, 20, 20},
		{ 20, 30, 10,  0,  0, 10, 30, 20}
	},

	[CHS_QUEEN] = {
		{-20,-10,-10, -5, -5,-10,-10,-20},
		{-10,  0,  0,  0,  0,  0,  0,-10},
		{-10,  0,  5,  5,  5,  5,  0,-10},
		{ -5,  0,  5,  5,  5,  5,  0, -5},
		{  0,  0,  5,  5,  5,  5,  0, -5},
		{-10,  5,  5,  5,  5,  5,  0,-10},
		{-10,  0,  5,  0,  0,  0,  0,-10},
		{-20,-10,-10, -5, -5,-10,-10,-20}
	},

	[CHS_ROOK] = {
		{  0,  0,  0,  0,  0,  0,  0,  0},
		{  5, 10, 10, 10, 10, 10, 10,  5},
		{ -5,  0,  0,  0,  0,  0,  0, -5},
		{ -5,  0,  0,  0,  0,  0,  0, -5},
		{ -5,  0,  0,  0,  0,  0,  0, -5},
		{ -5,  0,  0,  0,  0,  0,  0, -5},
		{ -5,  0,  0,  0,  0,  0,  0, -5},
		{  0,  0,  0,  5,  5,  0,  0,  0}
	},

	[CHS_BISHOP] = {
		{-20,-10,-10,-10,-10,-10,-10,-20},
		{-10,  0,  0,  0,  0,  0,  0,-10},
		{-10,  0,  5, 10, 10,  5,  0,-10},
		{-10,  5,  5, 10, 10,  5,  5,-10},
		{-10,  0, 10, 10, 10, 10,  0,-10},
		{-10, 10, 10, 10, 10, 10, 10,-10},
		{-10,  5,  0,  0,  0,  0,  5,-10},
		{-20,-10,-10,-10,-10,-10,-10,-20}
	},

	[CHS_KNIGHT] = {
		{-50,-40,-30,-30,-30,-30,-40,-50},
		{-40,-20,  0,  0,  0,  0,-20,-40},
		{-30,  0, 10, 15, 15, 10,  0,-30},
		{-30,  5, 15, 20, 20, 15,  5,-30},
		{-30,  0, 15, 20, 20, 15,  0,-30},
		{-30,  5, 10, 15, 15, 10,  5,-30},
		{-40,-20,  0,  5,  5,  0,-20,-40},
		{-50,-40,-30,-30,-30,-30,-40,-50}
	},

	[CHS_PAWN] = {
		{  0,  0,  0,  0,  0,  0,  0,  0},
		{ 50, 50, 50, 50, 50, 50, 50, 50},
		{ 10, 10, 20, 30, 30, 20, 10, 10},
		{  5,  5, 10, 25, 25, 10,  5,  5},
		{  0,  0,  0, 20, 20,  0,  0,  0},
		{  5, -5,-10,  0,  0,-10, -5,  5},
		{  5, 10, 10,-20,-20, 10, 10,  5},
		{  0,  0,  0,  0,  0,  0,  0,  0}
	}
};

static int chess_is_square_attacked(
	const ChessBoard *cb,
	ChessPos from,
	ChessSide by_side
) {
	// Pawn attacks
	int pawn_row = from.row + (by_side == CHS_WHITE ? 1 : -1);

	for (int dc = -1; dc <= 1; dc += 2) {
		int c = from.col + dc;

		if (pawn_row < 0 || pawn_row >= 8 ||
			c < 0 || c >= 8)
			continue;

		ChessPiece p = cb->board[pawn_row][c];

		if (p.side == by_side && p.kind == CHS_PAWN)
			return 1;
	}

	// Knight attacks
	static const int knight[8][2] = {
		{-2, -1}, {-2,  1},
		{-1, -2}, {-1,  2},
		{ 1, -2}, { 1,  2},
		{ 2, -1}, { 2,  1}
	};

	for (int i = 0; i < 8; i++) {
		int r = from.row + knight[i][0];
		int c = from.col + knight[i][1];

		if (r < 0 || r >= 8 || c < 0 || c >= 8)
			continue;

		ChessPiece p = cb->board[r][c];

		if (p.side == by_side && p.kind == CHS_KNIGHT)
			return 1;
	}

	// King attacks
	for (int dr = -1; dr <= 1; dr++) {
		for (int dc = -1; dc <= 1; dc++) {
			if (dr == 0 && dc == 0)
				continue;

			int r = from.row + dr;
			int c = from.col + dc;

			if (r < 0 || r >= 8 || c < 0 || c >= 8)
				continue;

			ChessPiece p = cb->board[r][c];

			if (p.side == by_side && p.kind == CHS_KING)
				return 1;
		}
	}

	// Rook, bishop and queen attacks
	static const int dirs[8][2] = {
		{-1,  0}, { 1,  0},
		{ 0, -1}, { 0,  1},
		{-1, -1}, {-1,  1},
		{ 1, -1}, { 1,  1}
	};

	for (int i = 0; i < 8; i++) {
		int r = from.row + dirs[i][0];
		int c = from.col + dirs[i][1];

		while (r >= 0 && r < 8 && c >= 0 && c < 8) {
			ChessPiece p = cb->board[r][c];

			if (p.kind != CHS_EMPTY) {
				if (p.side == by_side) {
					if (
						p.kind == CHS_QUEEN ||
						(i < 4 && p.kind == CHS_ROOK) ||
						(i >= 4 && p.kind == CHS_BISHOP)
					) {
						return 1;
					}
				}

				break;
			}

			r += dirs[i][0];
			c += dirs[i][1];
		}
	}

	return 0;
}

int chess_is_in_check(ChessBoard *cb) {
	ChessSide side = cb->side_to_move;

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
			ChessPiece cp = cb->board[i][j];
			ChessPos from = {i, j};

            if (cp.kind != CHS_KING || cp.side != side) {
                continue;
			}

            return chess_is_square_attacked(cb, from, !side);
        }
    }

    return 0;
}

int chess_is_checkmate(ChessBoard cb) {
    ChessSide side = cb.side_to_move;

    if (!chess_is_in_check(&cb))
        return 0;

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            ChessPiece cp = cb.board[i][j];

            if (cp.kind == CHS_EMPTY || cp.side != side)
                continue;

            ChessPos from = {i, j};
            ChessMoves moves = chess_get_moves(&cb, from);

            for (int k = 0; k < moves.count; k++) {
                ChessPos to = moves.to[k];

				int diff = (int)to.col - (int)from.col;
				if (diff < 0) diff *= -1;
                if (cp.kind == CHS_KING && from.row == to.row && diff == 2) {
                    continue;
                }

                ChessBoard next = cb;

                chess_apply_move(&next, from, to);

                if (!chess_is_in_check(&next)) {
                    return 0;
                }
            }
        }
    }

    return 1;
}

int chess_calc_material(ChessBoard *cb, ChessSide side) {
	int white = 0, black = 0;
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			ChessPiece cp = cb->board[i][j];
			if (cp.side == CHS_WHITE) {
				white += chess_piece_value[cp.kind];
				white += chess_piece_square_table[cp.kind][i][j];
				if (cp.side == side && cp.kind == CHS_KING) {
					white += chess_piece_value[cp.kind];
				}
			} else if (cp.side == CHS_BLACK) {
				black += chess_piece_value[cp.kind];
				black += chess_piece_square_table[cp.kind][7-i][j];
				if (cp.side == side && cp.kind == CHS_KING) {
					black += chess_piece_value[cp.kind];
				}
			}
		}
	}
	return (side == CHS_WHITE ? -1 : +1) * (black - white);
}

static inline int chess_calc_move_score(ChessBoard *cb, ChessPos from, ChessPos to) {
	int attacker = chess_piece_value[cb->board[from.row][from.col].kind];
	int victim = chess_piece_value[cb->board[to.row][to.col].kind];
	int to_val = chess_piece_square_table[cb->board[from.row][from.col].kind][to.row][to.col] / 5;

	if (victim == 0) return to_val;

	return 1000 + 10 * victim - attacker + to_val;
}

typedef struct {
	ChessPos from;
	ChessPos to;
	int score;
} ChessOrderedMove;

static ChessMinimaxResult chess_minimax_impl(
	ChessBoard cb,
	ChessSide side,
	int mini,
	int depth,
	int alpha,
	int beta
) {
	if (depth >= 8) {
		return (ChessMinimaxResult){
			.score = chess_calc_material(&cb, side)
		};
	}

	ChessMinimaxResult best = {
		.score = 100000 * (mini ? 1 : -1)
	};

	ChessOrderedMove moves[512];
	unsigned move_count = 0;

	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			ChessPiece cp = cb.board[i][j];
			if (cp.side != cb.side_to_move || cp.kind == CHS_EMPTY)
				continue;

			ChessPos from = {i, j};
			ChessMoves tos = chess_get_moves(&cb, from);

			for (int k = 0; k < tos.count; k++) {
				ChessPos to = tos.to[k];
				int score = chess_calc_move_score(&cb, from, to);

				moves[move_count++] = (ChessOrderedMove){
					.from = from,
					.to = to,
					.score = score,
				};
			}
		}
	}

	for (unsigned k = 0; k < move_count; k++) {
		unsigned best_idx = k;

		for (unsigned j = k + 1; j < move_count; j++) {
			if (moves[j].score > moves[best_idx].score) {
				best_idx = j;
			}
		}

		ChessOrderedMove tmp = moves[k];
		moves[k] = moves[best_idx];
		moves[best_idx] = tmp;

		ChessBoard next = cb;
		chess_apply_move(&next, moves[k].from, moves[k].to);
		next.side_to_move = !cb.side_to_move;

		ChessMinimaxResult res = chess_minimax_impl(next, side, !mini, depth + 1, alpha, beta);
		if (mini ? res.score < best.score : res.score > best.score) {
			best.score = res.score;
			best.from = moves[k].from;
			best.to = moves[k].to;
		}

		if (mini) beta = CHS_MIN(beta, best.score);
		else alpha = CHS_MAX(alpha, best.score);

		if (beta <= alpha) return best;
	}

	return best;
}

ChessMinimaxResult chess_minimax(ChessBoard cb) {
	return chess_minimax_impl(cb, cb.side_to_move, 0, 0, -100000, 100000);
}

#endif

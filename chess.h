#ifndef CHESS_H_
#define CHESS_H_

typedef struct {
	char row;
	char col;
} ChessPos;

typedef struct {
	int success;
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
	ChessPos dest[32];
	unsigned count;
} ChessMoveList;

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
ChessMoveList chess_get_moves(ChessBoard *cb, ChessPos from);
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

static inline int chess_can_move_to(ChessBoard *cb, ChessSide side, ChessPos pos) {
	if (pos.row < 0 || pos.row > 7 || pos.col < 0 || pos.col > 7) return 0;
	ChessPiece p = cb->board[pos.row][pos.col];
	return p.kind == CHS_EMPTY;
}

static inline int chess_can_eat(ChessBoard *cb, ChessSide side, ChessPos pos) {
	if (pos.row < 0 || pos.row > 7 || pos.col < 0 || pos.col > 7) return 0;
	ChessPiece p = cb->board[pos.row][pos.col];
	return p.side != side && p.kind != CHS_EMPTY;
}

static inline int chess_can_eat_or_move_to(ChessBoard *cb, ChessSide side, ChessPos pos) {
	if (pos.row < 0 || pos.row > 7 || pos.col < 0 || pos.col > 7) return 0;
	ChessPiece p = cb->board[pos.row][pos.col];
	return !(p.side == side && p.kind != CHS_EMPTY);
}


#define CHS_DIR_MOVES(i, j) {           \
	ChessPos to = {i, j};               \
	ChessPiece p = (cb)->board[i][j];   \
	if (p.kind == CHS_EMPTY) {          \
		(ml)->dest[(ml)->count++] = to; \
		continue;                       \
	}                                   \
	if (p.side != side) {               \
		(ml)->dest[(ml)->count++] = to; \
	}                                   \
	break;                              \
}

void chess_get_rook_moves(ChessMoveList *ml, ChessBoard *cb, ChessSide side, ChessPos pos) {
	for (int i = pos.row + 1; i <  8; i++) CHS_DIR_MOVES(i, pos.col);
	for (int i = pos.row - 1; i >= 0; i--) CHS_DIR_MOVES(i, pos.col);
	for (int i = pos.col + 1; i <  8; i++) CHS_DIR_MOVES(pos.row, i);
	for (int i = pos.col - 1; i >= 0; i--) CHS_DIR_MOVES(pos.row, i);
}

void chess_get_bishop_moves(ChessMoveList *ml, ChessBoard *cb, ChessSide side, ChessPos pos) {
	for (int i = pos.row + 1, j = pos.col + 1; i <  8 && j <  8; i++, j++) CHS_DIR_MOVES(i, j);
	for (int i = pos.row - 1, j = pos.col + 1; i >= 0 && j <  8; i--, j++) CHS_DIR_MOVES(i, j);
	for (int i = pos.row + 1, j = pos.col - 1; i <  8 && j >= 0; i++, j--) CHS_DIR_MOVES(i, j);
	for (int i = pos.row - 1, j = pos.col - 1; i >= 0 && j >= 0; i--, j--) CHS_DIR_MOVES(i, j);
}

ChessMoveList chess_get_moves(ChessBoard *cb, ChessPos pos) {
	ChessMoveList ml = {0};
	ChessPiece p = cb->board[pos.row][pos.col];

	if (p.side != cb->side_to_move) return ml;

	switch (p.kind) {
		case CHS_PAWN: {
			int dir = (p.side == CHS_WHITE ? -1 : +1);
			ChessPos to = {0};

			to = (ChessPos){pos.row + dir, pos.col};
			if (chess_can_move_to(cb, p.side, to)) {
				ml.dest[ml.count++] = to;
			}

			to = (ChessPos){pos.row + dir * 2, pos.col};
			int dmov = pos.row == (p.side == CHS_WHITE ? 6 : 1);
			if (chess_can_move_to(cb, p.side, to) && dmov) {
				ml.dest[ml.count++] = to;
			}

			to = (ChessPos){pos.row + dir, pos.col + 1};
			if (chess_can_eat(cb, p.side, to)) {
				ml.dest[ml.count++] = to;
			}

			to = (ChessPos){pos.row + dir, pos.col - 1};
			if (chess_can_eat(cb, p.side, to)) {
				ml.dest[ml.count++] = to;
			}
		} break;

		case CHS_KNIGHT: {
			ChessPos dirs[] = {
				{-2,  1}, {-2, -1},
				{ 2,  1}, { 2, -1},
				{ 1, -2}, { 1,  2},
				{-1, -2}, {-1,  2},
			};

			for (int i = 0; i < sizeof(dirs)/sizeof(*dirs); i++) {
				ChessPos to = {dirs[i].row + pos.row, dirs[i].col + pos.col};
				if (chess_can_eat_or_move_to(cb, p.side, to)) {
					ml.dest[ml.count++] = to;
				}
			}
		} break;

		case CHS_ROOK: {
			chess_get_rook_moves(&ml, cb, p.side, pos);
		} break;

		case CHS_BISHOP: {
			chess_get_bishop_moves(&ml, cb, p.side, pos);
		} break;

		case CHS_QUEEN: {
			chess_get_rook_moves(&ml, cb, p.side, pos);
			chess_get_bishop_moves(&ml, cb, p.side, pos);
		} break;

		case CHS_KING: {
			for (int i = -1; i <= 1; i++) {
				for (int j = -1; j <= 1; j++) {
					ChessPos to = {pos.row + i, pos.col + j};
					if (chess_can_eat_or_move_to(cb, p.side, to)) {
						ml.dest[ml.count++] = to;
					}
				}
			}

			unsigned char row = p.side == CHS_WHITE ? 7 : 0;
			ChessCastlingState cstl = p.side == CHS_WHITE ?
				cb->white_castling : cb->black_castling;

			if (cstl & CHS_CSTLST_KING && cstl & CHS_CSTLST_RIGHT_ROOK) {
				if (
					cb->board[row][6].kind == CHS_EMPTY &&
					cb->board[row][5].kind == CHS_EMPTY
				) {
					if (!chess_is_in_check(cb)) {
						ml.dest[ml.count++] = (ChessPos){row, 6};
					}
				}
			}

			if (cstl & CHS_CSTLST_KING && cstl & CHS_CSTLST_LEFT_ROOK) {
				if (
					cb->board[row][1].kind == CHS_EMPTY &&
					cb->board[row][2].kind == CHS_EMPTY &&
					cb->board[row][3].kind == CHS_EMPTY
				) {
					if (!chess_is_in_check(cb)) {
						ml.dest[ml.count++] = (ChessPos){row, 2};
					}
				}
			}
		} break;
	}

	return ml;
}

void chess_apply_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	ChessPiece moving = cb->board[from.row][from.col];

	int dc = (int)to.col - (int)from.col;

	if (moving.kind == CHS_KING &&
		from.row == to.row &&
		(dc == 2 || dc == -2)) {

		int rook_from = dc > 0 ? 7 : 0;
		int rook_to   = dc > 0 ? 5 : 3;

		cb->board[from.row][rook_to] =
			cb->board[from.row][rook_from];

		cb->board[from.row][rook_from] = (ChessPiece){0};
	}

	cb->board[to.row][to.col] = moving;
	cb->board[from.row][from.col] = (ChessPiece){0};

	ChessCastlingState *cstl =
		moving.side == CHS_WHITE ?
		&cb->white_castling : &cb->black_castling;

	if (moving.kind == CHS_KING) {
		*cstl &= ~CHS_CSTLST_KING;
	} else if (moving.kind == CHS_ROOK) {
		if (from.col == 0) {
			*cstl &= ~CHS_CSTLST_LEFT_ROOK;
		} else if (from.col == 7) {
			*cstl &= ~CHS_CSTLST_RIGHT_ROOK;
		}
	}

	if (moving.kind == CHS_PAWN) {
		if ((moving.side == CHS_WHITE && to.row == 0) ||
			(moving.side == CHS_BLACK && to.row == 7)) {
			cb->board[to.row][to.col].kind = CHS_QUEEN;
		}
	}
}

ChessMoveResult chess_move(ChessBoard *cb, ChessPos from, ChessPos to) {
	if (!chess_in_bounds(from) || !chess_in_bounds(to))
		return (ChessMoveResult){0};

	ChessMoveList ml = chess_get_moves(cb, from);

	int valid = 0;

	for (unsigned i = 0; i < ml.count; i++) {
		if (ml.dest[i].row == to.row &&
			ml.dest[i].col == to.col) {
			valid = 1;
			break;
		}
	}

	if (!valid) {
		return (ChessMoveResult){0};
	}

	chess_apply_move(cb, from, to);

	return (ChessMoveResult){1};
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

		if (pawn_row < 0 || pawn_row >= 8 || c < 0 || c >= 8) {
			continue;
		}

		ChessPiece p = cb->board[pawn_row][c];
		if (p.side == by_side && p.kind == CHS_PAWN) {
			return 1;
		}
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

		if (r < 0 || r >= 8 || c < 0 || c >= 8) {
			continue;
		}

		ChessPiece p = cb->board[r][c];
		if (p.side == by_side && p.kind == CHS_KNIGHT) {
			return 1;
		}
	}

	// King attacks
	for (int dr = -1; dr <= 1; dr++) {
		for (int dc = -1; dc <= 1; dc++) {
			if (dr == 0 && dc == 0) {
				continue;
			}

			int r = from.row + dr;
			int c = from.col + dc;

			if (r < 0 || r >= 8 || c < 0 || c >= 8) {
				continue;
			}

			ChessPiece p = cb->board[r][c];
			if (p.side == by_side && p.kind == CHS_KING) {
				return 1;
			}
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

    if (!chess_is_in_check(&cb)) {
        return 0;
	}

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            ChessPiece cp = cb.board[i][j];

            if (cp.kind == CHS_EMPTY || cp.side != side)
                continue;

            ChessPos from = {i, j};
            ChessMoveList moves = chess_get_moves(&cb, from);

            for (int k = 0; k < moves.count; k++) {
                ChessPos to = moves.dest[k];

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

#define CHS_MIN(a, b) ((a) < (b) ? (a) : (b))
#define CHS_MAX(a, b) ((a) > (b) ? (a) : (b))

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
			if (cp.side != cb.side_to_move || cp.kind == CHS_EMPTY) {
				continue;
			}

			ChessPos from = {i, j};
			ChessMoveList tos = chess_get_moves(&cb, from);

			for (int k = 0; k < tos.count; k++) {
				ChessPos to = tos.dest[k];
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

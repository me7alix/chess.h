# chess.h

**chess.h** is a header only C library that implmenents a small chess engine.

## API

The API is pretty simple and straightforward. All function names are self-explanatory:

```c
ChessBoard chess_new_board();
ChessMoveResult chess_move(ChessBoard *cb, ChessPos from, ChessPos to);
ChessMoveList chess_get_moves(ChessBoard *cb, ChessPos from);
ChessMinimaxResult chess_minimax(ChessBoard cb);
int chess_calc_material(ChessBoard *cb, ChessSide side);
int chess_is_in_check(ChessBoard *cb);
int chess_is_checkmate(ChessBoard cb);
```

## Try it!

You can test minimax-based bot using the TUI:

```bash
$ gcc -O3 -o chess main.c
$ ./chess
```

#pragma once
#include <vector>

// A single move. Rows: 0 = rank 8 (top of screen), 7 = rank 1 (bottom).
struct Move {
    int fromRow, fromCol, toRow, toCol;
    char promo = 0;               // 'q','r','b','n' when a pawn promotes, else 0
};

// Everything needed to describe a chess position.
struct Position {
    char board[8][8];             // uppercase = white, lowercase = black, '.' = empty
    bool whiteToMove = true;
    bool castle[4] = { true, true, true, true };   // white king-side, white queen-side, black king-side, black queen-side
    int epRow = -1, epCol = -1;   // square a pawn can capture en passant (or -1)
};

enum class Status { Playing, Check, Checkmate, Stalemate };

// ---- Pure chess rules (no GUI) ----
Position startPosition();
Position applyMove(const Position& pos, const Move& m);
bool inCheck(const Position& pos, bool white);
std::vector<Move> generateLegalMoves(const Position& pos);

// ---- Game: the object the GUI talks to ----
class Game {
public:
    Game();
    void reset();

    char at(int row, int col) const { return pos.board[row][col]; }
    bool whiteToMove() const { return pos.whiteToMove; }
    Status status() const { return stat; }

    void handleClick(int row, int col);          // select a piece / make a move
    bool awaitingPromotion() const { return promoPending; }
    void choosePromotion(char piece);            // 'q','r','b','n'

    bool hasSelection() const { return selRow != -1; }
    int selectedRow() const { return selRow; }
    int selectedCol() const { return selCol; }
    bool isTarget(int row, int col) const;       // legal destination of the selected piece?
    bool hasLastMove() const { return lastValid; }
    const Move& lastMove() const { return last; }

private:
    void play(const Move& m);
    void select(int row, int col);
    void clearSelection();
    void refreshStatus();

    Position pos;
    std::vector<Move> allMoves;     // all legal moves in the current position
    std::vector<Move> selMoves;     // legal moves of the selected piece
    int selRow = -1, selCol = -1;
    Status stat = Status::Playing;
    bool promoPending = false;
    Move promoMove{};
    bool lastValid = false;
    Move last{};
};

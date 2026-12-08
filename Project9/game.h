#pragma once
#include <vector>

// A single chess move
struct Move {
    int fromRow, fromCol, toRow, toCol;
    char promo = 0;
};

// Complete chess position
struct Position {
    char board[8][8];
    bool whiteToMove = true;
    bool castle[4] = { true, true, true, true };
    int epRow = -1, epCol = -1;
};

enum class Status {
    Playing,
    Check,
    Checkmate,
    Stalemate
};

// Chess rules
Position startPosition();
Position applyMove(const Position& pos, const Move& m);
bool inCheck(const Position& pos, bool white);
std::vector<Move> generateLegalMoves(const Position& pos);

// Game class
class Game {
public:
    Game();

    void reset();
    bool undo();

    char at(int row, int col) const {
        return pos.board[row][col];
    }

    bool whiteToMove() const {
        return pos.whiteToMove;
    }

    Status status() const {
        return stat;
    }

    void handleClick(int row, int col);

    bool awaitingPromotion() const {
        return promoPending;
    }

    void choosePromotion(char piece);

    bool hasSelection() const {
        return selRow != -1;
    }

    int selectedRow() const {
        return selRow;
    }

    int selectedCol() const {
        return selCol;
    }

    bool isTarget(int row, int col) const;

    bool hasLastMove() const {
        return lastValid;
    }

    const Move& lastMove() const {
        return last;
    }

    // Access complete move history
    const std::vector<Move>& moveHistory() const {
        return playedMoves;
    }

private:
    void play(const Move& m);
    void select(int row, int col);
    void clearSelection();
    void refreshStatus();

    Position pos;

    std::vector<Move> allMoves;
    std::vector<Move> selMoves;

    int selRow = -1;
    int selCol = -1;

    Status stat = Status::Playing;

    bool promoPending = false;
    Move promoMove{};

    bool lastValid = false;
    Move last{};

    // NEW: Undo and move history
    std::vector<Position> previousPositions;
    std::vector<Move> playedMoves;
};
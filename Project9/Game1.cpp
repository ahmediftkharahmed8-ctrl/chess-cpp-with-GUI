#include "Game.h"
#include <cctype>
#include <cstdlib>

// ---------- Small helpers ----------

static bool inside(int r, int c) {
    return r >= 0 && r < 8 && c >= 0 && c < 8;
}

static bool isWhitePiece(char p) {
    return p >= 'A' && p <= 'Z';
}

static bool isBlackPiece(char p) {
    return p >= 'a' && p <= 'z';
}

static bool isOwn(char p, bool white) {
    return white ? isWhitePiece(p) : isBlackPiece(p);
}

static bool isEnemy(char p, bool white) {
    return white ? isBlackPiece(p) : isWhitePiece(p);
}

static const int KNIGHT[8][2] = {
    {-2,-1}, {-2,1}, {-1,-2}, {-1,2},
    {1,-2}, {1,2}, {2,-1}, {2,1}
};

static const int KING[8][2] = {
    {-1,-1}, {-1,0}, {-1,1}, {0,-1},
    {0,1}, {1,-1}, {1,0}, {1,1}
};

static const int ROOKD[4][2] = {
    {-1,0}, {1,0}, {0,-1}, {0,1}
};

static const int BISHD[4][2] = {
    {-1,-1}, {-1,1}, {1,-1}, {1,1}
};


// ---------- Starting position ----------

Position startPosition() {
    Position p;

    const char back[] = "rnbqkbnr";

    for (int c = 0; c < 8; c++) {
        p.board[0][c] = back[c];
        p.board[1][c] = 'p';
        p.board[6][c] = 'P';
        p.board[7][c] = (char)std::toupper(back[c]);
    }

    for (int r = 2; r < 6; r++) {
        for (int c = 0; c < 8; c++) {
            p.board[r][c] = '.';
        }
    }

    return p;
}


// ---------- Attack detection ----------

static bool attacked(const Position& pos, int r, int c, bool byWhite) {

    // Pawns
    int pr = byWhite ? r + 1 : r - 1;
    char pawn = byWhite ? 'P' : 'p';

    for (int dc = -1; dc <= 1; dc += 2) {
        if (inside(pr, c + dc) &&
            pos.board[pr][c + dc] == pawn) {
            return true;
        }
    }

    // Knights
    char knight = byWhite ? 'N' : 'n';

    for (auto& d : KNIGHT) {
        if (inside(r + d[0], c + d[1]) &&
            pos.board[r + d[0]][c + d[1]] == knight) {
            return true;
        }
    }

    // Kings
    char king = byWhite ? 'K' : 'k';

    for (auto& d : KING) {
        if (inside(r + d[0], c + d[1]) &&
            pos.board[r + d[0]][c + d[1]] == king) {
            return true;
        }
    }

    char rook = byWhite ? 'R' : 'r';
    char bishop = byWhite ? 'B' : 'b';
    char queen = byWhite ? 'Q' : 'q';

    // Rooks and queens
    for (auto& d : ROOKD) {

        int rr = r + d[0];
        int cc = c + d[1];

        while (inside(rr, cc)) {

            char p = pos.board[rr][cc];

            if (p != '.') {
                if (p == rook || p == queen) {
                    return true;
                }
                break;
            }

            rr += d[0];
            cc += d[1];
        }
    }

    // Bishops and queens
    for (auto& d : BISHD) {

        int rr = r + d[0];
        int cc = c + d[1];

        while (inside(rr, cc)) {

            char p = pos.board[rr][cc];

            if (p != '.') {
                if (p == bishop || p == queen) {
                    return true;
                }
                break;
            }

            rr += d[0];
            cc += d[1];
        }
    }

    return false;
}


bool inCheck(const Position& pos, bool white) {

    char k = white ? 'K' : 'k';

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {

            if (pos.board[r][c] == k) {
                return attacked(pos, r, c, !white);
            }
        }
    }

    return false;
}


// ---------- Move generation ----------

static void addMove(
    std::vector<Move>& out,
    int fr, int fc,
    int tr, int tc
) {
    out.push_back({ fr, fc, tr, tc, 0 });
}


// Moves following piece movement rules,
// before checking whether the king is left in check.

static std::vector<Move> pseudoMoves(const Position& pos) {

    std::vector<Move> out;

    bool white = pos.whiteToMove;

    for (int r = 0; r < 8; r++) {

        for (int c = 0; c < 8; c++) {

            char p = pos.board[r][c];

            if (!isOwn(p, white)) {
                continue;
            }

            char t = (char)std::tolower(p);

            // PAWNS
            if (t == 'p') {

                int dir = white ? -1 : 1;
                int startRow = white ? 6 : 1;
                int promoRow = white ? 0 : 7;

                auto push = [&](int tr, int tc) {

                    if (tr == promoRow) {

                        for (char pc : {'q', 'r', 'b', 'n'}) {
                            out.push_back({ r, c, tr, tc, pc });
                        }
                    }
                    else {
                        addMove(out, r, c, tr, tc);
                    }
                    };

                int tr = r + dir;

                // Forward movement
                if (inside(tr, c) && pos.board[tr][c] == '.') {

                    push(tr, c);

                    // Two-square first move
                    if (r == startRow &&
                        pos.board[r + 2 * dir][c] == '.') {

                        addMove(out, r, c, r + 2 * dir, c);
                    }
                }

                // Captures
                for (int dc = -1; dc <= 1; dc += 2) {

                    int tc = c + dc;

                    if (!inside(tr, tc)) {
                        continue;
                    }

                    if (isEnemy(pos.board[tr][tc], white)) {
                        push(tr, tc);
                    }
                    else if (tr == pos.epRow && tc == pos.epCol) {
                        addMove(out, r, c, tr, tc);
                    }
                }
            }

            // KNIGHTS AND KINGS
            else if (t == 'n' || t == 'k') {

                const int (*dirs)[2] =
                    (t == 'n') ? KNIGHT : KING;

                for (int i = 0; i < 8; i++) {

                    int tr = r + dirs[i][0];
                    int tc = c + dirs[i][1];

                    if (inside(tr, tc) &&
                        !isOwn(pos.board[tr][tc], white)) {

                        addMove(out, r, c, tr, tc);
                    }
                }

                // CASTLING
                if (t == 'k') {

                    int row = white ? 7 : 0;

                    if (r == row && c == 4 &&
                        !attacked(pos, row, 4, !white)) {

                        char rook = white ? 'R' : 'r';

                        // King-side castling
                        if (pos.castle[white ? 0 : 2] &&
                            pos.board[row][7] == rook &&
                            pos.board[row][5] == '.' &&
                            pos.board[row][6] == '.' &&
                            !attacked(pos, row, 5, !white) &&
                            !attacked(pos, row, 6, !white)) {

                            addMove(out, row, 4, row, 6);
                        }

                        // Queen-side castling
                        if (pos.castle[white ? 1 : 3] &&
                            pos.board[row][0] == rook &&
                            pos.board[row][1] == '.' &&
                            pos.board[row][2] == '.' &&
                            pos.board[row][3] == '.' &&
                            !attacked(pos, row, 3, !white) &&
                            !attacked(pos, row, 2, !white)) {

                            addMove(out, row, 4, row, 2);
                        }
                    }
                }
            }

            // BISHOPS, ROOKS AND QUEENS
            else {

                bool diag = (t == 'b' || t == 'q');
                bool orth = (t == 'r' || t == 'q');

                for (int pass = 0; pass < 2; pass++) {

                    if ((pass == 0 && !orth) ||
                        (pass == 1 && !diag)) {
                        continue;
                    }

                    const int (*dirs)[2] =
                        (pass == 0) ? ROOKD : BISHD;

                    for (int i = 0; i < 4; i++) {

                        int tr = r + dirs[i][0];
                        int tc = c + dirs[i][1];

                        while (inside(tr, tc)) {

                            char q = pos.board[tr][tc];

                            if (isOwn(q, white)) {
                                break;
                            }

                            addMove(out, r, c, tr, tc);

                            if (q != '.') {
                                break;
                            }

                            tr += dirs[i][0];
                            tc += dirs[i][1];
                        }
                    }
                }
            }
        }
    }

    return out;
}


// ---------- Apply a move ----------

Position applyMove(const Position& pos, const Move& m) {

    Position n = pos;

    char p = n.board[m.fromRow][m.fromCol];

    bool white = isWhitePiece(p);
    char t = (char)std::tolower(p);

    // En passant
    if (t == 'p' &&
        m.toCol != m.fromCol &&
        n.board[m.toRow][m.toCol] == '.') {

        n.board[m.fromRow][m.toCol] = '.';
    }

    // Castling: move the rook too
    if (t == 'k' && std::abs(m.toCol - m.fromCol) == 2) {

        int row = m.fromRow;

        if (m.toCol == 6) {
            n.board[row][5] = n.board[row][7];
            n.board[row][7] = '.';
        }
        else {
            n.board[row][3] = n.board[row][0];
            n.board[row][0] = '.';
        }
    }

    n.board[m.toRow][m.toCol] = p;
    n.board[m.fromRow][m.fromCol] = '.';

    // Promotion
    if (m.promo) {
        n.board[m.toRow][m.toCol] =
            white ? (char)std::toupper(m.promo) : m.promo;
    }

    // Castling rights
    if (p == 'K') {
        n.castle[0] = n.castle[1] = false;
    }

    if (p == 'k') {
        n.castle[2] = n.castle[3] = false;
    }

    auto touch = [&](int r, int c) {

        if (r == 7 && c == 7) n.castle[0] = false;
        if (r == 7 && c == 0) n.castle[1] = false;
        if (r == 0 && c == 7) n.castle[2] = false;
        if (r == 0 && c == 0) n.castle[3] = false;
        };

    touch(m.fromRow, m.fromCol);
    touch(m.toRow, m.toCol);

    // En passant target for the next move
    n.epRow = n.epCol = -1;

    if (t == 'p' &&
        std::abs(m.toRow - m.fromRow) == 2) {

        n.epRow = (m.fromRow + m.toRow) / 2;
        n.epCol = m.fromCol;
    }

    n.whiteToMove = !pos.whiteToMove;

    return n;
}


// ---------- Legal moves ----------

std::vector<Move> generateLegalMoves(const Position& pos) {

    std::vector<Move> legal;

    for (const Move& m : pseudoMoves(pos)) {

        Position n = applyMove(pos, m);

        if (!inCheck(n, pos.whiteToMove)) {
            legal.push_back(m);
        }
    }

    return legal;
}


// ==================================================
// GAME CLASS
// ==================================================

Game::Game() {
    reset();
}


// ---------- Reset game ----------

void Game::reset() {

    pos = startPosition();

    clearSelection();

    promoPending = false;
    promoMove = Move{};

    lastValid = false;
    last = Move{};

    // Clear undo and move history
    previousPositions.clear();
    playedMoves.clear();

    refreshStatus();
}


// ---------- Undo last move ----------

bool Game::undo() {

    // Nothing to undo
    if (previousPositions.empty()) {
        return false;
    }

    // Restore the exact previous position
    pos = previousPositions.back();

    previousPositions.pop_back();

    // Remove the undone move from history
    if (!playedMoves.empty()) {
        playedMoves.pop_back();
    }

    clearSelection();

    promoPending = false;
    promoMove = Move{};

    // Restore last move highlight
    if (!playedMoves.empty()) {

        last = playedMoves.back();
        lastValid = true;
    }
    else {

        last = Move{};
        lastValid = false;
    }

    // Recalculate legal moves and game status
    refreshStatus();

    return true;
}


// ---------- Update game status ----------

void Game::refreshStatus() {

    allMoves = generateLegalMoves(pos);

    bool check = inCheck(pos, pos.whiteToMove);

    if (allMoves.empty()) {

        stat = check
            ? Status::Checkmate
            : Status::Stalemate;
    }
    else {

        stat = check
            ? Status::Check
            : Status::Playing;
    }
}


// ---------- Selection ----------

void Game::clearSelection() {

    selRow = selCol = -1;
    selMoves.clear();
}


void Game::select(int row, int col) {

    clearSelection();

    if (!isOwn(pos.board[row][col], pos.whiteToMove)) {
        return;
    }

    for (const Move& m : allMoves) {

        if (m.fromRow == row && m.fromCol == col) {
            selMoves.push_back(m);
        }
    }

    if (!selMoves.empty()) {
        selRow = row;
        selCol = col;
    }
}


bool Game::isTarget(int row, int col) const {

    for (const Move& m : selMoves) {

        if (m.toRow == row && m.toCol == col) {
            return true;
        }
    }

    return false;
}


// ---------- Play a move ----------

void Game::play(const Move& m) {

    // Save the complete position BEFORE making the move
    previousPositions.push_back(pos);

    // Record the move
    playedMoves.push_back(m);

    // Apply the move
    pos = applyMove(pos, m);

    last = m;
    lastValid = true;

    clearSelection();

    refreshStatus();
}


// ---------- Handle board clicks ----------

void Game::handleClick(int row, int col) {

    if (promoPending) {
        return;
    }

    if (stat == Status::Checkmate ||
        stat == Status::Stalemate) {
        return;
    }

    if (hasSelection()) {

        for (const Move& m : selMoves) {

            if (m.toRow == row && m.toCol == col) {

                // Pawn promotion
                if (m.promo) {

                    promoMove = m;
                    promoPending = true;

                    return;
                }

                play(m);

                return;
            }
        }
    }

    // Select another piece or deselect
    select(row, col);
}


// ---------- Choose promotion piece ----------

void Game::choosePromotion(char piece) {

    if (!promoPending) {
        return;
    }

    Move m = promoMove;

    m.promo = (char)std::tolower(piece);

    promoPending = false;

    play(m);
}
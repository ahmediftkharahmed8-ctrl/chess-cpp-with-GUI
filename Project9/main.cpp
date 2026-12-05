#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include "Game.h"

const int SQ = 100;            // square size in pixels
const int BOARD = 8 * SQ;      // 800
const int BAR = 60;            // status bar height

// Draw one piece centered at (cx, cy) using a Unicode chess glyph.
static void drawPiece(sf::RenderWindow& window, const sf::Font& font, char piece, float cx, float cy) {
    bool white = (piece >= 'A' && piece <= 'Z');
    char32_t glyph = U'\u265F';
    switch (piece | 0x20) {                     // lowercase
    case 'k': glyph = U'\u265A'; break;
    case 'q': glyph = U'\u265B'; break;
    case 'r': glyph = U'\u265C'; break;
    case 'b': glyph = U'\u265D'; break;
    case 'n': glyph = U'\u265E'; break;
    case 'p': glyph = U'\u265F'; break;
    }
    sf::Text text(font, sf::String(std::u32string(1, glyph)), 72);
    text.setFillColor(white ? sf::Color(255, 255, 255) : sf::Color(30, 30, 30));
    text.setOutlineColor(white ? sf::Color(30, 30, 30) : sf::Color(230, 230, 230));
    text.setOutlineThickness(2.f);
    sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({ b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f });
    text.setPosition({ cx, cy });
    window.draw(text);
}

int main() {
    sf::RenderWindow window(sf::VideoMode({ (unsigned)BOARD, (unsigned)(BOARD + BAR) }), "Chess");
    window.setFramerateLimit(60);

    // seguisym.ttf has the chess symbols; arial.ttf is for normal text (both ship with Windows)
    sf::Font symbolFont, textFont;
    if (!symbolFont.openFromFile("C:/Windows/Fonts/seguisym.ttf")) return 1;
    if (!textFont.openFromFile("C:/Windows/Fonts/arial.ttf")) return 1;

    Game game;

    while (window.isOpen()) {
        // ---------- 1. INPUT ----------
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::R) game.reset();
                if (key->code == sf::Keyboard::Key::Escape) window.close();
            }

            if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (click->button != sf::Mouse::Button::Left) continue;
                int x = click->position.x, y = click->position.y;

                if (game.awaitingPromotion()) {
                    // four choices drawn at row 3.5, columns 2..5
                    if (y >= 350 && y < 450 && x >= 200 && x < 600) {
                        const char choices[4] = { 'q', 'r', 'b', 'n' };
                        game.choosePromotion(choices[(x - 200) / SQ]);
                    }
                }
                else if (x >= 0 && x < BOARD && y >= 0 && y < BOARD) {
                    game.handleClick(y / SQ, x / SQ);          // GUI -> logic
                }
            }
        }

        // ---------- 2. DRAW ----------
        window.clear(sf::Color(40, 40, 40));

        // find the king of the side to move (to highlight it when in check)
        int kingRow = -1, kingCol = -1;
        if (game.status() == Status::Check || game.status() == Status::Checkmate) {
            char k = game.whiteToMove() ? 'K' : 'k';
            for (int r = 0; r < 8; r++)
                for (int c = 0; c < 8; c++)
                    if (game.at(r, c) == k) { kingRow = r; kingCol = c; }
        }

        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                sf::RectangleShape square({ (float)SQ, (float)SQ });
                square.setPosition({ (float)(c * SQ), (float)(r * SQ) });
                bool light = (r + c) % 2 == 0;
                sf::Color color = light ? sf::Color(240, 217, 181) : sf::Color(181, 136, 99);

                if (game.hasLastMove()) {
                    const Move& m = game.lastMove();
                    if ((r == m.fromRow && c == m.fromCol) || (r == m.toRow && c == m.toCol))
                        color = light ? sf::Color(205, 210, 106) : sf::Color(170, 162, 58);
                }
                if (r == kingRow && c == kingCol) color = sf::Color(220, 80, 80);
                if (game.hasSelection() && r == game.selectedRow() && c == game.selectedCol())
                    color = sf::Color(246, 246, 105);

                square.setFillColor(color);
                window.draw(square);

                char p = game.at(r, c);                        // logic -> GUI
                if (p != '.') drawPiece(window, symbolFont, p, c * SQ + SQ / 2.f, r * SQ + SQ / 2.f);

                if (game.isTarget(r, c)) {                     // legal-move hints
                    if (p == '.') {
                        sf::CircleShape dot(16.f);
                        dot.setOrigin({ 16.f, 16.f });
                        dot.setPosition({ c * SQ + SQ / 2.f, r * SQ + SQ / 2.f });
                        dot.setFillColor(sf::Color(0, 0, 0, 70));
                        window.draw(dot);
                    }
                    else {
                        sf::CircleShape ring(44.f);
                        ring.setOrigin({ 44.f, 44.f });
                        ring.setPosition({ c * SQ + SQ / 2.f, r * SQ + SQ / 2.f });
                        ring.setFillColor(sf::Color::Transparent);
                        ring.setOutlineColor(sf::Color(0, 0, 0, 90));
                        ring.setOutlineThickness(6.f);
                        window.draw(ring);
                    }
                }
            }
        }

        // promotion chooser
        if (game.awaitingPromotion()) {
            sf::RectangleShape overlay({ (float)BOARD, (float)BOARD });
            overlay.setFillColor(sf::Color(0, 0, 0, 140));
            window.draw(overlay);

            const char choices[4] = { 'q', 'r', 'b', 'n' };
            for (int i = 0; i < 4; i++) {
                sf::RectangleShape box({ (float)SQ - 6.f, (float)SQ - 6.f });
                box.setPosition({ 200.f + i * SQ + 3.f, 353.f });
                box.setFillColor(sf::Color(240, 217, 181));
                window.draw(box);
                char piece = game.whiteToMove() ? (char)(choices[i] - 32) : choices[i];
                drawPiece(window, symbolFont, piece, 200.f + i * SQ + SQ / 2.f, 400.f);
            }
        }

        // status bar
        std::string msg;
        switch (game.status()) {
        case Status::Playing:   msg = game.whiteToMove() ? "White to move" : "Black to move"; break;
        case Status::Check:     msg = std::string(game.whiteToMove() ? "White" : "Black") + " is in check!"; break;
        case Status::Checkmate: msg = std::string("Checkmate! ") + (game.whiteToMove() ? "Black" : "White") + " wins.  Press R to restart"; break;
        case Status::Stalemate: msg = "Stalemate - draw.  Press R to restart"; break;
        }
        if (game.awaitingPromotion()) msg = "Choose a piece to promote to";
        sf::Text status(textFont, msg, 26);
        status.setFillColor(sf::Color::White);
        status.setPosition({ 16.f, (float)BOARD + 14.f });
        window.draw(status);

        window.display();
    }
}
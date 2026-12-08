#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <algorithm>
#include "Game.h"

const int SQ = 100;
const int BOARD = 800;
const int BAR = 60;

const int PANEL = 320;
const int WIDTH = BOARD + PANEL;
const int HEIGHT = 860;

const int HISTORY_VISIBLE_ROWS = 19;

// ---------------- THEME ----------------

const sf::Color NAVY(19, 25, 35);
const sf::Color DARK_PANEL(29, 37, 49);
const sf::Color GOLD(205, 166, 95);
const sf::Color GOLD_LIGHT(235, 205, 145);
const sf::Color IVORY(239, 230, 211);
const sf::Color TEXT_GREY(165, 171, 180);
const sf::Color BOARD_LIGHT(225, 215, 193);
const sf::Color BOARD_DARK(83, 105, 91);

// ---------------- SCREENS ----------------

enum class Screen {
    MainMenu,
    Playing,
    Checkmate,
    Draw
};

// ---------------- HELPERS ----------------

bool insideButton(int mx, int my, int x, int y, int w, int h) {
    return mx >= x && mx <= x + w &&
        my >= y && my <= y + h;
}

void drawCenteredText(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& message,
    unsigned int size,
    float x,
    float y,
    sf::Color color
) {
    sf::Text text(font, message, size);

    text.setFillColor(color);

    sf::FloatRect bounds = text.getLocalBounds();

    text.setOrigin({
        bounds.position.x + bounds.size.x / 2.f,
        bounds.position.y + bounds.size.y / 2.f
        });

    text.setPosition({ x, y });

    window.draw(text);
}

void drawButton(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& label,
    int x,
    int y,
    int w,
    int h,
    int mouseX,
    int mouseY,
    unsigned int fontSize = 24
) {
    bool hovered = insideButton(mouseX, mouseY, x, y, w, h);

    sf::RectangleShape button({
        static_cast<float>(w),
        static_cast<float>(h)
        });

    button.setPosition({
        static_cast<float>(x),
        static_cast<float>(y)
        });

    button.setFillColor(
        hovered ? sf::Color(75, 66, 49) : DARK_PANEL
    );

    button.setOutlineColor(
        hovered ? GOLD_LIGHT : GOLD
    );

    button.setOutlineThickness(hovered ? 3.f : 1.5f);

    window.draw(button);

    drawCenteredText(
        window,
        font,
        label,
        fontSize,
        x + w / 2.f,
        y + h / 2.f,
        hovered ? GOLD_LIGHT : IVORY
    );
}

// ---------------- MOVE NOTATION ----------------

// Convert internal board coordinates into chess coordinates.
// Example: row 6, column 4 becomes e2.

std::string squareName(int row, int col) {

    std::string square;

    square += static_cast<char>('a' + col);
    square += static_cast<char>('8' - row);

    return square;
}

// Coordinate notation: e2-e4, g1-f3, etc.

std::string moveNotation(const Move& move) {

    std::string result;

    result += squareName(move.fromRow, move.fromCol);
    result += "-";
    result += squareName(move.toRow, move.toCol);

    if (move.promo) {

        result += "=";
        result += static_cast<char>(std::toupper(move.promo));
    }

    return result;
}

// ---------------- CHESS PIECES ----------------

void drawPiece(
    sf::RenderWindow& window,
    const sf::Font& font,
    char piece,
    float cx,
    float cy
) {
    bool white = (piece >= 'A' && piece <= 'Z');

    char32_t glyph = U'\u265F';

    switch (piece | 0x20) {
    case 'k': glyph = U'\u265A'; break;
    case 'q': glyph = U'\u265B'; break;
    case 'r': glyph = U'\u265C'; break;
    case 'b': glyph = U'\u265D'; break;
    case 'n': glyph = U'\u265E'; break;
    case 'p': glyph = U'\u265F'; break;
    }

    sf::Text text(
        font,
        sf::String(std::u32string(1, glyph)),
        72
    );

    text.setFillColor(
        white ? sf::Color(250, 247, 237) : sf::Color(30, 35, 38)
    );

    text.setOutlineColor(
        white ? sf::Color(55, 58, 52) : sf::Color(220, 215, 195)
    );

    text.setOutlineThickness(2.f);

    sf::FloatRect bounds = text.getLocalBounds();

    text.setOrigin({
        bounds.position.x + bounds.size.x / 2.f,
        bounds.position.y + bounds.size.y / 2.f
        });

    text.setPosition({ cx, cy });

    window.draw(text);
}

// ---------------- MAIN MENU ----------------

void drawMainMenu(
    sf::RenderWindow& window,
    const sf::Font& font,
    int mouseX,
    int mouseY
) {
    window.clear(NAVY);

    sf::RectangleShape panel({ 540.f, 570.f });

    panel.setPosition({ 290.f, 135.f });
    panel.setFillColor(DARK_PANEL);
    panel.setOutlineColor(sf::Color(83, 76, 62));
    panel.setOutlineThickness(1.f);

    window.draw(panel);

    sf::RectangleShape line({ 100.f, 3.f });

    line.setPosition({ 510.f, 260.f });
    line.setFillColor(GOLD);

    window.draw(line);

    drawCenteredText(
        window, font, "KNIGHTFALL",
        58, 560, 335, GOLD_LIGHT
    );

    drawCenteredText(
        window, font, "THE ART OF CHESS",
        17, 560, 390, TEXT_GREY
    );

    drawButton(
        window, font, "PLAY",
        435, 475, 250, 65,
        mouseX, mouseY
    );

    drawButton(
        window, font, "EXIT",
        435, 565, 250, 65,
        mouseX, mouseY
    );

    drawCenteredText(
        window, font, "DEVELOPED BY IFTIKHAR AHMED",
        13, 560, 755, TEXT_GREY
    );
}

// ---------------- RESULT SCREEN ----------------

void drawResultScreen(
    sf::RenderWindow& window,
    const sf::Font& font,
    bool checkmate,
    bool whiteWon,
    int mouseX,
    int mouseY
) {
    window.clear(NAVY);

    sf::RectangleShape panel({ 540.f, 570.f });

    panel.setPosition({ 290.f, 135.f });
    panel.setFillColor(DARK_PANEL);
    panel.setOutlineColor(sf::Color(83, 76, 62));
    panel.setOutlineThickness(1.f);

    window.draw(panel);

    sf::RectangleShape line({ 100.f, 3.f });

    line.setPosition({ 510.f, 260.f });
    line.setFillColor(GOLD);

    window.draw(line);

    if (checkmate) {

        drawCenteredText(
            window, font, "CHECKMATE",
            48, 560, 340, GOLD_LIGHT
        );

        std::string winner = whiteWon
            ? "WHITE WINS"
            : "BLACK WINS";

        drawCenteredText(
            window, font, winner,
            30, 560, 405, IVORY
        );
    }
    else {

        drawCenteredText(
            window, font, "STALEMATE",
            48, 560, 340, GOLD_LIGHT
        );

        drawCenteredText(
            window, font, "THE GAME IS A DRAW",
            23, 560, 405, IVORY
        );
    }

    drawButton(
        window, font, "PLAY AGAIN",
        435, 475, 250, 65,
        mouseX, mouseY
    );

    drawButton(
        window, font, "MAIN MENU",
        435, 565, 250, 65,
        mouseX, mouseY
    );

    drawCenteredText(
        window, font, "KNIGHTFALL",
        15, 560, 755, TEXT_GREY
    );
}

// ---------------- MOVE HISTORY PANEL ----------------

void drawMoveHistory(
    sf::RenderWindow& window,
    const sf::Font& font,
    Game& game,
    int mouseX,
    int mouseY,
    int historyScroll
) {

    // Background
    sf::RectangleShape panel({
        static_cast<float>(PANEL),
        static_cast<float>(HEIGHT)
        });

    panel.setPosition({ 800.f, 0.f });
    panel.setFillColor(DARK_PANEL);

    window.draw(panel);

    // Left border
    sf::RectangleShape border({ 2.f, 860.f });

    border.setPosition({ 800.f, 0.f });
    border.setFillColor(GOLD);

    window.draw(border);

    // Heading
    drawCenteredText(
        window,
        font,
        "MOVE HISTORY",
        25,
        960,
        48,
        GOLD_LIGHT
    );

    sf::RectangleShape line({ 250.f, 2.f });

    line.setPosition({ 835.f, 85.f });
    line.setFillColor(GOLD);

    window.draw(line);

    // Column headings
    sf::Text numberHeading(font, "NO.", 14);
    numberHeading.setFillColor(TEXT_GREY);
    numberHeading.setPosition({ 830.f, 110.f });

    window.draw(numberHeading);

    sf::Text whiteHeading(font, "WHITE", 14);
    whiteHeading.setFillColor(IVORY);
    whiteHeading.setPosition({ 875.f, 110.f });

    window.draw(whiteHeading);

    sf::Text blackHeading(font, "BLACK", 14);
    blackHeading.setFillColor(IVORY);
    blackHeading.setPosition({ 990.f, 110.f });

    window.draw(blackHeading);

    // Retrieve complete move history
    const std::vector<Move>& moves = game.moveHistory();

    int totalRows = static_cast<int>((moves.size() + 1) / 2);

    int maxScroll = std::max(
        0,
        totalRows - HISTORY_VISIBLE_ROWS
    );

    int scroll = std::clamp(historyScroll, 0, maxScroll);

    int startRow = std::max(
        0,
        totalRows - HISTORY_VISIBLE_ROWS - scroll
    );

    int endRow = std::min(
        totalRows,
        startRow + HISTORY_VISIBLE_ROWS
    );

    // Display moves
    for (int row = startRow; row < endRow; row++) {

        int y = 145 + (row - startRow) * 27;

        // Row background
        sf::RectangleShape rowBackground({
            280.f,
            25.f
            });

        rowBackground.setPosition({ 820.f, static_cast<float>(y) });

        rowBackground.setFillColor(
            row % 2 == 0
            ? sf::Color(39, 48, 59)
            : sf::Color(32, 41, 52)
        );

        window.draw(rowBackground);

        // Move number
        sf::Text number(
            font,
            std::to_string(row + 1) + ".",
            15
        );

        number.setFillColor(TEXT_GREY);
        number.setPosition({ 830.f, static_cast<float>(y + 3) });

        window.draw(number);

        // White move
        int whiteIndex = row * 2;

        sf::Text whiteMove(
            font,
            moveNotation(moves[whiteIndex]),
            15
        );

        whiteMove.setFillColor(IVORY);
        whiteMove.setPosition({ 875.f, static_cast<float>(y + 3) });

        window.draw(whiteMove);

        // Black move, if available
        int blackIndex = whiteIndex + 1;

        if (blackIndex < static_cast<int>(moves.size())) {

            sf::Text blackMove(
                font,
                moveNotation(moves[blackIndex]),
                15
            );

            blackMove.setFillColor(IVORY);
            blackMove.setPosition({ 990.f, static_cast<float>(y + 3) });

            window.draw(blackMove);
        }
    }

    // Empty history message
    if (moves.empty()) {

        drawCenteredText(
            window,
            font,
            "NO MOVES YET",
            17,
            960,
            210,
            TEXT_GREY
        );

        drawCenteredText(
            window,
            font,
            "Make your first move.",
            14,
            960,
            245,
            TEXT_GREY
        );
    }

    // Scroll instructions
    drawCenteredText(
        window,
        font,
        "SCROLL TO VIEW OLDER MOVES",
        11,
        960,
        685,
        TEXT_GREY
    );

    // Undo button
    drawButton(
        window,
        font,
        "UNDO",
        825, 730, 130, 55,
        mouseX, mouseY,
        18
    );

    // Main menu button
    drawButton(
        window,
        font,
        "MENU",
        965, 730, 130, 55,
        mouseX, mouseY,
        18
    );

    // Move count
    drawCenteredText(
        window,
        font,
        "TOTAL MOVES: " + std::to_string(moves.size()),
        13,
        960,
        820,
        TEXT_GREY
    );
}

// ---------------- CHESSBOARD ----------------

void drawChessboard(
    sf::RenderWindow& window,
    Game& game,
    const sf::Font& symbolFont,
    const sf::Font& textFont,
    int mouseX,
    int mouseY,
    int historyScroll
) {
    window.clear(NAVY);

    // Find king if in check
    int kingRow = -1;
    int kingCol = -1;

    if (game.status() == Status::Check ||
        game.status() == Status::Checkmate) {

        char king = game.whiteToMove() ? 'K' : 'k';

        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {

                if (game.at(r, c) == king) {
                    kingRow = r;
                    kingCol = c;
                }
            }
        }
    }

    // Board border
    sf::RectangleShape frame({
        static_cast<float>(BOARD),
        static_cast<float>(BOARD)
        });

    frame.setFillColor(sf::Color::Transparent);
    frame.setOutlineColor(GOLD);
    frame.setOutlineThickness(2.f);

    window.draw(frame);

    // Draw board
    for (int r = 0; r < 8; r++) {

        for (int c = 0; c < 8; c++) {

            sf::RectangleShape square({
                static_cast<float>(SQ),
                static_cast<float>(SQ)
                });

            square.setPosition({
                static_cast<float>(c * SQ),
                static_cast<float>(r * SQ)
                });

            bool light = (r + c) % 2 == 0;

            sf::Color color = light
                ? BOARD_LIGHT
                : BOARD_DARK;

            // Last move highlight
            if (game.hasLastMove()) {

                const Move& m = game.lastMove();

                if ((r == m.fromRow && c == m.fromCol) ||
                    (r == m.toRow && c == m.toCol)) {

                    color = light
                        ? sf::Color(220, 190, 115)
                        : sf::Color(133, 128, 72);
                }
            }

            // King in check
            if (r == kingRow && c == kingCol) {
                color = sf::Color(180, 75, 70);
            }

            // Selected square
            if (game.hasSelection() &&
                r == game.selectedRow() &&
                c == game.selectedCol()) {

                color = sf::Color(232, 195, 105);
            }

            square.setFillColor(color);

            window.draw(square);

            // Draw piece
            char piece = game.at(r, c);

            if (piece != '.') {

                drawPiece(
                    window,
                    symbolFont,
                    piece,
                    c * SQ + SQ / 2.f,
                    r * SQ + SQ / 2.f
                );
            }

            // Legal move indicators
            if (game.isTarget(r, c)) {

                if (piece == '.') {

                    sf::CircleShape dot(13.f);

                    dot.setOrigin({ 13.f, 13.f });

                    dot.setPosition({
                        c * SQ + SQ / 2.f,
                        r * SQ + SQ / 2.f
                        });

                    dot.setFillColor(sf::Color(25, 35, 30, 110));

                    window.draw(dot);
                }
                else {

                    sf::CircleShape ring(43.f);

                    ring.setOrigin({ 43.f, 43.f });

                    ring.setPosition({
                        c * SQ + SQ / 2.f,
                        r * SQ + SQ / 2.f
                        });

                    ring.setFillColor(sf::Color::Transparent);
                    ring.setOutlineColor(sf::Color(35, 35, 30, 130));
                    ring.setOutlineThickness(5.f);

                    window.draw(ring);
                }
            }
        }
    }

    // Promotion chooser
    if (game.awaitingPromotion()) {

        sf::RectangleShape overlay({
            static_cast<float>(BOARD),
            static_cast<float>(BOARD)
            });

        overlay.setFillColor(sf::Color(0, 0, 0, 175));

        window.draw(overlay);

        const char choices[4] = { 'q', 'r', 'b', 'n' };

        for (int i = 0; i < 4; i++) {

            sf::RectangleShape box({
                static_cast<float>(SQ) - 6.f,
                static_cast<float>(SQ) - 6.f
                });

            box.setPosition({
                200.f + i * SQ + 3.f,
                353.f
                });

            box.setFillColor(BOARD_LIGHT);
            box.setOutlineColor(GOLD);
            box.setOutlineThickness(2.f);

            window.draw(box);

            char piece = game.whiteToMove()
                ? static_cast<char>(choices[i] - 32)
                : choices[i];

            drawPiece(
                window,
                symbolFont,
                piece,
                200.f + i * SQ + SQ / 2.f,
                400.f
            );
        }
    }

    // Status bar
    sf::RectangleShape statusBar({
        static_cast<float>(BOARD),
        static_cast<float>(BAR)
        });

    statusBar.setPosition({ 0.f, static_cast<float>(BOARD) });
    statusBar.setFillColor(DARK_PANEL);

    window.draw(statusBar);

    std::string message;

    switch (game.status()) {

    case Status::Playing:
        message = game.whiteToMove()
            ? "WHITE TO MOVE"
            : "BLACK TO MOVE";
        break;

    case Status::Check:
        message = game.whiteToMove()
            ? "WHITE IS IN CHECK"
            : "BLACK IS IN CHECK";
        break;

    case Status::Checkmate:
        message = "CHECKMATE";
        break;

    case Status::Stalemate:
        message = "STALEMATE - DRAW";
        break;
    }

    if (game.awaitingPromotion()) {
        message = "CHOOSE YOUR PROMOTION";
    }

    sf::Text status(textFont, message, 21);

    status.setFillColor(GOLD_LIGHT);
    status.setPosition({ 20.f, 817.f });

    window.draw(status);

    sf::Text title(textFont, "KNIGHTFALL", 16);

    title.setFillColor(TEXT_GREY);
    title.setPosition({ 650.f, 819.f });

    window.draw(title);

    // Draw move-history panel
    drawMoveHistory(
        window,
        textFont,
        game,
        mouseX,
        mouseY,
        historyScroll
    );
}

// ---------------- MAIN ----------------

int main() {

    sf::RenderWindow window(
        sf::VideoMode({
            static_cast<unsigned>(WIDTH),
            static_cast<unsigned>(HEIGHT)
            }),
        "Knightfall"
    );

    window.setFramerateLimit(60);

    // Fonts
    sf::Font symbolFont;
    sf::Font textFont;

    if (!symbolFont.openFromFile("C:/Windows/Fonts/seguisym.ttf"))
        return 1;

    if (!textFont.openFromFile("C:/Windows/Fonts/arial.ttf"))
        return 1;

    Game game;

    Screen currentScreen = Screen::MainMenu;

    // Number of history rows scrolled back from the bottom
    int historyScroll = 0;

    while (window.isOpen()) {

        sf::Vector2i mouse = sf::Mouse::getPosition(window);

        // ---------------- INPUT ----------------

        while (const std::optional event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            // Keyboard
            if (const auto* key =
                event->getIf<sf::Event::KeyPressed>()) {

                if (key->code == sf::Keyboard::Key::Escape) {

                    if (currentScreen == Screen::MainMenu) {
                        window.close();
                    }
                    else {
                        currentScreen = Screen::MainMenu;
                    }
                }

                // Restart game
                if (key->code == sf::Keyboard::Key::R &&
                    currentScreen != Screen::MainMenu) {

                    game.reset();
                    historyScroll = 0;
                    currentScreen = Screen::Playing;
                }

                // Undo last move
                if (key->code == sf::Keyboard::Key::Backspace &&
                    currentScreen == Screen::Playing) {

                    if (game.undo()) {
                        historyScroll = 0;
                    }
                }
            }

            // Mouse wheel: scroll move history
            if (const auto* wheel =
                event->getIf<sf::Event::MouseWheelScrolled>()) {

                if (currentScreen == Screen::Playing &&
                    wheel->position.x >= BOARD) {

                    int totalRows = static_cast<int>(
                        (game.moveHistory().size() + 1) / 2
                        );

                    int maxScroll = std::max(
                        0,
                        totalRows - HISTORY_VISIBLE_ROWS
                    );

                    if (wheel->delta > 0) {
                        historyScroll++;
                    }
                    else if (wheel->delta < 0) {
                        historyScroll--;
                    }

                    historyScroll = std::clamp(
                        historyScroll,
                        0,
                        maxScroll
                    );
                }
            }

            // Mouse clicks
            if (const auto* click =
                event->getIf<sf::Event::MouseButtonPressed>()) {

                if (click->button != sf::Mouse::Button::Left)
                    continue;

                int x = click->position.x;
                int y = click->position.y;

                // Main menu
                if (currentScreen == Screen::MainMenu) {

                    if (insideButton(x, y, 435, 475, 250, 65)) {

                        game.reset();
                        historyScroll = 0;
                        currentScreen = Screen::Playing;
                    }

                    else if (insideButton(x, y, 435, 565, 250, 65)) {
                        window.close();
                    }
                }

                // Gameplay
                else if (currentScreen == Screen::Playing) {

                    // Undo button
                    if (insideButton(x, y, 825, 730, 130, 55)) {

                        if (game.undo()) {
                            historyScroll = 0;
                        }
                    }

                    // Menu button
                    else if (insideButton(x, y, 965, 730, 130, 55)) {

                        currentScreen = Screen::MainMenu;
                    }

                    // Promotion selection
                    else if (game.awaitingPromotion()) {

                        if (y >= 350 && y < 450 &&
                            x >= 200 && x < 600) {

                            const char choices[4] = {
                                'q', 'r', 'b', 'n'
                            };

                            game.choosePromotion(
                                choices[(x - 200) / SQ]
                            );
                        }
                    }

                    // Chessboard clicks
                    else if (x >= 0 && x < BOARD &&
                        y >= 0 && y < BOARD) {

                        game.handleClick(y / SQ, x / SQ);

                        // Return history view to latest moves
                        historyScroll = 0;
                    }
                }

                // Result screens
                else if (currentScreen == Screen::Checkmate ||
                    currentScreen == Screen::Draw) {

                    if (insideButton(x, y, 435, 475, 250, 65)) {

                        game.reset();
                        historyScroll = 0;
                        currentScreen = Screen::Playing;
                    }

                    else if (insideButton(x, y, 435, 565, 250, 65)) {

                        currentScreen = Screen::MainMenu;
                    }
                }
            }
        }

        // ---------------- GAME STATUS ----------------

        if (currentScreen == Screen::Playing) {

            if (game.status() == Status::Checkmate) {
                currentScreen = Screen::Checkmate;
            }

            else if (game.status() == Status::Stalemate) {
                currentScreen = Screen::Draw;
            }
        }

        // ---------------- DRAW ----------------

        mouse = sf::Mouse::getPosition(window);

        switch (currentScreen) {

        case Screen::MainMenu:

            drawMainMenu(
                window,
                textFont,
                mouse.x,
                mouse.y
            );

            break;

        case Screen::Playing:

            drawChessboard(
                window,
                game,
                symbolFont,
                textFont,
                mouse.x,
                mouse.y,
                historyScroll
            );

            break;

        case Screen::Checkmate:

            drawResultScreen(
                window,
                textFont,
                true,
                !game.whiteToMove(),
                mouse.x,
                mouse.y
            );

            break;

        case Screen::Draw:

            drawResultScreen(
                window,
                textFont,
                false,
                false,
                mouse.x,
                mouse.y
            );

            break;
        }

        window.display();
    }

    return 0;
}
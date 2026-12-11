#include "Game3_5x5.h"
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5, 5, BLANK) {}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 24) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int FiveByFiveBoard::count_sequences(char symbol) const {
    int count = 0;
    const int dx[] = {0, 1, 1, 1};
    const int dy[] = {1, 0, 1, -1};

    for (int x = 0; x < 5; ++x) {
        for (int y = 0; y < 5; ++y) {
            for (int d = 0; d < 4; ++d) {
                int end_x = x + 2 * dx[d];
                int end_y = y + 2 * dy[d];
                if (end_x < 0 || end_x >= 5 || end_y < 0 || end_y >= 5) continue;

                if (board[x][y] == symbol &&
                    board[x + dx[d]][y + dy[d]] == symbol &&
                    board[end_x][end_y] == symbol) {
                    ++count;
                }
            }
        }
    }
    return count;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 24) return false;
    char symbol = player.get_symbol();
    char opponent = (symbol == 'X') ? 'O' : 'X';
    return count_sequences(symbol) > count_sequences(opponent);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 24) return false;
    char symbol = player.get_symbol();
    char opponent = (symbol == 'X') ? 'O' : 'X';
    return count_sequences(symbol) < count_sequences(opponent);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 24 && count_sequences('X') == count_sequences('O');
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;

    for (int x = 0; x < 5; ++x) {
        for (int y = 0; y < 5; ++y) {
            if (board[x][y] == BLANK) moves.emplace_back(x, y, symbol);
        }
    }
    return moves;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        if (type == bgf::PlayerType::AI)
            return std::make_shared<FiveByFiveSmartAI>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {create_player("Player X", 'X'), create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 4: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
FiveByFiveSmartAI::FiveByFiveSmartAI(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> FiveByFiveSmartAI::choose_move() {
    const bgf::Board<char>* currentBoard = get_board_ptr();

    if (!currentBoard) return std::nullopt;

    auto moves = currentBoard->get_valid_moves(symbol);

    if (moves.empty()) return std::nullopt;

    int bestScore = -1000000;
    std::optional<bgf::Move<char>> bestMove;

    char opponent = (symbol == 'X') ? 'O' : 'X';

    const int dx[] = {0, 1, 1, 1};
    const int dy[] = {1, 0, 1, -1};

    for (const auto& move : moves) {
        auto testBoard = currentBoard->clone();

        if (!testBoard->update_board(move)) continue;

        const auto& cells = testBoard->get_board_matrix();

        int score = 0;

        for (int x = 0; x < 5; x++) {
            for (int y = 0; y < 5; y++) {
                for (int d = 0; d < 4; d++) {
                    int endX = x + 2 * dx[d];
                    int endY = y + 2 * dy[d];

                    if (endX < 0 || endX >= 5 ||
                        endY < 0 || endY >= 5)
                        continue;

                    int myCount = 0;
                    int opponentCount = 0;

                    for (int i = 0; i < 3; i++) {
                        char cell = cells[x + i * dx[d]][y + i * dy[d]];

                        if (cell == symbol)
                            myCount++;
                        else if (cell == opponent)
                            opponentCount++;
                    }

                    if (opponentCount == 0) {
                        if (myCount == 2) score += 10;
                        else if (myCount == 1) score += 2;
                    }

                    if (myCount == 0) {
                        if (opponentCount == 2) score -= 12;
                        else if (opponentCount == 1) score -= 2;
                    }
                }
            }
        }

        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
        }
    }

    return bestMove;
}

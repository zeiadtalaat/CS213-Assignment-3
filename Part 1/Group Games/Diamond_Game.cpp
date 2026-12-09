#include "Diamond_Game.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(5, 5, BLOCKED) {
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (is_diamond_cell(i, j)) {
                board[i][j] = BLANK;
            }
        }
    }
}

bool DiamondBoard::is_diamond_cell(int x, int y) const {
    return in_bounds(x, y) && (std::abs(x - 2) + std::abs(y - 2) <= 2);
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_diamond_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_diamond_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::has_line_in_direction(char s, int required_len, int dx, int dy) const {
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (!is_diamond_cell(i, j) || board[i][j] != s) continue;

            int count = 0;
            int r = i, c = j;
            while (is_diamond_cell(r, c) && board[r][c] == s) {
                ++count;
                if (count >= required_len) return true;
                r += dx;
                c += dy;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    const std::array<std::pair<int, int>, 4> dirs = {{
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    }};

    std::array<bool, 4> has3{};
    std::array<bool, 4> has4{};

    for (int d = 0; d < 4; ++d) {
        has3[d] = has_line_in_direction(s, 3, dirs[d].first, dirs[d].second);
        has4[d] = has_line_in_direction(s, 4, dirs[d].first, dirs[d].second);
    }

    for (int d1 = 0; d1 < 4; ++d1) {
        if (!has3[d1]) continue;
        for (int d2 = 0; d2 < 4; ++d2) {
            if (d1 != d2 && has4[d2]) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == TOTAL_VALID_CELLS && !is_win(player);
}

int DiamondBoard::evaluate_symbol(char s) const {
    const std::array<std::pair<int, int>, 4> dirs = {{
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    }};

    int score = 0;
    for (int d = 0; d < 4; ++d) {
        if (has_line_in_direction(s, 4, dirs[d].first, dirs[d].second)) score += 40;
        else if (has_line_in_direction(s, 3, dirs[d].first, dirs[d].second)) score += 15;
        else if (has_line_in_direction(s, 2, dirs[d].first, dirs[d].second)) score += 3;
    }
    if (board[2][2] == s) score += 5;
    return score;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(TOTAL_VALID_CELLS - n_moves);

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (is_diamond_cell(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondAIPlayer ====================

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondAIPlayer::evaluate(const DiamondBoard& sim_board) const {
    return sim_board.evaluate_symbol(this->symbol) - sim_board.evaluate_symbol(opponent_symbol());
}

int DiamondAIPlayer::minimax(DiamondBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 1000;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= MAX_DEPTH) return evaluate(sim_board);

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    const bgf::Board<char>* base_board = this->get_board_ptr();
    if (!base_board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = base_board->clone();
    auto* sim_board = dynamic_cast<DiamondBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() < 5 || matrix[0].size() < 5) return;

    std::cout << "\n     0   1   2   3   4\n";
    for (int i = 0; i < 5; ++i) {
        std::cout << " " << i << " ";
        for (int j = 0; j < 5; ++j) {
            if (matrix[i][j] == '#') {
                std::cout << "    ";
            }
            else {
                std::cout << "[" << matrix[i][j] << "] ";
            }
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondAIPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter diamond coordinates x and y (0 to 4, |x-2|+|y-2| <= 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4 || (std::abs(x - 2) + std::abs(y - 2) > 2)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid diamond cell. Enter valid x and y: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

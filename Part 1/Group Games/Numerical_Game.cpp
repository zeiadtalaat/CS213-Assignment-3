#include "Numerical_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>



NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::is_valid_number_for_turn(int num) const {
    if (num < 1 || num > 9) return false;
    if (used_numbers.count(num)) return false;

    // Even number of moves played so far => Player 1's turn (must play ODD)
    // Odd number of moves played so far  => Player 2's turn (must play EVEN)
    bool expects_odd = (n_moves % 2 == 0);
    return expects_odd ? (num % 2 == 1) : (num % 2 == 0);
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || !is_valid_number_for_turn(num)) {
        return false;
    }

    board[x][y] = num;
    used_numbers.insert(num);
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    int num = board[x][y];
    used_numbers.erase(num);
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    // Player 1 (symbol 1) wins only if the winning move was just played by Player 1 (odd n_moves)
    // Player 2 (symbol 2) wins only if the winning move was just played by Player 2 (even n_moves > 0)
    int p_sym = player.get_symbol();
    if (n_moves == 0) return false;
    if (p_sym == 1 && (n_moves % 2 == 0)) return false;
    if (p_sym == 2 && (n_moves % 2 == 1)) return false;

    auto line_sums_to_15 = [this](int r1, int c1, int r2, int c2, int r3, int c3) {
        int a = board[r1][c1], b = board[r2][c2], c = board[r3][c3];
        return (a != BLANK && b != BLANK && c != BLANK) && (a + b + c == 15);
    };

    for (int i = 0; i < 3; ++i) {
        if (line_sums_to_15(i, 0, i, 1, i, 2) || line_sums_to_15(0, i, 1, i, 2, i)) {
            return true;
        }
    }

    return line_sums_to_15(0, 0, 1, 1, 2, 2) || line_sums_to_15(0, 2, 1, 1, 2, 0);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    // Determine available numbers based on symbol parity (1 = odd, 2 = even)
    std::vector<int> available_nums;
    for (int num = 1; num <= 9; ++num) {
        if (!used_numbers.count(num)) {
            if ((symbol % 2 == 1 && num % 2 == 1) || (symbol % 2 == 0 && num % 2 == 0)) {
                available_nums.push_back(num);
            }
        }
    }

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (int num : available_nums) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }
    return moves;
}



NumericalMinimaxPlayer::NumericalMinimaxPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int NumericalMinimaxPlayer::opponent_parity() const {
    return (this->symbol % 2 == 1) ? 2 : 1;
}

int NumericalMinimaxPlayer::minimax(bgf::Board<int>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<int> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<int> opp_probe("Opponent", opponent_parity(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;
    if (sim_board.is_draw(self_probe)) return 0;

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
        for (const auto& move : sim_board.get_valid_moves(opponent_parity())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<int>> NumericalMinimaxPlayer::choose_move() {
    const bgf::Board<int>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<int>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<int>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<int>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}



NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<NumericalMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (Odd: 1,3,5,7,9)", 1),
        create_player("Player 2 (Even: 2,4,6,8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;
    bool is_odd_player = (player.get_symbol() % 2 == 1);

    std::cout << "\n" << player.get_name()
              << (is_odd_player ? " [Odd: 1,3,5,7,9]" : " [Even: 2,4,6,8]")
              << ", enter x (0-2), y (0-2), and your number: ";

    while (!(std::cin >> x >> y >> num) ||
           x < 0 || x > 2 || y < 0 || y > 2 ||
           num < 1 || num > 9 ||
           (is_odd_player ? (num % 2 == 0) : (num % 2 == 1))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x (0-2), y (0-2), and an unused "
                  << (is_odd_player ? "ODD" : "EVEN") << " number (1-9): ";
    }

    return bgf::Move<int>(x, y, num);
}

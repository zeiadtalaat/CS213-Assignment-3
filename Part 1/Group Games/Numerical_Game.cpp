#include "Numerical_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::is_valid_number_for_symbol(int num, int player_id) const {
    if (num < 1 || num > 9) return false;
    if (used_numbers.count(num) > 0) return false;

    // Player 1 (symbol = 1) uses odd numbers; Player 2 (symbol = 2) uses even numbers
    if (player_id == 1) return (num % 2 == 1);
    if (player_id == 2) return (num % 2 == 0);
    return false;
}

bool NumericalBoard::has_sum_15() const {
    auto line_is_15 = [](int a, int b, int c) {
        return a != BLANK && b != BLANK && c != BLANK && (a + b + c == 15);
    };

    for (int i = 0; i < 3; ++i) {
        if (line_is_15(board[i][0], board[i][1], board[i][2]) ||
            line_is_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    return line_is_15(board[0][0], board[1][1], board[2][2]) ||
           line_is_15(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int player_id = move.get_symbol();

    // Expect origin to carry the chosen number (from_x), or fallback if symbol itself is 1..9
    int chosen_num = move.has_origin() ? move.get_from_x().value() : player_id;

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (!is_valid_number_for_symbol(chosen_num, player_id)) {
        return false;
    }

    board[x][y] = chosen_num;
    used_numbers.insert(chosen_num);
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    int val = board[x][y];
    used_numbers.erase(val);
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& /*player*/) const {
    return has_sum_15();
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<int> NumericalBoard::get_available_numbers(int player_id) const {
    std::vector<int> nums;
    int start = (player_id == 1) ? 1 : 2;
    for (int n = start; n <= 9; n += 2) {
        if (used_numbers.count(n) == 0) {
            nums.push_back(n);
        }
    }
    return nums;
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    std::vector<int> avail_nums = get_available_numbers(symbol);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (int num : avail_nums) {
                    // Store chosen number inside origin.first so both RandomPlayer and AI work seamlessly
                    moves.emplace_back(i, j, symbol, num, 0);
                }
            }
        }
    }
    return moves;
}

// ==================== NumericalMinimaxPlayer ====================

NumericalMinimaxPlayer::NumericalMinimaxPlayer(std::string name, int player_id)
    : bgf::Player<int>(std::move(name), player_id, bgf::PlayerType::AI) {
}

int NumericalMinimaxPlayer::opponent_id() const {
    return (this->symbol == 1) ? 2 : 1;
}

int NumericalMinimaxPlayer::minimax(bgf::Board<int>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<int> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<int> opp_probe("Opponent", opponent_id(), bgf::PlayerType::HUMAN);

    // If current state is a win, the player who just moved won
    if (sim_board.is_win(self_probe)) {
        return is_maximizing ? (depth - 100) : (100 - depth);
    }
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= 5) return 0;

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
        for (const auto& move : sim_board.get_valid_moves(opponent_id())) {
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
    std::optional<bgf::Move<int>> best_move = std::nullopt;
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

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int player_id) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, player_id);
        case bgf::PlayerType::AI:
            return std::make_shared<NumericalMinimaxPlayer>(name, player_id);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, player_id, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (Odd: 1,3,5,7,9)", 1),
        create_player("Player 2 (Even: 2,4,6,8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    const auto* num_board = dynamic_cast<const NumericalBoard*>(player.get_board_ptr());
    if (num_board) {
        auto avail = num_board->get_available_numbers(player.get_symbol());
        std::cout << "
Available numbers for " << player.get_name() << ": ";
        for (int n : avail) std::cout << n << " ";
        std::cout << "
";
    }

    int x, y, num;
    std::cout << player.get_name() << ", enter row (0-2), col (0-2), and your number: ";

    while (!(std::cin >> x >> y >> num)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '
');
        std::cout << "Invalid input. Enter row (0-2), col (0-2), and number: ";
    }

    return bgf::Move<int>(x, y, player.get_symbol(), num, 0);
}

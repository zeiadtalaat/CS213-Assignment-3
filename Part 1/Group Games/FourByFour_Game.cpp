#include "FourByFour_Game.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    board[0][0] = 'O';
    board[0][1] = 'X';
    board[0][2] = 'O';
    board[0][3] = 'X';

    board[3][0] = 'X';
    board[3][1] = 'O';
    board[3][2] = 'X';
    board[3][3] = 'O';
}

bool FourByFourBoard::is_valid_move_geometry(int from_x, int from_y, int to_x, int to_y, char sym) const {
    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }
    if (board[from_x][from_y] != sym || board[to_x][to_y] != BLANK) {
        return false;
    }

    int dx = std::abs(to_x - from_x);
    int dy = std::abs(to_y - from_y);
    return (dx + dy == 1);
}

bool FourByFourBoard::has_three_in_a_row(char sym) const {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym) {
                return true;
            }
        }
    }
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym) {
                return true;
            }
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym) {
                return true;
            }
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c < 4; ++c) {
            if (board[r][c] == sym && board[r + 1][c - 1] == sym && board[r + 2][c - 2] == sym) {
                return true;
            }
        }
    }

    return false;
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    auto origin = move.get_origin();
    int from_x = origin->first;
    int from_y = origin->second;
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!is_valid_move_geometry(from_x, from_y, to_x, to_y, sym)) {
        return false;
    }

    board[to_x][to_y] = sym;
    board[from_x][from_y] = BLANK;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    auto origin = move.get_origin();
    int from_x = origin->first;
    int from_y = origin->second;
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }
    if (board[to_x][to_y] != sym || board[from_x][from_y] != BLANK) {
        return false;
    }

    board[from_x][from_y] = sym;
    board[to_x][to_y] = BLANK;
    --n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }
    return get_valid_moves('X').empty() && get_valid_moves('O').empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    static constexpr int dr[4] = { -1, 1, 0, 0 };
    static constexpr int dc[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == symbol) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d];
                    int nc = c + dc[d];
                    if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                        moves.emplace_back(nr, nc, symbol, r, c);
                    }
                }
            }
        }
    }

    return moves;
}

FourByFourAIPlayer::FourByFourAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourByFourAIPlayer::evaluate_board(const bgf::Board<char>& sim_board) const {
    const auto& grid = sim_board.get_board_matrix();
    char me = this->symbol;
    char opp = opponent_symbol();
    int score = 0;

    auto score_window = [&](char a, char b, char c) {
        int my_cnt = (a == me) + (b == me) + (c == me);
        int opp_cnt = (a == opp) + (b == opp) + (c == opp);
        if (my_cnt > 0 && opp_cnt > 0) return;
        if (my_cnt == 2) score += 10;
        else if (my_cnt == 1) score += 2;
        if (opp_cnt == 2) score -= 12;
        else if (opp_cnt == 1) score -= 2;
    };

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            score_window(grid[r][c], grid[r][c + 1], grid[r][c + 2]);
        }
    }
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            score_window(grid[r][c], grid[r + 1][c], grid[r + 2][c]);
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            score_window(grid[r][c], grid[r + 1][c + 1], grid[r + 2][c + 2]);
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c < 4; ++c) {
            score_window(grid[r][c], grid[r + 1][c - 1], grid[r + 2][c - 2]);
        }
    }

    return score;
}

int FourByFourAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 1000;
    if (sim_board.is_draw(self_probe) || depth >= MAX_DEPTH) {
        return evaluate_board(sim_board);
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best = std::max(best, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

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

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourAIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter move as (from_x from_y to_x to_y) in range 0..3: ";

    while (!(std::cin >> from_x >> from_y >> to_x >> to_y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter four integers (from_x from_y to_x to_y): ";
    }

    return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
}

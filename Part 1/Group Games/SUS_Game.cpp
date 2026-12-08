#include "SUS_Game.h"
#include <algorithm>

// ==================== SUSBoard ====================

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, ' ') {}

int SUSBoard::count_sus() const {
    int count = 0;

    for (int i = 0; i < 3; i++) {
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') count++;
        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S') count++;
    }

    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') count++;
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') count++;

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    int before = count_sus();
    board[x][y] = sym;
    int after = count_sus();

    int earned = after - before;
    if (sym == 'S') scoreS += earned;
    else scoreU += earned;

    pointsHistory.push_back(earned);
    n_moves++;
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != sym || pointsHistory.empty()) {
        return false;
    }

    int earned = pointsHistory.back();
    pointsHistory.pop_back();

    if (sym == 'S') scoreS -= earned;
    else scoreU -= earned;

    board[x][y] = ' ';
    n_moves--;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    if (player.get_symbol() == 'S') return scoreS > scoreU;
    return scoreU > scoreS;
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    if (player.get_symbol() == 'S') return scoreS < scoreU;
    return scoreU < scoreS;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && scoreS == scoreU;
}

unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return make_unique<SUSBoard>(*this);
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

int SUSBoard::get_score(char symbol) const {
    return (symbol == 'S') ? scoreS : scoreU;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(SUSBoard& sim_board, int alpha, int beta, bool is_max) const {
    if (sim_board.get_n_moves() == 9) {
        return sim_board.get_score(symbol) - sim_board.get_score(opponent_symbol());
    }

    if (is_max) {
        int best = -1000;
        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(move);
            best = max(best, minimax(sim_board, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = 1000;
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = min(best, minimax(sim_board, alpha, beta, true));
            sim_board.undo_move(move);

            beta = min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    auto* board = dynamic_cast<const SUSBoard*>(get_board_ptr());
    if (!board) return nullopt;

    SUSBoard sim_board = *board;
    auto moves = sim_board.get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    int best_score = -1000;
    bgf::Move<char> best_move = moves[0];

    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, -1000, 1000, false);
        sim_board.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto make_player = [this](string label, char sym) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) return make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (type == bgf::PlayerType::AI) return make_shared<SUSMinimaxPlayer>(name, sym);
        return make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        };

    return { make_player("Player 1 (S)", 'S'), make_player("Player 2 (U)", 'U') };
}

optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    auto* sus_board = dynamic_cast<const SUSBoard*>(player.get_board_ptr());
    if (sus_board) {
        cout << "Score -> S: " << sus_board->get_score('S')
            << " | U: " << sus_board->get_score('U') << "\n";
    }

    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid input. Enter two numbers (0 to 2): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
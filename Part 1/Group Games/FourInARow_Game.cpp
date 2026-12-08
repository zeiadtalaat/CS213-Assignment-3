#include "FourInARow_Game.h"
#include <algorithm>

// ==================== FourInARowBoard ====================

FourInARowBoard::FourInARowBoard() : bgf::Board<char>(6, 7, ' ') {}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();

    if (col < 0 || col >= columns) {
        return false;
    }

    for (int r = rows - 1; r >= 0; r--) {
        if (board[r][col] == ' ') {
            board[r][col] = sym;
            n_moves++;
            return true;
        }
    }

    return false; // العمود مليان
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= columns) {
        return false;
    }

    for (int r = 0; r < rows; r++) {
        if (board[r][col] != ' ') {
            board[r][col] = ' ';
            n_moves--;
            return true;
        }
    }

    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // أفقي
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            if (board[r][c] == s && board[r][c + 1] == s &&
                board[r][c + 2] == s && board[r][c + 3] == s) {
                return true;
            }
        }
    }

    // رأسي
    for (int r = 0; r <= rows - 4; r++) {
        for (int c = 0; c < columns; c++) {
            if (board[r][c] == s && board[r + 1][c] == s &&
                board[r + 2][c] == s && board[r + 3][c] == s) {
                return true;
            }
        }
    }

    // قطر رئيسي (\)
    for (int r = 0; r <= rows - 4; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            if (board[r][c] == s && board[r + 1][c + 1] == s &&
                board[r + 2][c + 2] == s && board[r + 3][c + 3] == s) {
                return true;
            }
        }
    }

    // قطر فرعي (/)
    for (int r = 3; r < rows; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            if (board[r][c] == s && board[r - 1][c + 1] == s &&
                board[r - 2][c + 2] == s && board[r - 3][c + 3] == s) {
                return true;
            }
        }
    }

    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return make_unique<FourInARowBoard>(*this);
}

vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    int order[7] = { 3, 2, 4, 1, 5, 0, 6 }; // نبدأ بالأعمدة الوسطى لأداء أفضل

    for (int c : order) {
        if (board[0][c] == ' ') {
            moves.push_back(bgf::Move<char>(0, c, symbol));
        }
    }
    return moves;
}

// ==================== FourInARowMinimaxPlayer ====================

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

char FourInARowMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int FourInARowMinimaxPlayer::score_window(char c1, char c2, char c3, char c4) const {
    char opp = opponent_symbol();
    int ai_cnt = (c1 == symbol) + (c2 == symbol) + (c3 == symbol) + (c4 == symbol);
    int opp_cnt = (c1 == opp) + (c2 == opp) + (c3 == opp) + (c4 == opp);
    int empty_cnt = (c1 == ' ') + (c2 == ' ') + (c3 == ' ') + (c4 == ' ');

    if (ai_cnt == 3 && empty_cnt == 1) return 5;
    if (ai_cnt == 2 && empty_cnt == 2) return 2;
    if (opp_cnt == 3 && empty_cnt == 1) return -6;
    return 0;
}

int FourInARowMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    int score = 0;

    // تفضيل العمود الأوسط
    for (int r = 0; r < 6; r++) {
        if (b.get_cell(r, 3) == symbol) score += 3;
    }

    // تقييم أفقي
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c <= 3; c++) {
            score += score_window(b.get_cell(r, c), b.get_cell(r, c + 1),
                b.get_cell(r, c + 2), b.get_cell(r, c + 3));
        }
    }

    // تقييم رأسي
    for (int r = 0; r <= 2; r++) {
        for (int c = 0; c < 7; c++) {
            score += score_window(b.get_cell(r, c), b.get_cell(r + 1, c),
                b.get_cell(r + 2, c), b.get_cell(r + 3, c));
        }
    }

    // تقييم الأقطار
    for (int r = 0; r <= 2; r++) {
        for (int c = 0; c <= 3; c++) {
            score += score_window(b.get_cell(r, c), b.get_cell(r + 1, c + 1),
                b.get_cell(r + 2, c + 2), b.get_cell(r + 3, c + 3));
        }
    }
    for (int r = 3; r < 6; r++) {
        for (int c = 0; c <= 3; c++) {
            score += score_window(b.get_cell(r, c), b.get_cell(r - 1, c + 1),
                b.get_cell(r - 2, c + 2), b.get_cell(r - 3, c + 3));
        }
    }

    return score;
}

int FourInARowMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_max) const {
    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("Opp", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(me)) return 1000 - depth;
    if (sim_board.is_win(opp)) return depth - 1000;
    if (sim_board.get_n_moves() == 42 || depth == 5) return evaluate(sim_board);

    if (is_max) {
        int best = -100000;
        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(move);
            best = max(best, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = 100000;
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = min(best, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return nullopt;

    auto sim_board = board->clone();
    auto moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    int best_score = -100000;
    bgf::Move<char> best_move = moves[0];

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, -100000, 100000, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== FourInARowConsoleUI ====================

FourInARowConsoleUI::FourInARowConsoleUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto make_player = [this](string label, char sym) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) return make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (type == bgf::PlayerType::AI) return make_shared<FourInARowMinimaxPlayer>(name, sym);
        return make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        };

    return { make_player("Player X", 'X'), make_player("Player O", 'O') };
}

optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter column (0 to 6): ";

    while (!(cin >> col) || col < 0 || col > 6) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid input. Enter a column number (0 to 6): ";
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}
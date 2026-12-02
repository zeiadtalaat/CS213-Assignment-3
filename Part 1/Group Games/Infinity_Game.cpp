#include "Infinity_Game.h"
#include <algorithm>

InfinityBoard::InfinityBoard() : Board<char>(3, 3, ' ') {}

bool InfinityBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    auto& q = (sym == 'X') ? movesX : movesO;

    if (q.size() == 3) {
        pair<int, int> oldest = q.front();
        q.pop_front();
        board[oldest.first][oldest.second] = ' ';
        removedMoves.push_back(oldest);
    }
    else {
        removedMoves.push_back({ -1, -1 });
    }

    board[x][y] = sym;
    q.push_back({ x, y });
    n_moves++;
    return true;
}

bool InfinityBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != sym || removedMoves.empty()) {
        return false;
    }

    auto& q = (sym == 'X') ? movesX : movesO;
    q.pop_back();
    board[x][y] = ' ';

    pair<int, int> old = removedMoves.back();
    removedMoves.pop_back();

    if (old.first != -1) {
        q.push_front(old);
        board[old.first][old.second] = sym;
    }

    n_moves--;
    return true;
}

bool InfinityBoard::is_win(const Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; i++) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityBoard::is_draw(const Player<char>& player) const {
    return n_moves >= 100 && !is_win(player);
}

unique_ptr<Board<char>> InfinityBoard::clone() const {
    return make_unique<InfinityBoard>(*this);
}

vector<Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

pair<int, int> InfinityBoard::get_oldest_move(char symbol) const {
    const auto& q = (symbol == 'X') ? movesX : movesO;
    if (q.size() == 3) {
        return q.front();
    }
    return { -1, -1 };
}

InfinityMinimaxPlayer::InfinityMinimaxPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {}

char InfinityMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int InfinityMinimaxPlayer::evaluate(const Board<char>& b) const {
    int score = 0;
    char opp = opponent_symbol();

    if (b.get_cell(1, 1) == symbol) score += 5;
    else if (b.get_cell(1, 1) == opp) score -= 5;

    return score;
}

int InfinityMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_max) const {
    Player<char> me(name, symbol, PlayerType::AI);
    Player<char> opp("Opp", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(me)) return 100 - depth;
    if (sim_board.is_win(opp)) return depth - 100;
    if (depth == 5) return evaluate(sim_board);

    if (is_max) {
        int best = -10000;
        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(move);
            best = max(best, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best;
    }
    else {
        int best = 10000;
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = min(best, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best;
    }
}

optional<Move<char>> InfinityMinimaxPlayer::choose_move() {
    const Board<char>* board = get_board_ptr();
    if (!board) return nullopt;

    auto sim_board = board->clone();
    auto moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    int best_score = -10000;
    Move<char> best_move = moves[0];

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

InfinityConsoleUI::InfinityConsoleUI() : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto make_player = [this](string label, char sym) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        if (type == PlayerType::RANDOM) return make_shared<RandomPlayer<char>>(name, sym);
        if (type == PlayerType::AI) return make_shared<InfinityMinimaxPlayer>(name, sym);
        return make_shared<Player<char>>(name, sym, PlayerType::HUMAN);
        };

    return { make_player("Player X", 'X'), make_player("Player O", 'O') };
}

optional<Move<char>> InfinityConsoleUI::get_human_move(const Player<char>& player) {
    auto* inf_board = dynamic_cast<const InfinityBoard*>(player.get_board_ptr());
    if (inf_board) {
        pair<int, int> oldest = inf_board->get_oldest_move(player.get_symbol());
        if (oldest.first != -1) {
            cout << "Note: oldest mark at (" << oldest.first << ", " << oldest.second << ") will disappear.\n";
        }
    }

    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid input. Enter two numbers (0 to 2): ";
    }

    return Move<char>(x, y, player.get_symbol());
}
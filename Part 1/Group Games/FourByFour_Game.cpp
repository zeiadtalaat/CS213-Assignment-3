
#include "FourByFour_Game.h"
#include <algorithm>
#include <limits>

using namespace std;

FourByFourBoard::FourByFourBoard() : Board(4, 4, '.') {
    board[0] = {'O', 'X', 'O', 'X'};
    board[3] = {'X', 'O', 'X', 'O'};
}

bool FourByFourBoard::update_board(const bgf::Move<char>& m) {
    if (!m.has_origin()) return false;

    int x = m.get_x(), y = m.get_y();
    int fx = *m.get_from_x(), fy = *m.get_from_y();
    char s = m.get_symbol();

    if (!in_bounds(x,y) || !in_bounds(fx,fy)) return false;
    if (board[fx][fy] != s || board[x][y] != '.') return false;
    if (abs(x-fx) + abs(y-fy) != 1) return false;

    board[fx][fy] = '.';
    board[x][y] = s;
    n_moves++;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& m) {
    if (!m.has_origin()) return false;

    int x = m.get_x(), y = m.get_y();
    int fx = *m.get_from_x(), fy = *m.get_from_y();

    if (!in_bounds(x,y) || !in_bounds(fx,fy)) return false;
    if (board[x][y] != m.get_symbol() || board[fx][fy] != '.') return false;

    board[fx][fy] = m.get_symbol();
    board[x][y] = '.';
    n_moves--;
    return true;
}

bool FourByFourBoard::has_win(char s) const {
    const int d[4][2] = {{0,1},{1,0},{1,1},{1,-1}};

    for (int i=0; i<4; i++)
        for (int j=0; j<4; j++)
            for (auto& dir : d) {
                int x=i+2*dir[0], y=j+2*dir[1];
                if (in_bounds(x,y) &&
              board[i][j]==s &&
           board[i+dir[0]][j+dir[1]]==s &&
            board[x][y]==s)
            return true;
            }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& p) const {
    return has_win(p.get_symbol());
}

vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char s) const {
    vector<bgf::Move<char>> moves;
    const int d[4][2] = {{0,1},{0,-1},{1,0},{-1,0}};

    for (int i=0; i<4; i++)
        for (int j=0; j<4; j++)
        if (board[i][j] == s)
           for (auto& dir : d) {
              int x=i+dir[0], y=j+dir[1];
             if (in_bounds(x,y) && board[x][y]=='.')
               moves.emplace_back(x,y,s,i,j);
                }
    return moves;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& p) const {
    char opponent = p.get_symbol() == 'X' ? 'O' : 'X';
    return !has_win('X') && !has_win('O') &&
           get_valid_moves(opponent).empty();
}

unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return make_unique<FourByFourBoard>(*this);
}

int FourByFourBoard::evaluate(char s) const {
    char opponent = s == 'X' ? 'O' : 'X';
    int score = 0;
    const int d[4][2] = {{0,1},{1,0},{1,1},{1,-1}};

    for (int i=0; i<4; i++)
        for (int j=0; j<4; j++)
            for (auto& dir : d) {
                int x=i+2*dir[0], y=j+2*dir[1];
        if (!in_bounds(x,y)) continue;

              int mine=0, theirs=0;
           for (int k=0; k<3; k++) {
                char c=board[i+k*dir[0]][j+k*dir[1]];
             if (c==s) mine++;
             if (c==opponent) theirs++;
                }
                if (!theirs) score += mine*mine;
                if (!mine) score -= theirs*theirs;
            }
    return score;
}

static int minimax(FourByFourBoard& b, char ai, char turn, int depth) {
    char opponent = ai=='X' ? 'O' : 'X';

    if (b.has_win(ai)) return 100 + depth;
    if (b.has_win(opponent)) return -100 - depth;
    if (depth == 0) return b.evaluate(ai);

    auto moves = b.get_valid_moves(turn);
    if (moves.empty()) return 0;

    int best = (turn==ai) ? numeric_limits<int>::min()
                          : numeric_limits<int>::max();

    for (const auto& m : moves) {
        b.update_board(m);
        int value = minimax(b, ai, turn==ai ? opponent : ai, depth-1);
        b.undo_move(m);

        if (turn==ai) best=max(best,value);
        else best=min(best,value);
    }
    return best;
}

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(
    string name, char symbol)
    : Player(name, symbol, bgf::PlayerType::AI) {}

optional<bgf::Move<char>>
FourByFourMinimaxPlayer::choose_move() {
    auto original = dynamic_cast<const FourByFourBoard*>(this->get_board_ptr());
    if (!original) return nullopt;

    auto moves = original->get_valid_moves(this->symbol);
    if (moves.empty()) return nullopt;

    int best = numeric_limits<int>::min();
    optional<bgf::Move<char>> choice;

    for (const auto& m : moves) {
        FourByFourBoard copy = *original;
        copy.update_board(m);

        char opponent = this->symbol=='X' ? 'O' : 'X';
        int value = minimax(copy, this->symbol, opponent, 3);

        if (value > best) {
            best = value;
            choice = m;
        }
    }
    return choice;
}


FourByFourConsoleUI::FourByFourConsoleUI() : ConsoleUI(3) {}

array<shared_ptr<bgf::Player<char>>, 2>
FourByFourConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i=0; i<2; i++) {
        char symbol = i==0 ? 'X' : 'O';
        string name = prompt_player_name(i==0 ? "Player X" : "Player O");
        auto type = prompt_player_type(name);

        if (type == bgf::PlayerType::AI)
            players[i] = make_shared<FourByFourMinimaxPlayer>(name,symbol);
        else if (type == bgf::PlayerType::RANDOM)
            players[i] = make_shared<bgf::RandomPlayer<char>>(name,symbol);
        else
            players[i] = make_shared<bgf::Player<char>>(
                name,symbol,bgf::PlayerType::HUMAN);
    }
    return players;
}

optional<bgf::Move<char>>
FourByFourConsoleUI::get_human_move(const bgf::Player<char>& p) {
    int fx,fy,x,y;
    cout << p.get_name() << " (" << p.get_symbol()
         << "), enter FROM row column: ";
    cin >> fx >> fy;

    cout << "Enter TO row column: ";
    cin >> x >> y;

    return bgf::Move<char>(x,y,p.get_symbol(),fx,fy);
}

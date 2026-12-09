#include "Game4_Word.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

WordBoard::WordBoard(const std::string& file_name)
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary(file_name);
}

bool WordBoard::load_dictionary(const std::string& file_name) {
    std::ifstream file(file_name);
    if (!file.is_open()) return false;

    std::string word;
    while (file >> word) {
        if (word.size() != 3) continue;
        for (char& ch : word) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        dictionary.insert(word);
    }
    return !dictionary.empty();
}

bool WordBoard::dictionary_loaded() const {
    return !dictionary.empty();
}
bool WordBoard::is_winning_move(const bgf::Move<char>& move) const {
    WordBoard testBoard = *this;

    if (!testBoard.update_board(move))
        return false;

    return testBoard.last_move_won;
}
 int WordBoard::evaluate_move(const bgf::Move<char>& move) const {
    WordBoard testBoard = *this;

    if (!testBoard.update_board(move))
        return -1000000;

    if (testBoard.last_move_won)
        return 1000000;

    int opponentThreats = 0;

    for (int x = 0; x < 3; x++) {
        for (int y = 0; y < 3; y++) {
            if (testBoard.board[x][y] != BLANK)
                continue;

            bool canWin = false;

            for (char letter = 'A'; letter <= 'Z'; letter++) {
                bgf::Move<char> opponentMove(x, y, letter);

                if (testBoard.is_winning_move(opponentMove)) {
                    canWin = true;
                    break;
                }
            }

            if (canWin)
                opponentThreats++;
        }
    }

    if (opponentThreats > 0)
        return -100000 * opponentThreats;

    int score = 0;

    const int lines[8][3][2] = {
        {{0,0},{0,1},{0,2}},
        {{1,0},{1,1},{1,2}},
        {{2,0},{2,1},{2,2}},
        {{0,0},{1,0},{2,0}},
        {{0,1},{1,1},{2,1}},
        {{0,2},{1,2},{2,2}},
        {{0,0},{1,1},{2,2}},
        {{0,2},{1,1},{2,0}}
    };

    for (const auto& line : lines) {
        int filled = 0;

        for (int i = 0; i < 3; i++) {
            if (testBoard.board[line[i][0]][line[i][1]] != BLANK)
                filled++;
        }

        for (const auto& word : dictionary) {
            bool matches = true;

            for (int i = 0; i < 3; i++) {
                char letter = testBoard.board[line[i][0]][line[i][1]];

                if (letter != BLANK && letter != word[i]) {
                    matches = false;
                    break;
                }
            }

            if (matches) {
                if (filled == 2)
                    score += 10;
                else
                    score += 2;
            }
        }
    }

    return score;
}
bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 9 ||
        !std::isalpha(static_cast<unsigned char>(letter))) {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    last_move_won = has_valid_word(letter);
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    last_move_won = false;
    return true;
}

bool WordBoard::has_valid_word(char) const {
    const int lines[8][3][2] = {
        {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
        {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
        {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
    };

    for (const auto& line : lines) {
        std::string word;

        for (int i = 0; i < 3; ++i) {
            char letter = board[line[i][0]][line[i][1]];

            if (letter == BLANK)
                break;

            word += letter;
        }

        if (word.size() == 3 && dictionary.count(word)) {
            return true;
        }
    }

    return false;
}

bool WordBoard::is_win(const bgf::Player<char>&) const {
    // GameEngine checks the active player immediately after each move.
    return last_move_won;
}

bool WordBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && !last_move_won;
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int x = 0; x < 3; ++x) {
        for (int y = 0; y < 3; ++y) {
            if (board[x][y] == BLANK) moves.emplace_back(x, y, symbol);
        }
    }
    return moves;
}

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    std::string name1 = prompt_player_name("Player 1");
    auto type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2");
    auto type2 = prompt_player_type("Player 2");

    auto create_player = [](const std::string& name, char symbol, bgf::PlayerType type)
        -> std::shared_ptr<bgf::Player<char>> {

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        if (type == bgf::PlayerType::AI)
            return std::make_shared<WordSmartAI>(name, symbol);

        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player(name1, 'X', type1),
        create_player(name2, 'O', type2)
    };
}
std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name() << ", enter row, column and letter (e.g. 1 2 A): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row and column from 0 to 2 and one letter: ";
    }
    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}
WordSmartAI::WordSmartAI(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> WordSmartAI::choose_move() {
    const bgf::Board<char>* currentBoard = get_board_ptr();

    if (!currentBoard)
        return std::nullopt;

    auto board = dynamic_cast<const WordBoard*>(currentBoard);

    if (!board)
        return std::nullopt;

    auto moves = board->get_valid_moves(symbol);

    if (moves.empty())
        return std::nullopt;

    // 1. Win immediately
    for (const auto& move : moves) {
        for (char letter = 'A'; letter <= 'Z'; letter++) {
            bgf::Move<char> testMove(move.get_x(), move.get_y(), letter);

            if (board->is_winning_move(testMove))
                return testMove;
        }
    }

    // 2. Choose the best move
    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> bestMove;

    for (const auto& move : moves) {
        for (char letter = 'A'; letter <= 'Z'; letter++) {
            bgf::Move<char> testMove(move.get_x(), move.get_y(), letter);

            int score = board->evaluate_move(testMove);

            if (score > bestScore) {
                bestScore = score;
                bestMove = testMove;
            }
        }
    }

    return bestMove;
}

#pragma once
#include "BoardGame_Framework.h"
using namespace std;

class FourByFourBoard : public bgf::Board<char> {
public:
    FourByFourBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    unique_ptr<bgf::Board<char>> clone() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool has_win(char symbol) const;
    int evaluate(char symbol) const;
};

class FourByFourMinimaxPlayer : public bgf::Player<char> {
public:
    FourByFourMinimaxPlayer(string name, char symbol);
    optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();
    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};

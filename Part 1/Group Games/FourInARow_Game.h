#pragma once

#include "BoardGame_Framework.h"
#include <vector>

using namespace std;

class FourInARowBoard : public bgf::Board<char> {
public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    unique_ptr<bgf::Board<char>> clone() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInARowMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int score_window(char c1, char c2, char c3, char c4) const;
    int evaluate(const bgf::Board<char>& b) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_max) const;

public:
    FourInARowMinimaxPlayer(string name, char symbol);
    optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
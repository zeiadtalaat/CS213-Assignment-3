#pragma once

#include "BoardGame_Framework.h"
#include <deque>
#include <vector>

using namespace std;
using namespace bgf;

class InfinityBoard : public Board<char> {
private:
    deque<pair<int, int>> movesX;
    deque<pair<int, int>> movesO;
    vector<pair<int, int>> removedMoves;

public:
    InfinityBoard();

    bool update_board(const Move<char>& move) override;
    bool undo_move(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;

    pair<int, int> get_oldest_move(char symbol) const;
};

class InfinityMinimaxPlayer : public Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const Board<char>& b) const;
    int minimax(Board<char>& sim_board, int depth, bool is_max) const;

public:
    InfinityMinimaxPlayer(string name, char symbol);
    optional<Move<char>> choose_move() override;
};

class InfinityConsoleUI : public ConsoleUI<char> {
public:
    InfinityConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};
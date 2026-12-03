
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"

#include <iostream>
#include <memory>
#include <limits>

using namespace std;
using namespace bgf;

// Classic XO
void play_xo() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

// Infinity Tic-Tac-Toe
void play_infinity() {
    auto ui = make_shared<InfinityConsoleUI>();
    auto board = make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

// Memory Tic-Tac-Toe
void play_memory() {
    auto ui = make_shared<MemoryConsoleUI>();
    auto board = make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        cout << "\n==============================\n"
             << "      FCAI Board Games Menu\n"
             << "==============================\n"
             << "1. Classic X-O (3x3)\n"
             << "2. Infinity Tic-Tac-Toe\n"
             << "3. Memory Tic-Tac-Toe\n"
             << "0. Exit\n"
             << "Choose a game: ";

        int choice;

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Try again.\n";
            continue;
        }

        if (choice == 0) {
            cout << "Goodbye!\n";
            break;
        }

        switch (choice) {
        case 1:
            play_xo();
            break;

        case 2:
            play_infinity();
            break;

        case 3:
            play_memory();
            break;

        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}

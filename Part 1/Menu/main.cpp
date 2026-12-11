#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "Game3_5x5.h"
#include "Game4_Word.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"

#include <iostream>
#include <memory>
#include <limits>

using namespace std;
using namespace bgf;

void play_xo() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_sus() {
    auto ui = make_shared<SUSConsoleUI>();
    auto board = make_shared<SUSBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_a_row() {
    auto ui = make_shared<FourInARowConsoleUI>();
    auto board = make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_5x5() {
    auto ui = make_shared<FiveByFiveConsoleUI>();
    auto board = make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_word() {
    auto board = make_shared<WordBoard>("dic.txt");
    if (!board->dictionary_loaded()) {
        cout << "Warning: dic.txt could not be loaded or is empty!\n";
    }
    auto ui = make_shared<WordConsoleUI>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = make_shared<MisereConsoleUI>();
    auto board = make_shared<MisereBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = make_shared<DiamondConsoleUI>();
    auto board = make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_4x4() {
    auto ui = make_shared<FourByFourConsoleUI>();
    auto board = make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid() {
    auto ui = make_shared<PyramidConsoleUI>();
    auto board = make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    GameEngine<int> game(board, players, ui);
    game.run();
}

void play_infinity() {
    auto ui = make_shared<InfinityConsoleUI>();
    auto board = make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    GameEngine<char> game(board, players, ui);
    game.run();
}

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
             << "2. SUS\n"
             << "3. Four-in-a-row\n"
             << "4. 5 x 5 Tic Tac Toe\n"
             << "5. Word Tic-tac-toe\n"
             << "6. Misere Tic Tac Toe\n"
             << "7. Diamond Tic-Tac-Toe\n"
             << "8. 4 x 4 Tic-Tac-Toe\n"
             << "9. Pyramid Tic-Tac-Toe\n"
             << "10. Numerical Tic-Tac-Toe\n"
             << "11. Infinity Tic-Tac-Toe\n"
             << "12. Memory Tic-Tac-Toe\n"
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
            play_sus();
            break;

        case 3:
            play_four_in_a_row();
            break;

        case 4:
            play_5x5();
            break;

        case 5:
            play_word();
            break;

        case 6:
            play_misere();
            break;

        case 7:
            play_diamond();
            break;

        case 8:
            play_4x4();
            break;

        case 9:
            play_pyramid();
            break;

        case 10:
            play_numerical();
            break;

        case 11:
            play_infinity();
            break;

        case 12:
            play_memory();
            break;

        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
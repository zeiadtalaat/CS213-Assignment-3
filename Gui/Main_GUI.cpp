#define NOMINMAX
#include <windows.h>
#include <array>
#include <cctype>
#include <memory>
#include <string>
#include <vector>

// Framework & All 12 Games Headers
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

// Control IDs
enum ControlID {
    ID_GAME_BASE = 100,      // 100..111 for the 12 games
    ID_MODE_AI = 201,
    ID_MODE_2P = 202,
    ID_CELL_BASE = 1000      // 1000+ for grid cells
};

// Global State
HWND g_hwndMain = nullptr;
HWND g_statusText = nullptr;
HWND g_hintText = nullptr;
HWND g_inputBox = nullptr;
HFONT g_uiFont = nullptr;
HFONT g_boardFont = nullptr;

std::vector<std::vector<HWND>> g_gridButtons;
int g_currentGame = 0;       // 0 to 11
bool g_vsAI = true;
int g_selectedFromR = -1;    // Used for 4x4 piece-moving game
int g_selectedFromC = -1;

// Two engines: char-based games (11 games) and int-based game (Numerical)
std::unique_ptr<bgf::GameEngine<char>> g_charEngine;
std::unique_ptr<bgf::GameEngine<int>>  g_intEngine;

const char* GAME_NAMES[12] = {
    "1. Classic X-O (3x3)",
    "2. SUS (3x3)",
    "3. Four-in-a-Row (6x7)",
    "4. 5x5 Tic-Tac-Toe",
    "5. Word Tic-Tac-Toe",
    "6. Misere Tic-Tac-Toe",
    "7. Diamond Tic-Tac-Toe",
    "8. 4x4 Moving X-O",
    "9. Pyramid Tic-Tac-Toe",
    "10. Numerical (1-9)",
    "11. Infinity X-O",
    "12. Memory X-O"
};

// Destroy old grid buttons before drawing a new game board
void ClearGrid() {
    for (auto& row : g_gridButtons) {
        for (HWND btn : row) {
            if (btn) DestroyWindow(btn);
        }
    }
    g_gridButtons.clear();
    g_selectedFromR = -1;
    g_selectedFromC = -1;
}

// Create dynamic grid matching current board dimensions and shape
void BuildGrid(int rows, int cols) {
    ClearGrid();
    g_gridButtons.resize(rows, std::vector<HWND>(cols, nullptr));

    int areaX = 250;
    int areaY = 125;
    int maxW = 490;
    int maxH = 440;

    int cellW = std::min(95, (maxW - (cols - 1) * 6) / cols);
    int cellH = std::min(95, (maxH - (rows - 1) * 6) / rows);
    int cellSize = std::min(cellW, cellH);

    int fontSize = (cellSize >= 80) ? 40 : (cellSize >= 60 ? 28 : 22);
    if (g_boardFont) DeleteObject(g_boardFont);
    g_boardFont = CreateFontA(fontSize, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            // Hide non-playable cells for Diamond (game 6) and Pyramid (game 8)
            if (g_currentGame == 6 && (std::abs(r - 2) + std::abs(c - 2) > 2)) continue;
            if (g_currentGame == 8 && (c < 2 - r || c > 2 + r)) continue;

            int id = ID_CELL_BASE + r * 20 + c;
            HWND btn = CreateWindowA("BUTTON", " ",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                areaX + c * (cellSize + 6), areaY + r * (cellSize + 6),
                cellSize, cellSize,
                g_hwndMain, (HMENU)(INT_PTR)id, nullptr, nullptr);

            SendMessageA(btn, WM_SETFONT, (WPARAM)g_boardFont, TRUE);
            g_gridButtons[r][c] = btn;
        }
    }
}

// Sync GUI buttons and status labels with the active GameEngine
void UpdateScreen() {
    bool isNumerical = (g_currentGame == 9);
    bool isOver = isNumerical
        ? (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS)
        : (g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    if (isNumerical) {
        const auto mat = g_intEngine->get_board().get_display_matrix();
        for (int r = 0; r < (int)mat.size(); ++r) {
            for (int c = 0; c < (int)mat[r].size(); ++c) {
                if (!g_gridButtons[r][c]) continue;
                std::string txt = (mat[r][c] == 0) ? " " : std::to_string(mat[r][c]);
                SetWindowTextA(g_gridButtons[r][c], txt.c_str());
                EnableWindow(g_gridButtons[r][c], !isOver);
            }
        }
    }
    else {
        const auto mat = g_charEngine->get_board().get_display_matrix();
        for (int r = 0; r < (int)mat.size(); ++r) {
            for (int c = 0; c < (int)mat[r].size(); ++c) {
                if (!g_gridButtons[r][c]) continue;
                char ch = mat[r][c];
                if (ch == '.' || ch == '#') ch = ' ';
                char label[2] = { ch, '\0' };
                SetWindowTextA(g_gridButtons[r][c], label);
                EnableWindow(g_gridButtons[r][c], !isOver);
            }
        }
    }

    if (isOver) {
        std::string msg = isNumerical
            ? g_intEngine->get_status_message()
            : g_charEngine->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(g_hwndMain, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
    }
    else {
        std::string turn = "Turn: ";
        turn += isNumerical
            ? g_intEngine->get_current_player().get_name()
            : g_charEngine->get_current_player().get_name();

        if (g_currentGame == 7 && g_selectedFromR != -1) {
            turn += " | Selected (" + std::to_string(g_selectedFromR) + "," + std::to_string(g_selectedFromC) + ") -> Click destination";
        }
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

// Initialize selected game and mode
void StartSelectedGame(int gameIdx, bool vsAI) {
    g_currentGame = gameIdx;
    g_vsAI = vsAI;
    g_charEngine.reset();
    g_intEngine.reset();

    // Show input box only for Word (4) and Numerical (9)
    bool needsInput = (gameIdx == 4 || gameIdx == 9);
    ShowWindow(g_inputBox, needsInput ? SW_SHOW : SW_HIDE);
    SetWindowTextA(g_inputBox, "");

    switch (gameIdx) {
    case 0: { // Classic X-O
        SetWindowTextA(g_hintText, "Classic 3x3 X-O: Click any empty square.");
        auto b = std::make_shared<XOBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<XOMinimaxPlayer>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(3, 3);
        break;
    }
    case 1: { // SUS
        SetWindowTextA(g_hintText, "SUS (3x3): Form S-U-S sequences. Player 1 = S, Player 2 = U.");
        auto b = std::make_shared<SUSBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player 1 (S)", 'S', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<SUSMinimaxPlayer>("Smart AI (U)", 'U'))
            : std::make_shared<bgf::Player<char>>("Player 2 (U)", 'U', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(3, 3);
        break;
    }
    case 2: { // Four-in-a-row
        SetWindowTextA(g_hintText, "Four-in-a-Row (6x7): Click any column to drop your mark.");
        auto b = std::make_shared<FourInARowBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<FourInARowMinimaxPlayer>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(6, 7);
        break;
    }
    case 3: { // 5x5 Tic-Tac-Toe
        SetWindowTextA(g_hintText, "5x5 Tic-Tac-Toe: Most 3-in-a-row lines after 24 moves wins.");
        auto b = std::make_shared<FiveByFiveBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<FiveByFiveSmartAI>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(5, 5);
        break;
    }
    case 4: { // Word Tic-Tac-Toe
        SetWindowTextA(g_hintText, "Word X-O: Type a letter (A-Z) in the box, then click a cell.");
        auto b = std::make_shared<WordBoard>("dic.txt");
        if (!b->dictionary_loaded()) {
            MessageBoxA(g_hwndMain, "Warning: dic.txt not found in working directory!", "Dictionary Missing", MB_OK | MB_ICONWARNING);
        }
        auto p1 = std::make_shared<bgf::Player<char>>("Player 1", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<WordSmartAI>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(3, 3);
        break;
    }
    case 5: { // Misere
        SetWindowTextA(g_hintText, "Misere (3x3): Avoid making 3-in-a-row! Whoever completes 3 loses.");
        auto b = std::make_shared<MisereBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<MisereMinimaxPlayer>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(3, 3);
        break;
    }
    case 6: { // Diamond
        SetWindowTextA(g_hintText, "Diamond: Complete a line of 3 AND a line of 4 in different directions.");
        auto b = std::make_shared<DiamondBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<DiamondMinimaxPlayer>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(5, 5);
        break;
    }
    case 7: { // 4x4 Moving
        SetWindowTextA(g_hintText, "4x4 Moving: Click your piece first, then click an adjacent empty square.");
        auto b = std::make_shared<FourByFourBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<FourByFourMinimaxPlayer>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(4, 4);
        break;
    }
    case 8: { // Pyramid
        SetWindowTextA(g_hintText, "Pyramid: Align 3 marks horizontally, vertically, or diagonally.");
        auto b = std::make_shared<PyramidBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<PyramidMinimaxPlayer>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(3, 5);
        break;
    }
    case 9: { // Numerical
        SetWindowTextA(g_hintText, "Numerical: Type Odd (1,3,5,7,9) or Even (2,4,6,8) in box, then click cell. Sum=15.");
        auto b = std::make_shared<NumericalBoard>();
        auto p1 = std::make_shared<bgf::Player<int>>("Player 1 (Odd)", 1, bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<int>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<int>>(std::make_shared<NumericalMinimaxPlayer>("Smart AI (Even)", 2))
            : std::make_shared<bgf::Player<int>>("Player 2 (Even)", 2, bgf::PlayerType::HUMAN);
        g_intEngine = std::make_unique<bgf::GameEngine<int>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(3, 3);
        break;
    }
    case 10: { // Infinity
        SetWindowTextA(g_hintText, "Infinity (3x3): Max 3 marks per player; oldest mark vanishes on 4th move.");
        auto b = std::make_shared<InfinityBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<InfinityMinimaxPlayer>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(3, 3);
        break;
    }
    case 11: { // Memory
        SetWindowTextA(g_hintText, "Memory (3x3): Marks are hidden as '?' after placement. Remember your spots!");
        auto b = std::make_shared<MemoryBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = vsAI
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<bgf::RandomPlayer<char>>("Computer (Random)", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
        BuildGrid(3, 3);
        break;
    }
    }

    UpdateScreen();
}

// Handle board cell clicks
void HandleCellClick(int r, int c) {
    // 1. Numerical Tic-Tac-Toe (int engine)
    if (g_currentGame == 9) {
        if (!g_intEngine || g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        char buf[16] = {};
        GetWindowTextA(g_inputBox, buf, sizeof(buf));
        int num = std::atoi(buf);
        if (num < 1 || num > 9) {
            MessageBoxA(g_hwndMain, "Please enter a valid number (1-9) in the input box first.", "Invalid Input", MB_OK);
            return;
        }
        if (g_intEngine->submit_move(bgf::Move<int>(r, c, num))) {
            SetWindowTextA(g_inputBox, "");
            g_intEngine->step_ai();
            UpdateScreen();
        }
        else {
            MessageBoxA(g_hwndMain, "Invalid move! Check turn parity (Odd/Even) or unused numbers.", "Invalid Move", MB_OK);
        }
        return;
    }

    if (!g_charEngine || g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
    char sym = g_charEngine->get_current_player().get_symbol();

    // 2. Word Tic-Tac-Toe (needs letter from input box)
    if (g_currentGame == 4) {
        char buf[16] = {};
        GetWindowTextA(g_inputBox, buf, sizeof(buf));
        char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(buf[0])));
        if (!std::isalpha(static_cast<unsigned char>(letter))) {
            MessageBoxA(g_hwndMain, "Please enter a letter (A-Z) in the input box first.", "Invalid Letter", MB_OK);
            return;
        }
        if (g_charEngine->submit_move(bgf::Move<char>(r, c, letter))) {
            SetWindowTextA(g_inputBox, "");
            g_charEngine->step_ai();
            UpdateScreen();
        }
        return;
    }

    // 3. 4x4 Moving Tic-Tac-Toe (2-click move: origin -> destination)
    if (g_currentGame == 7) {
        const auto& mat = g_charEngine->get_board().get_board_matrix();
        if (mat[r][c] == sym) {
            g_selectedFromR = r;
            g_selectedFromC = c;
            UpdateScreen();
            return;
        }
        if (g_selectedFromR != -1) {
            if (g_charEngine->submit_move(bgf::Move<char>(r, c, sym, g_selectedFromR, g_selectedFromC))) {
                g_selectedFromR = -1;
                g_selectedFromC = -1;
                g_charEngine->step_ai();
                UpdateScreen();
            }
            else {
                MessageBoxA(g_hwndMain, "Invalid move! Select an adjacent empty horizontal/vertical cell.", "Invalid Move", MB_OK);
            }
        }
        else {
            MessageBoxA(g_hwndMain, "Click one of your own pieces first!", "Select Piece", MB_OK);
        }
        return;
    }

    // 4. All standard placement games (X-O, SUS, Four-in-a-Row, 5x5, Misere, Diamond, Pyramid, Infinity, Memory)
    if (g_charEngine->submit_move(bgf::Move<char>(r, c, sym))) {
        g_charEngine->step_ai();
        UpdateScreen();
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_hwndMain = hwnd;
        g_uiFont = CreateFontA(18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        // Left Sidebar: 12 Game Buttons
        for (int i = 0; i < 12; ++i) {
            HWND btn = CreateWindowA("BUTTON", GAME_NAMES[i],
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                15, 15 + i * 44, 210, 38,
                hwnd, (HMENU)(INT_PTR)(ID_GAME_BASE + i), nullptr, nullptr);
            SendMessageA(btn, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        }

        // Top Bar: Mode Buttons & Input Box
        HWND btnAI = CreateWindowA("BUTTON", "New: Human vs AI",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            250, 15, 165, 36, hwnd, (HMENU)ID_MODE_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA("BUTTON", "New: 2 Players",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            425, 15, 165, 36, hwnd, (HMENU)ID_MODE_2P, nullptr, nullptr);

        g_inputBox = CreateWindowA("EDIT", "",
            WS_CHILD | WS_BORDER | ES_CENTER | ES_UPPERCASE,
            605, 15, 130, 36, hwnd, nullptr, nullptr, nullptr);

        g_statusText = CreateWindowA("STATIC", "Turn: Player X",
            WS_VISIBLE | WS_CHILD | SS_LEFT,
            250, 62, 490, 24, hwnd, nullptr, nullptr, nullptr);

        g_hintText = CreateWindowA("STATIC", "",
            WS_VISIBLE | WS_CHILD | SS_LEFT,
            250, 88, 490, 24, hwnd, nullptr, nullptr, nullptr);

        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(g_inputBox, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(g_hintText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        StartSelectedGame(0, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id >= ID_GAME_BASE && id < ID_GAME_BASE + 12) {
            StartSelectedGame(id - ID_GAME_BASE, g_vsAI);
        }
        else if (id == ID_MODE_AI) {
            StartSelectedGame(g_currentGame, true);
        }
        else if (id == ID_MODE_2P) {
            StartSelectedGame(g_currentGame, false);
        }
        else if (id >= ID_CELL_BASE) {
            int offset = id - ID_CELL_BASE;
            int r = offset / 20;
            int c = offset % 20;
            HandleCellClick(r, c);
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAIBoardGamesGUI";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("FCAIBoardGamesGUI", "CS213 Board Games Suite (GUI)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 780, 610,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
#include "Obstacles_Game.h"
#include <algorithm>
using namespace std;

//Board 
//12345
//12345

ObstaclesBoard::ObstaclesBoard() : bgf::Board<char>(6, 6, BLANK) {}

bool ObstaclesBoard::has_four(char s) const {
    if (s == BLANK || s == OBSTACLE) return false;
    static constexpr int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            for (const auto& [dr, dc] : dirs)
                if (in_bounds(r + 3 * dr, c + 3 * dc) &&
                    board[r][c] == s && board[r + dr][c + dc] == s &&
                    board[r + 2 * dr][c + 2 * dc] == s && board[r + 3 * dr][c + 3 * dc] == s)
                    return true;
    return false;
}

bool ObstaclesBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != BLANK || sym == BLANK || sym == OBSTACLE)
        return false;

    board[x][y] = sym;
    ++n_moves;

    if (n_moves % 2 == 0 && !has_four('X') && !has_four('O')) {
        auto empty = get_valid_moves(OBSTACLE);
        for (int k = 0; k < 2 && !empty.empty(); ++k) {
            int idx = uniform_int_distribution<int>(0, static_cast<int>(empty.size()) - 1)(rng);
            board[empty[idx].get_x()][empty[idx].get_y()] = OBSTACLE;
            empty[idx] = empty.back();
            empty.pop_back();
        }
    }
    return true;
}

    bool ObstaclesBoard::is_win(const bgf::Player<char>& player) const {
        return has_four(player.get_symbol());
}

bool ObstaclesBoard::is_draw(const bgf::Player<char>& player) const {
         return !is_win(player) && !has_four('X') && !has_four('O') && get_valid_moves(BLANK).empty();
}

    unique_ptr<bgf::Board<char>> ObstaclesBoard::clone() const {
    return make_unique<ObstaclesBoard>(*this);
}

    vector<bgf::Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
         vector<bgf::Move<char>> moves;

        for (int i = 0; i < rows; ++i)
             for (int j = 0; j < columns; ++j)
             if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);


    return moves;
}

// ObstaclesAIPlayer 

ObstaclesAIPlayer::ObstaclesAIPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {}

int ObstaclesAIPlayer::evaluate(const vector<vector<char>>& g) const {
    static constexpr int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    static constexpr int weights[4] = { 0, 2, 12, 100 };
    char opp = (symbol == 'X') ? 'O' : 'X';
    int total = 0;

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            for (const auto& [dr, dc] : dirs) {
                int r3 = r + 3 * dr, c3 = c + 3 * dc;
                if (r3 < 0 || r3 >= 6 || c3 < 0 || c3 >= 6) continue;

                int ai_cnt = 0, opp_cnt = 0;
                bool blocked = false;
                for (int k = 0; k < 4; ++k) {
                    char cell = g[r + k * dr][c + k * dc];
                    if (cell == symbol) ++ai_cnt;
                    else if (cell == opp) ++opp_cnt;
                    else if (cell != ' ') { blocked = true; break; }
                }
                if (blocked || (ai_cnt > 0 && opp_cnt > 0)) continue;
                if (ai_cnt == 4) return 100000;
                if (opp_cnt == 4) return -100000;
                total += weights[ai_cnt] - (opp_cnt == 3 ? 120 : weights[opp_cnt]);
            }
        }
    }
    return total;
}

int ObstaclesAIPlayer::minimax(vector<vector<char>>& g, int depth, bool is_max, int alpha, int beta) const {
    int score = evaluate(g);
    if (score >= 100000) return score + depth;
    if (score <= -100000) return score - depth;
    if (depth == 0) return score;

    static constexpr int order[6] = { 2, 3, 1, 4, 0, 5 };
    char opp = (symbol == 'X') ? 'O' : 'X';
    int best = is_max ? numeric_limits<int>::min() : numeric_limits<int>::max();
    bool moved = false;

    for (int r : order) {
        for (int c : order) {
            if (g[r][c] != ' ') continue;
            moved = true;
            g[r][c] = is_max ? symbol : opp;
            int val = minimax(g, depth - 1, !is_max, alpha, beta);
            g[r][c] = ' ';

            if (is_max) {
                best = max(best, val);
                alpha = max(alpha, best);
            } else {
                best = min(best, val);
                beta = min(beta, best);
            }
            if (beta <= alpha) return best;
        }
    }
    return moved ? best : score;
}

optional<bgf::Move<char>> ObstaclesAIPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return nullopt;

    auto moves = board->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    auto g = board->get_board_matrix();
    int depth = (moves.size() <= 16) ? 4 : 3;
    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move;

    static constexpr int order[6] = { 2, 3, 1, 4, 0, 5 };
    for (int r : order) {
        for (int c : order) {
            if (g[r][c] != ' ') continue;
            g[r][c] = symbol;
            int score = minimax(g, depth - 1, false, best_score, numeric_limits<int>::max());
            g[r][c] = ' ';

            if (score > best_score) {
                best_score = score;
                best_move = bgf::Move<char>(r, c, symbol);
            }
        }
    }
    return best_move;
}

//ObstaclesConsole

ObstaclesConsoleUI::ObstaclesConsoleUI() : bgf::ConsoleUI<char>(3) {}

void ObstaclesConsoleUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    int moves_count = 0;
    for (const auto& row : matrix) {
        for (char cell : row) {
            if (cell == 'X' || cell == 'O') {
                ++moves_count;
            }
        }
    }

    if (moves_count == 0) {
        cout << "\n=== Obstacles X-O (6x6) - Start ===";
    } else {
        char last_sym = (moves_count % 2 == 1) ? 'X' : 'O';
        cout << "\n--- Move #" << moves_count << " (Player " << last_sym << ") ---";
    }

    bgf::ConsoleUI<char>::display_board_matrix(matrix);
}

array<shared_ptr<bgf::Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
    auto prompt_type = [](const string& label) -> bgf::PlayerType {
        cout << "Choose " << label << " type:\n"
             << "1. Human\n"
             << "2. Smart AI\n> ";
        int choice = 1;
        while (!(cin >> choice) || (choice != 1 && choice != 2)) {
            if (cin.eof()) return bgf::PlayerType::HUMAN;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid choice. Enter 1 or 2: ";
        }
        return (choice == 2) ? bgf::PlayerType::AI : bgf::PlayerType::HUMAN;
    };

    auto make = [this, &prompt_type](const string& label, char sym) -> shared_ptr<bgf::Player<char>> {
        bgf::PlayerType type = prompt_type(label);
        if (type == bgf::PlayerType::AI) {
            return make_shared<ObstaclesAIPlayer>(string("Smart AI (") + sym + ")", sym);
        }
        string name = prompt_player_name(label);
        return make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    };
    return { make("Player X", 'X'), make("Player O", 'O') };
}

optional<bgf::Move<char>> ObstaclesConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0 to 5): ";


        while (!(cin>>x>>y) || x< 0|| x > 5 || y< 0 || y >5) {
             cin.clear();
                 cin.ignore(numeric_limits<streamsize>::max(), '\n');
        
         cout << "Invalid input Enter x and y (From 0 to 5): ";

    }
    return bgf::Move<char>(x, y, player.get_symbol());
}

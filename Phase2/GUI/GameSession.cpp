#include "GameSession.h"
#include "AssetLoader.h"

#include "5x5.h"
#include "Diamond_TicTacToe.h"
#include "FourByFour_Game.h"
#include "FourInRow_Game.h"
#include "Misere_TicTacToe.h"
#include "Numerical_Game.h"
#include "Obstacles_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "XO_Game.h"
#include "memory.h"
#include "word.h"

#include <QTextStream>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <random>
#include <unordered_set>

namespace {

const std::unordered_set<std::string>& sharedWordDict() {
    static const std::unordered_set<std::string> s_dict = []() {
        std::unordered_set<std::string> out;
        const QByteArray bytes = AssetLoader::instance().readAssetBytes(QStringLiteral(":/assets/words.txt"));
        QTextStream ts(bytes);
        while (!ts.atEnd()) {
            const QString w = ts.readLine().trimmed().toUpper();
            if (!w.isEmpty()) {
                out.insert(w.toStdString());
            }
        }
        return out;
    }();
    return s_dict;
}

// ==================== Smart AI Players for Games Without One in games/ ====================

class Smart5x5Player : public bgf::Player<char> {
public:
    Smart5x5Player(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* board = get_board_ptr();
        if (!board) return std::nullopt;
        auto moves = board->get_valid_moves(symbol);
        if (moves.empty()) return std::nullopt;

        const char opp = (symbol == 'X') ? 'O' : 'X';
        auto g = board->get_board_matrix();

        auto count3 = [](const std::vector<std::vector<char>>& m, char s) -> int {
            int cnt = 0;
            for (int i = 0; i < 5; ++i) {
                for (int j = 0; j <= 2; ++j) {
                    if (m[i][j] == s && m[i][j + 1] == s && m[i][j + 2] == s) ++cnt;
                    if (m[j][i] == s && m[j + 1][i] == s && m[j + 2][i] == s) ++cnt;
                }
            }
            for (int i = 0; i <= 2; ++i) {
                for (int j = 0; j <= 2; ++j) {
                    if (m[i][j] == s && m[i + 1][j + 1] == s && m[i + 2][j + 2] == s) ++cnt;
                    if (m[i + 2][j] == s && m[i + 1][j + 1] == s && m[i][j + 2] == s) ++cnt;
                }
            }
            return cnt;
        };

        auto evalBoard = [&](const std::vector<std::vector<char>>& m) -> int {
            int score = (count3(m, symbol) - count3(m, opp)) * 100;
            for (int r = 0; r < 5; ++r) {
                for (int c = 0; c < 5; ++c) {
                    int w = (3 - std::abs(r - 2)) + (3 - std::abs(c - 2));
                    if (m[r][c] == symbol) score += w;
                    else if (m[r][c] == opp) score -= w;
                }
            }
            return score;
        };

        int bestScore = std::numeric_limits<int>::min();
        bgf::Move<char> bestMove = moves.front();

        for (const auto& mv : moves) {
            const int r = mv.get_x();
            const int c = mv.get_y();
            g[r][c] = symbol;

            int worstReply = std::numeric_limits<int>::max();
            bool hasReply = false;
            for (int rr = 0; rr < 5; ++rr) {
                for (int cc = 0; cc < 5; ++cc) {
                    if (g[rr][cc] != ' ') continue;
                    hasReply = true;
                    g[rr][cc] = opp;
                    worstReply = std::min(worstReply, evalBoard(g));
                    g[rr][cc] = ' ';
                }
            }
            const int sc = hasReply ? worstReply : evalBoard(g);
            g[r][c] = ' ';

            if (sc > bestScore) {
                bestScore = sc;
                bestMove = mv;
            }
        }
        return bestMove;
    }
};

class SmartMemoryPlayer : public bgf::Player<char> {
public:
    SmartMemoryPlayer(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* board = get_board_ptr();
        if (!board) return std::nullopt;
        auto moves = board->get_valid_moves(symbol);
        if (moves.empty()) return std::nullopt;

        auto g = board->get_board_matrix();
        const char opp = (symbol == 'X') ? 'O' : 'X';

        auto hasWin = [](const std::vector<std::vector<char>>& m, char s) -> bool {
            for (int i = 0; i < 3; ++i) {
                if ((m[i][0] == s && m[i][1] == s && m[i][2] == s) ||
                    (m[0][i] == s && m[1][i] == s && m[2][i] == s))
                    return true;
            }
            return (m[0][0] == s && m[1][1] == s && m[2][2] == s) ||
                   (m[2][0] == s && m[1][1] == s && m[0][2] == s);
        };

        auto minimax = [&](auto& self, bool isMax, int depth) -> int {
            if (hasWin(g, symbol)) return 20 - depth;
            if (hasWin(g, opp)) return depth - 20;

            bool full = true;
            for (int r = 0; r < 3 && full; ++r)
                for (int c = 0; c < 3 && full; ++c)
                    if (g[r][c] == ' ') full = false;
            if (full) return 0;

            int best = isMax ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    if (g[r][c] != ' ') continue;
                    g[r][c] = isMax ? symbol : opp;
                    int val = self(self, !isMax, depth + 1);
                    g[r][c] = ' ';
                    best = isMax ? std::max(best, val) : std::min(best, val);
                }
            }
            return best;
        };

        int bestScore = std::numeric_limits<int>::min();
        bgf::Move<char> bestMove = moves.front();
        for (const auto& mv : moves) {
            g[mv.get_x()][mv.get_y()] = symbol;
            int sc = minimax(minimax, false, 0);
            g[mv.get_x()][mv.get_y()] = ' ';
            if (sc > bestScore) {
                bestScore = sc;
                bestMove = mv;
            }
        }
        return bestMove;
    }
};

class SmartPyramidPlayer : public bgf::Player<char> {
public:
    SmartPyramidPlayer(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* board = get_board_ptr();
        if (!board) return std::nullopt;
        auto moves = board->get_valid_moves(symbol);
        if (moves.empty()) return std::nullopt;

        const char opp = (symbol == 'X') ? 'O' : 'X';
        auto g = board->get_board_matrix();

        static constexpr int LINES[7][3][2] = {
            {{1, 1}, {1, 2}, {1, 3}},
            {{2, 0}, {2, 1}, {2, 2}}, {{2, 1}, {2, 2}, {2, 3}}, {{2, 2}, {2, 3}, {2, 4}},
            {{0, 2}, {1, 2}, {2, 2}},
            {{0, 2}, {1, 1}, {2, 0}}, {{0, 2}, {1, 3}, {2, 4}}
        };

        auto hasWin = [&](char s) -> bool {
            for (const auto& l : LINES) {
                if (g[l[0][0]][l[0][1]] == s &&
                    g[l[1][0]][l[1][1]] == s &&
                    g[l[2][0]][l[2][1]] == s)
                    return true;
            }
            return false;
        };

        auto minimax = [&](auto& self, bool isMax, int depth, int alpha, int beta) -> int {
            if (hasWin(symbol)) return 20 - depth;
            if (hasWin(opp)) return depth - 20;

            bool any = false;
            for (int r = 0; r < 3 && !any; ++r)
                for (int c = 2 - r; c <= 2 + r && !any; ++c)
                    if (g[r][c] == '.') any = true;
            if (!any) return 0;

            int best = isMax ? -100 : 100;
            for (int r = 0; r < 3; ++r) {
                for (int c = 2 - r; c <= 2 + r; ++c) {
                    if (g[r][c] != '.') continue;
                    g[r][c] = isMax ? symbol : opp;
                    int val = self(self, !isMax, depth + 1, alpha, beta);
                    g[r][c] = '.';
                    if (isMax) {
                        best = std::max(best, val);
                        alpha = std::max(alpha, best);
                    } else {
                        best = std::min(best, val);
                        beta = std::min(beta, best);
                    }
                    if (beta <= alpha) return best;
                }
            }
            return best;
        };

        int bestScore = std::numeric_limits<int>::min();
        bgf::Move<char> bestMove = moves.front();
        for (const auto& mv : moves) {
            g[mv.get_x()][mv.get_y()] = symbol;
            int sc = minimax(minimax, false, 0, -100, 100);
            g[mv.get_x()][mv.get_y()] = '.';
            if (sc > bestScore) {
                bestScore = sc;
                bestMove = mv;
            }
        }
        return bestMove;
    }
};

class SmartFourByFourPlayer : public bgf::Player<char> {
public:
    SmartFourByFourPlayer(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* board = dynamic_cast<const FourByFourBoard*>(get_board_ptr());
        if (!board) return std::nullopt;
        auto moves = board->get_valid_moves(symbol);
        if (moves.empty()) return std::nullopt;

        const char opp = (symbol == 'X') ? 'O' : 'X';
        auto g = board->get_board_matrix();

        auto hasThree = [&](char s) -> bool {
            static constexpr int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4; ++c) {
                    for (const auto& [dr, dc] : dirs) {
                        int r2 = r + 2 * dr, c2 = c + 2 * dc;
                        if (r2 >= 0 && r2 < 4 && c2 >= 0 && c2 < 4 &&
                            g[r][c] == s && g[r + dr][c + dc] == s && g[r2][c2] == s)
                            return true;
                    }
                }
            }
            return false;
        };

        auto eval = [&]() -> int {
            static constexpr int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
            int score = 0;
            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4; ++c) {
                    for (const auto& [dr, dc] : dirs) {
                        int r2 = r + 2 * dr, c2 = c + 2 * dc;
                        if (r2 < 0 || r2 >= 4 || c2 < 0 || c2 >= 4) continue;
                        int mine = 0, his = 0;
                        for (int k = 0; k < 3; ++k) {
                            char ch = g[r + k * dr][c + k * dc];
                            if (ch == symbol) ++mine;
                            else if (ch == opp) ++his;
                        }
                        if (his == 0 && mine == 2) score += 12;
                        else if (mine == 0 && his == 2) score -= 14;
                    }
                }
            }
            return score;
        };

        auto genMoves = [&](char sym) {
            static constexpr int dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
            std::vector<bgf::Move<char>> out;
            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4; ++c) {
                    if (g[r][c] != sym) continue;
                    for (const auto& [dr, dc] : dirs) {
                        int nr = r + dr, nc = c + dc;
                        if (nr >= 0 && nr < 4 && nc >= 0 && nc < 4 && g[nr][nc] == ' ')
                            out.emplace_back(nr, nc, sym, r, c);
                    }
                }
            }
            return out;
        };

        auto minimax = [&](auto& self, int depth, bool isMax, int alpha, int beta) -> int {
            if (hasThree(symbol)) return 1000 + depth;
            if (hasThree(opp)) return -1000 - depth;
            if (depth == 0) return eval();

            auto ms = genMoves(isMax ? symbol : opp);
            if (ms.empty()) return 0;

            int best = isMax ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
            for (const auto& mv : ms) {
                const int fx = *mv.get_from_x(), fy = *mv.get_from_y();
                const int tx = mv.get_x(), ty = mv.get_y();
                g[tx][ty] = g[fx][fy];
                g[fx][fy] = ' ';
                int val = self(self, depth - 1, !isMax, alpha, beta);
                g[fx][fy] = g[tx][ty];
                g[tx][ty] = ' ';
                if (isMax) {
                    best = std::max(best, val);
                    alpha = std::max(alpha, best);
                } else {
                    best = std::min(best, val);
                    beta = std::min(beta, best);
                }
                if (beta <= alpha) break;
            }
            return best;
        };

        int bestScore = std::numeric_limits<int>::min();
        bgf::Move<char> bestMove = moves.front();
        for (const auto& mv : moves) {
            const int fx = *mv.get_from_x(), fy = *mv.get_from_y();
            const int tx = mv.get_x(), ty = mv.get_y();
            g[tx][ty] = g[fx][fy];
            g[fx][fy] = ' ';
            int sc = minimax(minimax, 3, false, bestScore, std::numeric_limits<int>::max());
            g[fx][fy] = g[tx][ty];
            g[tx][ty] = ' ';
            if (sc > bestScore) {
                bestScore = sc;
                bestMove = mv;
            }
        }
        return bestMove;
    }
};

class SmartWordPlayer : public bgf::Player<char> {
public:
    SmartWordPlayer(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* wb = dynamic_cast<const WordBoard*>(get_board_ptr());
        if (!wb) return std::nullopt;
        const auto g = wb->get_board_matrix();

        std::vector<std::pair<int, int>> empties;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                if (g[r][c] == ' ') empties.emplace_back(r, c);
        if (empties.empty()) return std::nullopt;

        const auto& dict = sharedWordDict();
        auto formsWord = [&](const std::vector<std::vector<char>>& m) -> bool {
            auto chk = [&](char a, char b, char c) {
                if (a == ' ' || b == ' ' || c == ' ') return false;
                return dict.count(std::string{a, b, c}) > 0;
            };
            for (int i = 0; i < 3; ++i) {
                if (chk(m[i][0], m[i][1], m[i][2]) || chk(m[0][i], m[1][i], m[2][i]))
                    return true;
            }
            return chk(m[0][0], m[1][1], m[2][2]) || chk(m[2][0], m[1][1], m[0][2]);
        };

        // 1) Try to win immediately with any A..Z letter
        auto sim = g;
        for (auto [r, c] : empties) {
            for (char ch = 'A'; ch <= 'Z'; ++ch) {
                sim[r][c] = ch;
                if (formsWord(sim)) {
                    return bgf::Move<char>(r, c, ch);
                }
            }
            sim[r][c] = ' ';
        }

        // 2) Otherwise choose a safe (cell, letter) that does not hand opponent an instant win
        std::vector<bgf::Move<char>> safeMoves;
        std::mt19937 rng{std::random_device{}()};
        const char candidates[] = {'E', 'A', 'R', 'S', 'T', 'O', 'I', 'N', 'L', 'D', 'C', 'M'};
        for (auto [r, c] : empties) {
            for (char ch : candidates) {
                sim[r][c] = ch;
                bool oppWins = false;
                for (auto [r2, c2] : empties) {
                    if (r2 == r && c2 == c) continue;
                    for (char ch2 = 'A'; ch2 <= 'Z'; ++ch2) {
                        sim[r2][c2] = ch2;
                        if (formsWord(sim)) {
                            oppWins = true;
                            break;
                        }
                    }
                    sim[r2][c2] = ' ';
                    if (oppWins) break;
                }
                sim[r][c] = ' ';
                if (!oppWins) {
                    safeMoves.emplace_back(r, c, ch);
                }
            }
        }

        if (!safeMoves.empty()) {
            std::uniform_int_distribution<int> dist(0, static_cast<int>(safeMoves.size()) - 1);
            return safeMoves[dist(rng)];
        }

        std::uniform_int_distribution<int> cellDist(0, static_cast<int>(empties.size()) - 1);
        std::uniform_int_distribution<int> charDist(0, 25);
        auto [r, c] = empties[cellDist(rng)];
        return bgf::Move<char>(r, c, static_cast<char>('A' + charDist(rng)));
    }
};

class SmartNumericalPlayer : public bgf::Player<int> {
public:
    SmartNumericalPlayer(std::string name, int symbol)
        : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<int>> choose_move() override {
        const auto* nb = dynamic_cast<const NumericalBoard*>(get_board_ptr());
        if (!nb) return std::nullopt;

        const auto g = nb->get_board_matrix();
        const bool amOdd = (symbol % 2 != 0);
        const auto myNums = NumericalBoard::available_numbers(g, amOdd);
        const auto oppNums = NumericalBoard::available_numbers(g, !amOdd);
        if (myNums.empty()) return std::nullopt;

        std::vector<std::pair<int, int>> empties;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                if (g[r][c] == 0) empties.emplace_back(r, c);
        if (empties.empty()) return std::nullopt;

        auto hasLine15 = [](const std::vector<std::vector<int>>& m) -> bool {
            auto ok = [&](int r0, int c0, int r1, int c1, int r2, int c2) {
                int a = m[r0][c0], b = m[r1][c1], c = m[r2][c2];
                return a != 0 && b != 0 && c != 0 && (a + b + c == 15);
            };
            for (int i = 0; i < 3; ++i) {
                if (ok(i, 0, i, 1, i, 2) || ok(0, i, 1, i, 2, i)) return true;
            }
            return ok(0, 0, 1, 1, 2, 2) || ok(0, 2, 1, 1, 2, 0);
        };

        auto sim = g;
        // 1) Immediate win
        for (auto [r, c] : empties) {
            for (int v : myNums) {
                sim[r][c] = v;
                if (hasLine15(sim)) return bgf::Move<int>(r, c, v);
            }
            sim[r][c] = 0;
        }

        // 2) Block opponent's immediate win cell
        for (auto [r, c] : empties) {
            bool oppWinsHere = false;
            for (int ov : oppNums) {
                sim[r][c] = ov;
                if (hasLine15(sim)) {
                    oppWinsHere = true;
                    break;
                }
            }
            sim[r][c] = 0;
            if (oppWinsHere) {
                for (int v : myNums) {
                    sim[r][c] = v;
                    bool stillThreat = false;
                    for (auto [r2, c2] : empties) {
                        if (r2 == r && c2 == c) continue;
                        for (int ov : oppNums) {
                            sim[r2][c2] = ov;
                            if (hasLine15(sim)) {
                                stillThreat = true;
                                break;
                            }
                        }
                        sim[r2][c2] = 0;
                        if (stillThreat) break;
                    }
                    sim[r][c] = 0;
                    if (!stillThreat) return bgf::Move<int>(r, c, v);
                }
                return bgf::Move<int>(r, c, myNums.front());
            }
        }

        // 3) Prefer center or safe move
        std::vector<bgf::Move<int>> safeMoves;
        for (auto [r, c] : empties) {
            for (int v : myNums) {
                sim[r][c] = v;
                bool oppInstantWin = false;
                for (auto [r2, c2] : empties) {
                    if (r2 == r && c2 == c) continue;
                    for (int ov : oppNums) {
                        sim[r2][c2] = ov;
                        if (hasLine15(sim)) {
                            oppInstantWin = true;
                            break;
                        }
                    }
                    sim[r2][c2] = 0;
                    if (oppInstantWin) break;
                }
                sim[r][c] = 0;
                if (!oppInstantWin) safeMoves.emplace_back(r, c, v);
            }
        }

        if (!safeMoves.empty()) {
            for (const auto& mv : safeMoves) {
                if (mv.get_x() == 1 && mv.get_y() == 1) return mv;
            }
            std::mt19937 rng{std::random_device{}()};
            std::uniform_int_distribution<int> dist(0, static_cast<int>(safeMoves.size()) - 1);
            return safeMoves[dist(rng)];
        }

        return bgf::Move<int>(empties.front().first, empties.front().second, myNums.front());
    }
};

QString charCellToToken(char ch) {
    if (ch == ' ' || ch == '.' || ch == '\0') {
        return {};
    }
    return QString(QChar(ch));
}

} // namespace

std::array<std::shared_ptr<bgf::Player<char>>, 2> GameSession::createCharPlayers(
    GameId id,
    GameMode mode,
    const QString& p1Name,
    const QString& p2Name) const {
    const std::string n1 = (p1Name.trimmed().isEmpty() ? QStringLiteral("Player 1") : p1Name.trimmed()).toStdString();
    const std::string n2 = (p2Name.trimmed().isEmpty() ? QStringLiteral("Player 2") : p2Name.trimmed()).toStdString();

    const char sym1 = (id == GameId::SUS) ? 'S' : ((id == GameId::Word) ? '1' : 'X');
    const char sym2 = (id == GameId::SUS) ? 'U' : ((id == GameId::Word) ? '2' : 'O');

    auto p1 = std::make_shared<bgf::Player<char>>(n1, sym1, bgf::PlayerType::HUMAN);
    std::shared_ptr<bgf::Player<char>> p2;

    switch (mode) {
    case GameMode::HumanVsHuman:
        p2 = std::make_shared<bgf::Player<char>>(n2, sym2, bgf::PlayerType::HUMAN);
        break;
    case GameMode::HumanVsComputer:
        p2 = std::make_shared<bgf::RandomPlayer<char>>(n2, sym2);
        break;
    case GameMode::HumanVsAI:
        switch (id) {
        case GameId::Classic:
            p2 = std::make_shared<XOMinimaxPlayer>(n2, sym2);
            break;
        case GameId::SUS:
            p2 = std::make_shared<SUSAIPlayer>(n2, sym2);
            break;
        case GameId::FourInARow:
            p2 = std::make_shared<FourInRowAIPlayer>(n2, sym2);
            break;
        case GameId::FiveByFive:
            p2 = std::make_shared<Smart5x5Player>(n2, sym2);
            break;
        case GameId::Word:
            p2 = std::make_shared<SmartWordPlayer>(n2, sym2);
            break;
        case GameId::Misere:
            p2 = std::make_shared<MisereAIPlayer>(n2, sym2);
            break;
        case GameId::Diamond:
            p2 = std::make_shared<DiamondAIPlayer>(n2, sym2);
            break;
        case GameId::FourByFour:
            p2 = std::make_shared<SmartFourByFourPlayer>(n2, sym2);
            break;
        case GameId::Pyramid:
            p2 = std::make_shared<SmartPyramidPlayer>(n2, sym2);
            break;
        case GameId::Obstacles:
            p2 = std::make_shared<ObstaclesAIPlayer>(n2, sym2);
            break;
        case GameId::Memory:
            p2 = std::make_shared<SmartMemoryPlayer>(n2, sym2);
            break;
        case GameId::Numerical:
            p2 = std::make_shared<bgf::RandomPlayer<char>>(n2, sym2);
            break;
        }
        break;
    }

    return {p1, p2};
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> GameSession::createIntPlayers(
    GameMode mode,
    const QString& p1Name,
    const QString& p2Name) const {
    const std::string n1 = (p1Name.trimmed().isEmpty() ? QStringLiteral("Player 1") : p1Name.trimmed()).toStdString();
    const std::string n2 = (p2Name.trimmed().isEmpty() ? QStringLiteral("Player 2") : p2Name.trimmed()).toStdString();

    auto p1 = std::make_shared<bgf::Player<int>>(n1, 1, bgf::PlayerType::HUMAN);
    std::shared_ptr<bgf::Player<int>> p2;

    switch (mode) {
    case GameMode::HumanVsHuman:
        p2 = std::make_shared<bgf::Player<int>>(n2, 2, bgf::PlayerType::HUMAN);
        break;
    case GameMode::HumanVsComputer:
        p2 = std::make_shared<bgf::RandomPlayer<int>>(n2, 2);
        break;
    case GameMode::HumanVsAI:
        p2 = std::make_shared<SmartNumericalPlayer>(n2, 2);
        break;
    }

    return {p1, p2};
}

std::shared_ptr<bgf::Board<char>> GameSession::cloneCharBoard(
    GameId id, const std::shared_ptr<bgf::Board<char>>& src) const {
    if (!src) {
        return nullptr;
    }
    if (auto c = src->clone()) {
        return std::shared_ptr<bgf::Board<char>>(std::move(c));
    }
    switch (id) {
    case GameId::Classic:
        if (const auto* b = dynamic_cast<const XOBoard*>(src.get())) return std::make_shared<XOBoard>(*b);
        break;
    case GameId::SUS:
        if (const auto* b = dynamic_cast<const SUSBoard*>(src.get())) return std::make_shared<SUSBoard>(*b);
        break;
    case GameId::FourInARow:
        if (const auto* b = dynamic_cast<const FourInRowBoard*>(src.get())) return std::make_shared<FourInRowBoard>(*b);
        break;
    case GameId::FiveByFive:
        if (const auto* b = dynamic_cast<const Board5x5*>(src.get())) return std::make_shared<Board5x5>(*b);
        break;
    case GameId::Word:
        if (const auto* b = dynamic_cast<const WordBoard*>(src.get())) return std::make_shared<WordBoard>(*b);
        break;
    case GameId::Misere:
        if (const auto* b = dynamic_cast<const MisereBoard*>(src.get())) return std::make_shared<MisereBoard>(*b);
        break;
    case GameId::Diamond:
        if (const auto* b = dynamic_cast<const DiamondBoard*>(src.get())) return std::make_shared<DiamondBoard>(*b);
        break;
    case GameId::FourByFour:
        if (const auto* b = dynamic_cast<const FourByFourBoard*>(src.get())) return std::make_shared<FourByFourBoard>(*b);
        break;
    case GameId::Pyramid:
        if (const auto* b = dynamic_cast<const PyramidBoard*>(src.get())) return std::make_shared<PyramidBoard>(*b);
        break;
    case GameId::Obstacles:
        if (const auto* b = dynamic_cast<const ObstaclesBoard*>(src.get())) return std::make_shared<ObstaclesBoard>(*b);
        break;
    case GameId::Memory:
        if (const auto* b = dynamic_cast<const MemoryBoard*>(src.get())) return std::make_shared<MemoryBoard>(*b);
        break;
    case GameId::Numerical:
        break;
    }
    return nullptr;
}

std::shared_ptr<bgf::Board<int>> GameSession::cloneIntBoard(
    const std::shared_ptr<bgf::Board<int>>& src) const {
    if (!src) {
        return nullptr;
    }
    if (auto c = src->clone()) {
        return std::shared_ptr<bgf::Board<int>>(std::move(c));
    }
    if (const auto* b = dynamic_cast<const NumericalBoard*>(src.get())) {
        return std::make_shared<NumericalBoard>(*b);
    }
    return nullptr;
}

void GameSession::startNewGame(const GameInfo& info,
                                GameMode mode,
                                const QString& player1Name,
                                const QString& player2Name) {
    m_game = info;
    m_mode = mode;
    m_p1Name = player1Name.trimmed().isEmpty() ? QStringLiteral("Player 1") : player1Name.trimmed();
    m_p2Name = player2Name.trimmed().isEmpty() ? QStringLiteral("Player 2") : player2Name.trimmed();

    m_charEngine.reset();
    m_charBoard.reset();
    m_charPlayers = {};
    m_charUndo.clear();
    m_intEngine.reset();
    m_intBoard.reset();
    m_intPlayers = {};
    m_intUndo.clear();
    m_currentTurn = 0;
    m_playable = true;
    m_isIntGame = (info.id == GameId::Numerical);

    if (m_isIntGame) {
        m_intBoard = std::make_shared<NumericalBoard>();
        m_intPlayers = createIntPlayers(mode, m_p1Name, m_p2Name);
        m_intEngine = std::make_unique<bgf::GameEngine<int>>(m_intBoard, m_intPlayers, nullptr);
        return;
    }

    switch (info.id) {
    case GameId::Classic:
        m_charBoard = std::make_shared<XOBoard>();
        break;
    case GameId::SUS:
        m_charBoard = std::make_shared<SUSBoard>();
        break;
    case GameId::FourInARow:
        m_charBoard = std::make_shared<FourInRowBoard>();
        break;
    case GameId::FiveByFive:
        m_charBoard = std::make_shared<Board5x5>();
        break;
    case GameId::Word:
        m_charBoard = std::make_shared<WordBoard>();
        break;
    case GameId::Misere:
        m_charBoard = std::make_shared<MisereBoard>();
        break;
    case GameId::Diamond:
        m_charBoard = std::make_shared<DiamondBoard>();
        break;
    case GameId::FourByFour:
        m_charBoard = std::make_shared<FourByFourBoard>();
        break;
    case GameId::Pyramid:
        m_charBoard = std::make_shared<PyramidBoard>();
        break;
    case GameId::Obstacles:
        m_charBoard = std::make_shared<ObstaclesBoard>();
        break;
    case GameId::Memory:
        m_charBoard = std::make_shared<MemoryBoard>();
        break;
    case GameId::Numerical:
        break;
    }

    if (!m_charBoard) {
        m_playable = false;
        return;
    }

    m_charPlayers = createCharPlayers(info.id, mode, m_p1Name, m_p2Name);
    m_charEngine = std::make_unique<bgf::GameEngine<char>>(m_charBoard, m_charPlayers, nullptr);
}

bool GameSession::isHumanTurn() const {
    if (!m_playable || isGameOver()) {
        return false;
    }
    if (m_isIntGame) {
        return m_intEngine && m_intEngine->get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }
    return m_charEngine && m_charEngine->get_current_player().get_type() == bgf::PlayerType::HUMAN;
}

bool GameSession::isGameOver() const {
    if (!m_playable) {
        return false;
    }
    if (m_isIntGame) {
        return m_intEngine && m_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS;
    }
    return m_charEngine && m_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS;
}

bgf::GameStatus GameSession::status() const {
    if (m_isIntGame && m_intEngine) {
        return m_intEngine->get_status();
    }
    if (m_charEngine) {
        return m_charEngine->get_status();
    }
    return bgf::GameStatus::IN_PROGRESS;
}

bool GameSession::submitHumanMove(int row, int col, char customChar, int customInt, QPoint origin) {
    if (!isHumanTurn()) {
        return false;
    }

    if (m_isIntGame) {
        if (!m_intEngine || !m_intBoard) return false;
        IntSnapshot snap{cloneIntBoard(m_intBoard), m_currentTurn};
        if (!m_intEngine->submit_move(bgf::Move<int>(row, col, customInt))) {
            return false;
        }
        m_intUndo.push(std::move(snap));
        if (m_intEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
            m_currentTurn = 1 - m_currentTurn;
        }
        return true;
    }

    if (!m_charEngine || !m_charBoard) return false;
    const char sym = m_charEngine->get_current_player().get_symbol();
    CharSnapshot snap{cloneCharBoard(m_game.id, m_charBoard), m_currentTurn};

    bool ok = false;
    if (m_game.id == GameId::FourInARow) {
        const int r = fourInRowLowestEmpty(col);
        if (r < 0) return false;
        ok = m_charEngine->submit_move(bgf::Move<char>(r, col, sym));
    } else if (m_game.id == GameId::FourByFour) {
        if (origin.x() < 0 || origin.y() < 0) return false;
        ok = m_charEngine->submit_move(bgf::Move<char>(row, col, sym, origin.x(), origin.y()));
    } else if (m_game.id == GameId::Word) {
        const char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(customChar)));
        if (ch < 'A' || ch > 'Z') return false;
        ok = m_charEngine->submit_move(bgf::Move<char>(row, col, ch));
    } else if (m_game.id == GameId::SUS && (customChar == 'S' || customChar == 'U')) {
        ok = m_charEngine->submit_move(bgf::Move<char>(row, col, customChar));
    } else {
        ok = m_charEngine->submit_move(bgf::Move<char>(row, col, sym));
    }

    if (!ok) {
        return false;
    }
    m_charUndo.push(std::move(snap));
    if (m_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
        m_currentTurn = 1 - m_currentTurn;
    }
    return true;
}

bool GameSession::stepAiMove() {
    if (!m_playable || isGameOver()) {
        return false;
    }
    if (m_isIntGame) {
        if (!m_intEngine || !m_intBoard) return false;
        IntSnapshot snap{cloneIntBoard(m_intBoard), m_currentTurn};
        if (!m_intEngine->step_ai()) {
            return false;
        }
        m_intUndo.push(std::move(snap));
        if (m_intEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
            m_currentTurn = 1 - m_currentTurn;
        }
        return true;
    }
    if (!m_charEngine || !m_charBoard) return false;
    CharSnapshot snap{cloneCharBoard(m_game.id, m_charBoard), m_currentTurn};
    if (!m_charEngine->step_ai()) {
        return false;
    }
    m_charUndo.push(std::move(snap));
    if (m_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
        m_currentTurn = 1 - m_currentTurn;
    }
    return true;
}

bool GameSession::canUndo() const {
    if (!m_playable || isGameOver()) {
        return false;
    }
    return m_isIntGame ? m_intUndo.can_undo() : m_charUndo.can_undo();
}

bool GameSession::undoLastTurn() {
    if (!canUndo()) {
        return false;
    }

    // In single-player modes against Computer/AI, undo both AI's reply and human's last move together
    // when control is back on the human's turn so control returns cleanly to the human player.
    const int popCount = (m_mode != GameMode::HumanVsHuman && m_currentTurn == 0 &&
                          (m_isIntGame ? m_intUndo.size() >= 2 : m_charUndo.size() >= 2))
                             ? 2
                             : 1;

    if (m_isIntGame) {
        std::optional<IntSnapshot> snap;
        for (int i = 0; i < popCount; ++i) {
            snap = m_intUndo.pop();
        }
        if (!snap || !snap->board) {
            return false;
        }
        m_intBoard = snap->board;
        m_currentTurn = snap->currentTurn;
        const std::array<std::shared_ptr<bgf::Player<int>>, 2> order =
            (m_currentTurn == 0)
                ? std::array<std::shared_ptr<bgf::Player<int>>, 2>{m_intPlayers[0], m_intPlayers[1]}
                : std::array<std::shared_ptr<bgf::Player<int>>, 2>{m_intPlayers[1], m_intPlayers[0]};
        m_intEngine = std::make_unique<bgf::GameEngine<int>>(m_intBoard, order, nullptr);
        return true;
    }

    std::optional<CharSnapshot> snap;
    for (int i = 0; i < popCount; ++i) {
        snap = m_charUndo.pop();
    }
    if (!snap || !snap->board) {
        return false;
    }
    m_charBoard = snap->board;
    m_currentTurn = snap->currentTurn;
    const std::array<std::shared_ptr<bgf::Player<char>>, 2> order =
        (m_currentTurn == 0)
            ? std::array<std::shared_ptr<bgf::Player<char>>, 2>{m_charPlayers[0], m_charPlayers[1]}
            : std::array<std::shared_ptr<bgf::Player<char>>, 2>{m_charPlayers[1], m_charPlayers[0]};
    m_charEngine = std::make_unique<bgf::GameEngine<char>>(m_charBoard, order, nullptr);
    return true;
}

int GameSession::winnerPlayerIndex() const {
    const auto st = status();
    if (!m_playable || st == bgf::GameStatus::IN_PROGRESS || st == bgf::GameStatus::DRAW) {
        return -1;
    }
    if (st == bgf::GameStatus::WIN) {
        return m_currentTurn;
    }
    if (st == bgf::GameStatus::LOSE) {
        return 1 - m_currentTurn;
    }
    return -1;
}

std::vector<std::vector<QString>> GameSession::displayTokens() const {
    if (m_isIntGame && m_intBoard) {
        const auto& m = m_intBoard->get_board_matrix();
        std::vector<std::vector<QString>> out(m.size());
        for (size_t r = 0; r < m.size(); ++r) {
            out[r].resize(m[r].size());
            for (size_t c = 0; c < m[r].size(); ++c) {
                if (m[r][c] > 0) {
                    out[r][c] = QString::number(m[r][c]);
                }
            }
        }
        return out;
    }

    if (!m_charBoard) return {};
    const auto m = isGameOver() ? m_charBoard->get_board_matrix() : m_charBoard->get_display_matrix();
    std::vector<std::vector<QString>> out(m.size());
    for (size_t r = 0; r < m.size(); ++r) {
        out[r].resize(m[r].size());
        for (size_t c = 0; c < m[r].size(); ++c) {
            out[r][c] = charCellToToken(m[r][c]);
        }
    }
    return out;
}

std::vector<std::vector<QString>> GameSession::underlyingTokens() const {
    if (m_isIntGame) {
        return displayTokens();
    }
    if (!m_charBoard) return {};
    const auto& m = m_charBoard->get_board_matrix();
    std::vector<std::vector<QString>> out(m.size());
    for (size_t r = 0; r < m.size(); ++r) {
        out[r].resize(m[r].size());
        for (size_t c = 0; c < m[r].size(); ++c) {
            out[r][c] = charCellToToken(m[r][c]);
        }
    }
    return out;
}

char GameSession::currentPlayerSymbolChar() const {
    if (m_isIntGame && m_intEngine) {
        return (m_intEngine->get_current_player().get_symbol() % 2 != 0) ? '1' : '2';
    }
    if (m_charEngine) {
        return m_charEngine->get_current_player().get_symbol();
    }
    return 'X';
}

int GameSession::fourInRowLowestEmpty(int col) const {
    if (m_game.id != GameId::FourInARow || !m_charBoard) {
        return -1;
    }
    if (const auto* fb = dynamic_cast<const FourInRowBoard*>(m_charBoard.get())) {
        return fb->lowest_row(col);
    }
    return -1;
}

QVector<QPoint> GameSession::validDestinationsFrom(int fromR, int fromC) const {
    QVector<QPoint> out;
    if (m_game.id != GameId::FourByFour || !m_charBoard || !m_charEngine) {
        return out;
    }
    const char sym = m_charEngine->get_current_player().get_symbol();
    const auto& g = m_charBoard->get_board_matrix();
    if (fromR < 0 || fromR >= 4 || fromC < 0 || fromC >= 4 || g[fromR][fromC] != sym) {
        return out;
    }
    static constexpr int dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (const auto& [dr, dc] : dirs) {
        const int nr = fromR + dr;
        const int nc = fromC + dc;
        if (nr >= 0 && nr < 4 && nc >= 0 && nc < 4 && g[nr][nc] == ' ') {
            out.append(QPoint(nr, nc));
        }
    }
    return out;
}

QVector<int> GameSession::availableNumericalChoices() const {
    QVector<int> out;
    if (!m_isIntGame || !m_intBoard || !m_intEngine) {
        return out;
    }
    const bool odd = (m_intEngine->get_current_player().get_symbol() % 2 != 0);
    const auto avail = NumericalBoard::available_numbers(m_intBoard->get_board_matrix(), odd);
    for (int v : avail) {
        out.append(v);
    }
    return out;
}

std::pair<int, int> GameSession::susScores() const {
    if (m_game.id != GameId::SUS || !m_charBoard) {
        return {0, 0};
    }
    if (const auto* sb = dynamic_cast<const SUSBoard*>(m_charBoard.get())) {
        return {sb->get_score('S'), sb->get_score('U')};
    }
    return {0, 0};
}

QString GameSession::hudStatusText() const {
    if (!m_playable) {
        return QStringLiteral("%1  •  Coming Soon").arg(gameModeLabel(m_mode));
    }

    if (isGameOver()) {
        return resultTitle();
    }

    if (m_isIntGame && m_intEngine) {
        const auto& cur = m_intEngine->get_current_player();
        const bool odd = (cur.get_symbol() % 2 != 0);
        return QStringLiteral("%1 (%2)'s Turn")
            .arg(QString::fromStdString(cur.get_name()))
            .arg(odd ? QStringLiteral("Odd") : QStringLiteral("Even"));
    }

    if (!m_charEngine) {
        return {};
    }

    const auto& cur = m_charEngine->get_current_player();
    const QString name = QString::fromStdString(cur.get_name());
    const char sym = cur.get_symbol();

    if (m_game.id == GameId::FiveByFive) {
        if (const auto* b5 = dynamic_cast<const Board5x5*>(m_charBoard.get())) {
            return QStringLiteral("%1 (%2)  •  X: %3 | O: %4")
                .arg(name)
                .arg(QChar(sym))
                .arg(b5->count3_inRow('X'))
                .arg(b5->count3_inRow('O'));
        }
    }

    if (m_game.id == GameId::SUS) {
        const auto [sScore, uScore] = susScores();
        return QStringLiteral("%1 (%2)  •  S: %3 | U: %4")
            .arg(name)
            .arg(QChar(sym))
            .arg(sScore)
            .arg(uScore);
    }

    if (m_game.id == GameId::Word) {
        return QStringLiteral("%1's Turn (Place A–Z)").arg(name);
    }

    return QStringLiteral("%1 (%2)'s Turn").arg(name).arg(QChar(sym));
}

QString GameSession::resultTitle() const {
    if (m_isIntGame && m_intEngine) {
        if (m_intEngine->get_status() == bgf::GameStatus::DRAW) {
            return QStringLiteral("It's a Draw!");
        }
        return QString::fromStdString(m_intEngine->get_status_message());
    }
    if (!m_charEngine) {
        return {};
    }
    if (m_charEngine->get_status() == bgf::GameStatus::DRAW) {
        return QStringLiteral("It's a Draw!");
    }
    return QString::fromStdString(m_charEngine->get_status_message());
}

QString GameSession::resultSubtitle() const {
    if (m_game.id == GameId::FiveByFive) {
        if (const auto* b5 = dynamic_cast<const Board5x5*>(m_charBoard.get())) {
            return QStringLiteral("Final Score — %1 (X): %2   |   %3 (O): %4")
                .arg(m_p1Name)
                .arg(b5->count3_inRow('X'))
                .arg(m_p2Name)
                .arg(b5->count3_inRow('O'));
        }
    }
    if (m_game.id == GameId::SUS) {
        const auto [sScore, uScore] = susScores();
        return QStringLiteral("Final Score — %1 (S): %2   |   %3 (U): %4")
            .arg(m_p1Name)
            .arg(sScore)
            .arg(m_p2Name)
            .arg(uScore);
    }
    if (status() == bgf::GameStatus::DRAW) {
        return QStringLiteral("The match ended in a draw.");
    }
    if (m_game.id == GameId::Misere) {
        return QStringLiteral("A three-in-a-row line triggered the Misère loss rule!");
    }
    return QStringLiteral("Congratulations on a great match!");
}

bool GameSession::shouldPlayVictorySound() const {
    const int winner = winnerPlayerIndex();
    if (winner < 0) {
        return false;
    }
    if (m_mode == GameMode::HumanVsHuman) {
        return true;
    }
    return winner == 0;
}

bool GameSession::shouldPlayLoseSound() const {
    const int winner = winnerPlayerIndex();
    if (winner < 0) {
        return false;
    }
    if (m_mode == GameMode::HumanVsHuman) {
        return false;
    }
    return winner == 1;
}

bool GameSession::shouldPlayDrawSound() const {
    return status() == bgf::GameStatus::DRAW;
}

QVector<QPoint> GameSession::winningCells() const {
    QVector<QPoint> cells;
    const int winner = winnerPlayerIndex();
    if (!m_playable || !isGameOver() || winner < 0) {
        return cells;
    }

    auto appendUnique = [&cells](int r, int c) {
        const QPoint pt(r, c);
        if (!cells.contains(pt)) {
            cells.append(pt);
        }
    };

    if (m_isIntGame && m_intBoard) {
        const auto& m = m_intBoard->get_board_matrix();
        if (m.size() == 3 && m[0].size() == 3) {
            auto check15 = [&](int r0, int c0, int r1, int c1, int r2, int c2) {
                const int a = m[r0][c0], b = m[r1][c1], c = m[r2][c2];
                if (a > 0 && b > 0 && c > 0 && (a + b + c == 15)) {
                    appendUnique(r0, c0);
                    appendUnique(r1, c1);
                    appendUnique(r2, c2);
                }
            };
            for (int i = 0; i < 3; ++i) {
                check15(i, 0, i, 1, i, 2);
                check15(0, i, 1, i, 2, i);
            }
            check15(0, 0, 1, 1, 2, 2);
            check15(0, 2, 1, 1, 2, 0);
        }
        return cells;
    }

    if (!m_charBoard) {
        return cells;
    }
    const auto& g = m_charBoard->get_board_matrix();
    const int R = static_cast<int>(g.size());
    const int C = (R > 0) ? static_cast<int>(g[0].size()) : 0;
    const char winSym = (winner == 0) ? 'X' : 'O';
    const char loseSym = (winner == 0) ? 'O' : 'X';

    auto scanLines = [&](char sym, int len) {
        static constexpr int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                for (const auto& [dr, dc] : dirs) {
                    const int rEnd = r + (len - 1) * dr;
                    const int cEnd = c + (len - 1) * dc;
                    if (rEnd < 0 || rEnd >= R || cEnd < 0 || cEnd >= C) {
                        continue;
                    }
                    bool match = true;
                    for (int k = 0; k < len; ++k) {
                        if (g[r + k * dr][c + k * dc] != sym) {
                            match = false;
                            break;
                        }
                    }
                    if (match) {
                        for (int k = 0; k < len; ++k) {
                            appendUnique(r + k * dr, c + k * dc);
                        }
                    }
                }
            }
        }
    };

    switch (m_game.id) {
    case GameId::Classic:
    case GameId::Memory:
    case GameId::FiveByFive:
    case GameId::FourByFour:
        scanLines(winSym, 3);
        break;
    case GameId::Misere:
        // Highlight the 3-in-a-row line that triggered the Misere loss rule
        scanLines(loseSym, 3);
        break;
    case GameId::FourInARow:
    case GameId::Obstacles:
        scanLines(winSym, 4);
        break;
    case GameId::SUS: {
        if (R == 3 && C == 3) {
            static constexpr int lines[8][3][2] = {
                {{0, 0}, {0, 1}, {0, 2}}, {{1, 0}, {1, 1}, {1, 2}}, {{2, 0}, {2, 1}, {2, 2}},
                {{0, 0}, {1, 0}, {2, 0}}, {{0, 1}, {1, 1}, {2, 1}}, {{0, 2}, {1, 2}, {2, 2}},
                {{0, 0}, {1, 1}, {2, 2}}, {{0, 2}, {1, 1}, {2, 0}}
            };
            for (const auto& l : lines) {
                if (g[l[0][0]][l[0][1]] == 'S' &&
                    g[l[1][0]][l[1][1]] == 'U' &&
                    g[l[2][0]][l[2][1]] == 'S') {
                    appendUnique(l[0][0], l[0][1]);
                    appendUnique(l[1][0], l[1][1]);
                    appendUnique(l[2][0], l[2][1]);
                }
            }
        }
        break;
    }
    case GameId::Word: {
        const auto& dict = sharedWordDict();
        if (R == 3 && C == 3) {
            static constexpr int lines[8][3][2] = {
                {{0, 0}, {0, 1}, {0, 2}}, {{1, 0}, {1, 1}, {1, 2}}, {{2, 0}, {2, 1}, {2, 2}},
                {{0, 0}, {1, 0}, {2, 0}}, {{0, 1}, {1, 1}, {2, 1}}, {{0, 2}, {1, 2}, {2, 2}},
                {{0, 0}, {1, 1}, {2, 2}}, {{2, 0}, {1, 1}, {0, 2}}
            };
            for (const auto& l : lines) {
                const char a = g[l[0][0]][l[0][1]];
                const char b = g[l[1][0]][l[1][1]];
                const char c = g[l[2][0]][l[2][1]];
                if (a != ' ' && b != ' ' && c != ' ') {
                    const std::string word{a, b, c};
                    if (dict.count(word) > 0) {
                        appendUnique(l[0][0], l[0][1]);
                        appendUnique(l[1][0], l[1][1]);
                        appendUnique(l[2][0], l[2][1]);
                    }
                }
            }
        }
        break;
    }
    case GameId::Pyramid: {
        static constexpr int lines[7][3][2] = {
            {{1, 1}, {1, 2}, {1, 3}},
            {{2, 0}, {2, 1}, {2, 2}}, {{2, 1}, {2, 2}, {2, 3}}, {{2, 2}, {2, 3}, {2, 4}},
            {{0, 2}, {1, 2}, {2, 2}},
            {{0, 2}, {1, 1}, {2, 0}}, {{0, 2}, {1, 3}, {2, 4}}
        };
        if (R >= 3 && C >= 5) {
            for (const auto& l : lines) {
                if (g[l[0][0]][l[0][1]] == winSym &&
                    g[l[1][0]][l[1][1]] == winSym &&
                    g[l[2][0]][l[2][1]] == winSym) {
                    appendUnique(l[0][0], l[0][1]);
                    appendUnique(l[1][0], l[1][1]);
                    appendUnique(l[2][0], l[2][1]);
                }
            }
        }
        break;
    }
    case GameId::Diamond: {
        static constexpr int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        auto hasLine = [&](int r, int c, int d, int len) -> bool {
            for (int k = 0; k < len; ++k) {
                const int rr = r + dirs[d][0] * k;
                const int cc = c + dirs[d][1] * k;
                if (rr < 0 || rr >= R || cc < 0 || cc >= C || g[rr][cc] != winSym) {
                    return false;
                }
            }
            return true;
        };
        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                for (int d3 = 0; d3 < 4; ++d3) {
                    if (!hasLine(r, c, d3, 3)) continue;
                    for (int r2 = 0; r2 < R; ++r2) {
                        for (int c2 = 0; c2 < C; ++c2) {
                            for (int d4 = 0; d4 < 4; ++d4) {
                                if (d4 == d3 || !hasLine(r2, c2, d4, 4)) continue;
                                int shared = 0;
                                for (int i = 0; i < 3; ++i) {
                                    for (int j = 0; j < 4; ++j) {
                                        if (r + dirs[d3][0] * i == r2 + dirs[d4][0] * j &&
                                            c + dirs[d3][1] * i == c2 + dirs[d4][1] * j) {
                                            ++shared;
                                        }
                                    }
                                }
                                if (shared <= 1) {
                                    for (int i = 0; i < 3; ++i) {
                                        appendUnique(r + dirs[d3][0] * i, c + dirs[d3][1] * i);
                                    }
                                    for (int j = 0; j < 4; ++j) {
                                        appendUnique(r2 + dirs[d4][0] * j, c2 + dirs[d4][1] * j);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        break;
    }
    case GameId::Numerical:
        break;
    }

    return cells;
}

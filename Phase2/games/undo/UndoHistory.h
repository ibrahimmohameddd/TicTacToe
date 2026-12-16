#pragma once

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace bgf {

/**
 * @brief Lightweight modular snapshot history for undo support across any board game.
 */
template <typename Snapshot>
class UndoHistory {
public:
    void push(Snapshot snap) {
        m_stack.push_back(std::move(snap));
    }

    bool can_undo() const {
        return !m_stack.empty();
    }

    std::size_t size() const {
        return m_stack.size();
    }

    std::optional<Snapshot> pop() {
        if (m_stack.empty()) {
            return std::nullopt;
        }
        Snapshot snap = std::move(m_stack.back());
        m_stack.pop_back();
        return snap;
    }

    void clear() {
        m_stack.clear();
    }

private:
    std::vector<Snapshot> m_stack;
};

} // namespace bgf

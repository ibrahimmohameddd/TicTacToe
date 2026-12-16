#include "ScoreTracker.h"

ScoreTracker& ScoreTracker::instance() {
    static ScoreTracker s_instance;
    return s_instance;
}

ScoreTracker::ScoreTracker(QObject* parent)
    : QObject(parent) {
}

void ScoreTracker::startTracking(const QString& player1Name, const QString& player2Name) {
    const QString p1 = player1Name.trimmed().isEmpty()
                           ? QStringLiteral("Player 1")
                           : player1Name.trimmed();
    const QString p2 = player2Name.trimmed().isEmpty()
                           ? QStringLiteral("Player 2")
                           : player2Name.trimmed();
    m_active = true;
    m_player1Name = p1;
    m_player2Name = p2;
    m_score1 = 0;
    m_score2 = 0;
    emit stateChanged();
}

void ScoreTracker::setActive(bool active) {
    if (m_active != active) {
        m_active = active;
        emit stateChanged();
    }
}

void ScoreTracker::setNames(const QString& player1Name, const QString& player2Name) {
    const QString p1 = player1Name.trimmed().isEmpty()
                           ? QStringLiteral("Player 1")
                           : player1Name.trimmed();
    const QString p2 = player2Name.trimmed().isEmpty()
                           ? QStringLiteral("Player 2")
                           : player2Name.trimmed();
    m_player1Name = p1;
    m_player2Name = p2;
    emit stateChanged();
}

void ScoreTracker::resetScores() {
    m_score1 = 0;
    m_score2 = 0;
    emit stateChanged();
}

void ScoreTracker::stopAndReset() {
    m_active = false;
    m_score1 = 0;
    m_score2 = 0;
    emit stateChanged();
}

void ScoreTracker::recordWin(int winnerPlayerIndex) {
    if (!m_active) {
        return;
    }
    if (winnerPlayerIndex == 0) {
        ++m_score1;
        emit stateChanged();
    } else if (winnerPlayerIndex == 1) {
        ++m_score2;
        emit stateChanged();
    }
}

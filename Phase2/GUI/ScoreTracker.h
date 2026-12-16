#pragma once

#include <QObject>
#include <QString>

class ScoreTracker : public QObject {
    Q_OBJECT
public:
    static ScoreTracker& instance();

    bool isActive() const { return m_active; }
    QString player1Name() const { return m_player1Name; }
    QString player2Name() const { return m_player2Name; }
    int score1() const { return m_score1; }
    int score2() const { return m_score2; }

    void startTracking(const QString& player1Name, const QString& player2Name);
    void setActive(bool active);
    void setNames(const QString& player1Name, const QString& player2Name);
    void resetScores();
    void stopAndReset();
    void recordWin(int winnerPlayerIndex);

signals:
    void stateChanged();

private:
    explicit ScoreTracker(QObject* parent = nullptr);

    bool m_active = true;
    QString m_player1Name = QStringLiteral("Player 1");
    QString m_player2Name = QStringLiteral("Player 2");
    int m_score1 = 0;
    int m_score2 = 0;
};

#ifndef QUIZENGINE_H
#define QUIZENGINE_H

#include <QObject>
#include <QTimer>
#include "quizmodels.h"
#include "databasemanager.h"

class QuizEngine : public QObject {
    Q_OBJECT
public:
    explicit QuizEngine(DatabaseManager *dbManager, QObject *parent = nullptr);

    void startNewQuiz(int categoryId, QuizMode mode, int examDurationSeconds = 600);
    bool resumeSavedQuiz();

    void submitAnswer(int selectedAnswerId);
    void nextQuestion();
    void saveStateOnExit();

    Question currentQuestion() const;
    int currentQuestionIndex() const;
    int totalQuestions() const;
    QuizMode currentMode() const;

signals:
    void questionChanged(const Question &q, int index, int total);
    void answerChecked(bool isCorrect, int correctAnswerId, const QString &explanation);
    void timerTick(int secondsLeft);
    void quizFinished(const QuizResult &result);

private slots:
    void onTimerTimeout();

private:
    DatabaseManager *m_db;
    QTimer *m_timer;

    QVector<Question> m_questions;
    SessionState m_state;

    void finishQuiz();
    QString generateRecommendations() const;
};

#endif

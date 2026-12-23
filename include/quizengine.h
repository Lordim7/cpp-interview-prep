#ifndef QUIZENGINE_H
#define QUIZENGINE_H

#include <QObject>
#include <QTimer>
#include "QuizModels.h"
#include "DatabaseManager.h"

class QuizEngine : public QObject
{
    Q_OBJECT
public:
    explicit QuizEngine(DatabaseManager *dbManager, QObject *parent = nullptr);

    void startNewQuiz(int userId, int categoryId, const QString &categoryName, QuizMode mode, int examDurationSeconds = 600);
    bool resumeSavedQuiz(int userId);

    void submitAnswer(int selectedAnswerId);
    void nextQuestion();
    void prevQuestion();
    void forceFinish();

    Question currentQuestion() const;
    int currentQuestionIndex() const;
    int totalQuestions() const;
    QuizMode currentMode() const;
    int savedAnswerForCurrentQuestion() const;
    int answeredCount() const;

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
    QString m_currentCategoryName;

    void finishQuiz();
    QString generateRecommendations() const;
    void recalculateScore();
};

#endif

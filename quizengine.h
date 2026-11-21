#ifndef QUIZENGINE_H
#define QUIZENGINE_H

#include <QObject>
#include <QTimer>
#include "QuizModels.h"
#include "DatabaseManager.h"

class QuizEngine : public QObject {
    Q_OBJECT
public:
    explicit QuizEngine(DatabaseManager *dbManager, QObject *parent = nullptr);

    // Запуск нового теста или восстановление прерванного
    void startNewQuiz(int categoryId, QuizMode mode, int examDurationSeconds = 600);
    bool resumeSavedQuiz();

    // Обработка ответа пользователя
    void submitAnswer(int selectedAnswerId);
    void nextQuestion();

    // Геттеры текущего состояния
    Question currentQuestion() const;
    int currentQuestionIndex() const;
    int totalQuestions() const;
    QuizMode currentMode() const;

signals:
    // Сигналы для обновления UI в MainWindow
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
    QString generateRecommendations() const; // Анализ ошибок по темам (п. 1.2.3)
};

#endif // QUIZENGINE_H

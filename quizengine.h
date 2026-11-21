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

    // Р—Р°РїСѓСЃРє РЅРѕРІРѕРіРѕ С‚РµСЃС‚Р° РёР»Рё РІРѕСЃСЃС‚Р°РЅРѕРІР»РµРЅРёРµ РїСЂРµСЂРІР°РЅРЅРѕРіРѕ
    void startNewQuiz(int categoryId, QuizMode mode, int examDurationSeconds = 600);
    bool resumeSavedQuiz();

    // РћР±СЂР°Р±РѕС‚РєР° РѕС‚РІРµС‚Р° РїРѕР»СЊР·РѕРІР°С‚РµР»СЏ
    void submitAnswer(int selectedAnswerId);
    void nextQuestion();

    // Р“РµС‚С‚РµСЂС‹ С‚РµРєСѓС‰РµРіРѕ СЃРѕСЃС‚РѕСЏРЅРёСЏ
    Question currentQuestion() const;
    int currentQuestionIndex() const;
    int totalQuestions() const;
    QuizMode currentMode() const;

signals:
    // РЎРёРіРЅР°Р»С‹ РґР»СЏ РѕР±РЅРѕРІР»РµРЅРёСЏ UI РІ MainWindow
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
    QString generateRecommendations() const; // РђРЅР°Р»РёР· РѕС€РёР±РѕРє РїРѕ С‚РµРјР°Рј (Рї. 1.2.3)
};

#endif // QUIZENGINE_H

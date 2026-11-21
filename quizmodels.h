#ifndef QUIZMODELS_H
#define QUIZMODELS_H

#include <QString>
#include <QVector>
#include <QMap>

// Режимы работы по п. 1.1.1 ТЗ
enum class QuizMode {
    Training = 0, // Тренировочный (подсказки, пояснения)
    Exam = 1      // Экзаменационный (таймер, без подсказок)
};

// Вариант ответа
struct AnswerOption {
    int id;
    QString text;
    bool isCorrect;
};

// Вопрос
struct Question {
    int id;
    int categoryId;
    QString categoryName;
    QString text;
    QString codeSnippet;  // Фрагмент кода на C++ (может быть пустым)
    QString explanation;  // Пояснение для тренировочного режима
    int points;           // Вес вопроса в баллах
    QVector<AnswerOption> options;
};

// Запись об ответе пользователя (для разбора ошибок в конце)
struct UserAnswerRecord {
    int questionId;
    int selectedAnswerId;
    bool isCorrect;
};

// Состояние активной сессии для автосохранения (п. 1.1.3 ТЗ)
struct SessionState {
    bool hasActiveSession = false;
    QuizMode mode;
    int categoryId;             // -1 если выбраны "Все темы"
    QVector<int> questionIds;   // Порядок вопросов в текущей попытке
    int currentIndex = 0;
    int currentScore = 0;
    int timeLeftSeconds = 0;
    QVector<UserAnswerRecord> history;
};

// Итоговый отчет (п. 1.2.3 ТЗ)
struct QuizResult {
    int correctCount;
    int totalQuestions;
    int earnedPoints;
    int maxPoints;
    QString recommendations;    // Текст рекомендаций по слабым темам
    QVector<UserAnswerRecord> detailedAnswers;
};

#endif // QUIZMODELS_H

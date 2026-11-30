#ifndef QUIZMODELS_H
#define QUIZMODELS_H

#include <QString>
#include <QVector>
#include <QMap>

enum QuizMode {
    ModeTraining = 0,
    ModeExam = 1
};

struct AnswerOption {
    int id;
    QString text;
    bool isCorrect;

    AnswerOption() : id(0), isCorrect(false) {}
};

struct Question {
    int id;
    int categoryId;
    QString categoryName;
    QString text;
    QString codeSnippet;
    QString explanation;
    int points;
    QVector<AnswerOption> options;

    Question() : id(0), categoryId(0), points(1) {}
};

struct UserAnswerRecord {
    int questionId;
    int selectedAnswerId;
    bool isCorrect;

    UserAnswerRecord() : questionId(0), selectedAnswerId(-1), isCorrect(false) {}
};

struct SessionState {
    bool hasActiveSession;
    QuizMode mode;
    int categoryId;
    QVector<int> questionIds;
    int currentIndex;
    int currentScore;
    int timeLeftSeconds;
    QVector<UserAnswerRecord> history;

    SessionState()
        : hasActiveSession(false), mode(ModeTraining), categoryId(-1),
          currentIndex(0), currentScore(0), timeLeftSeconds(0) {}
};

struct QuizResult {
    int correctCount;
    int totalQuestions;
    int earnedPoints;
    int maxPoints;
    QString recommendations;
    QVector<int> questionIds;
    QVector<UserAnswerRecord> detailedAnswers;

    QuizResult() : correctCount(0), totalQuestions(0), earnedPoints(0), maxPoints(0) {}
};

#endif

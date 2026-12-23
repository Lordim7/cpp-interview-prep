#ifndef QUIZMODELS_H
#define QUIZMODELS_H

#include <QString>
#include <QVector>
#include <QMap>

enum class UserRole {
    Student = 0,
    Teacher = 1
};

struct UserInfo {
    int id = -1;
    QString login;
    QString fullName;
    UserRole role = UserRole::Student;

    bool isValid() const { return id != -1; }
};

enum class QuizMode {
    Training = 0,
    Exam = 1
};

struct AnswerOption {
    int id;
    QString text;
    bool isCorrect;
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
};

struct UserAnswerRecord {
    int questionId;
    int selectedAnswerId;
    bool isCorrect;
};

struct SessionState {
    bool hasActiveSession = false;
    int userId = -1;
    QuizMode mode;
    int categoryId;
    QVector<int> questionIds;
    int currentIndex = 0;
    int currentScore = 0;
    int timeLeftSeconds = 0;
    QVector<UserAnswerRecord> history;
};

struct QuizResult {
    int correctCount;
    int totalQuestions;
    int earnedPoints;
    int maxPoints;
    QString categoryName;
    QString recommendations;
    QVector<UserAnswerRecord> detailedAnswers;
};

struct StatRecord {
    int id;
    QString studentName;
    QString categoryName;
    QString date;
    QuizMode mode;
    int score;
    int maxScore;
    QString recommendations;
};

#endif

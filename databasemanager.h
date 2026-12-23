#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QMap>
#include <QStringList>
#include "QuizModels.h"

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    bool initDatabase(const QString &dbPath = "cpp_quiz.db");

    UserInfo authenticateUser(const QString &login, const QString &password);
    bool addStudent(const QString &login, const QString &password, const QString &fullName);
    QVector<UserInfo> getAllStudents();

    QMap<int, QString> getCategories();
    int getTotalQuestionsCount(int categoryId = -1);
    QVector<Question> getQuestions(int categoryId = -1);
    QVector<Question> getQuestionsByIds(const QVector<int> &ids);

    bool hasSavedSession(int userId);
    SessionState loadSavedSession(int userId);
    bool saveSessionProgress(const SessionState &state);
    void clearSavedSession(int userId);

    bool saveFinalResult(int userId, const QuizResult &result, QuizMode mode);
    QVector<StatRecord> getStatistics(int userId = -1, const QString &dateFrom = "", const QString &dateTo = "");

private:
    QSqlDatabase m_db;
    void createTablesIfNotExist();
    void insertQuestionHelper(int catId, const QString &text, const QString &code,
                              const QString &explanation, int points,
                              const QStringList &options, int correctIndex);
    void seedQuestions();
};

#endif

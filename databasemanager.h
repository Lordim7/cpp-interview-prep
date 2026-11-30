#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QMap>
#include "QuizModels.h"

class DatabaseManager : public QObject {
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();


    bool initDatabase(const QString &dbPath = "cpp_quiz.db");


    QMap<int, QString> getCategories();
    int getTotalQuestionsCount(int categoryId = -1);


    QVector<Question> getQuestions(int categoryId = -1);
    QVector<Question> getQuestionsByIds(const QVector<int> &ids);


    bool hasSavedSession();
    SessionState loadSavedSession();
    bool saveSessionProgress(const SessionState &state);
    void clearSavedSession();

    bool saveFinalResult(const QuizResult &result, QuizMode mode);

private:
    QSqlDatabase m_db;
    void createTablesIfNotExist();
    void seedQuestions();
    void insertQuestionHelper(int catId, const QString &text, const QString &code,
                                 const QString &explanation, int points,
                                 const QStringList &options, int correctIndex);
};

#endif

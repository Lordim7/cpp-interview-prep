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

    // Инициализация БД и создание таблиц при первом запуске
    bool initDatabase(const QString &dbPath = "cpp_quiz.db");

    // Получение списка тем (id -> название: Указатели, ООП, Структуры данных)
    QMap<int, QString> getCategories();
    int getTotalQuestionsCount(int categoryId = -1);

    // Загрузка вопросов для теста
    QVector<Question> getQuestions(int categoryId = -1);
    QVector<Question> getQuestionsByIds(const QVector<int> &ids);

    // --- Механизм надежности (п. 1.1.3 ТЗ) ---
    bool hasSavedSession();
    SessionState loadSavedSession();
    bool saveSessionProgress(const SessionState &state);
    void clearSavedSession();

    // Сохранение финального результата в архив
    bool saveFinalResult(const QuizResult &result, QuizMode mode);

private:
    QSqlDatabase m_db;
    void createTablesIfNotExist();
    void seedQuestions();
};

#endif // DATABASEMANAGER_H

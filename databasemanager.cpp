#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QDebug>

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager() {
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initDatabase(const QString &dbPath) {
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qDebug() << "РћС€РёР±РєР° РѕС‚РєСЂС‹С‚РёСЏ Р‘Р”:" << m_db.lastError().text();
        return false;
    }

    createTablesIfNotExist();
    return true;
}

void DatabaseManager::createTablesIfNotExist() {
    QSqlQuery query;

    // 1. РўРµРјС‹ РІРѕРїСЂРѕСЃРѕРІ
    query.exec("CREATE TABLE IF NOT EXISTS Categories ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "name TEXT NOT NULL)");

    // 2. Р’РѕРїСЂРѕСЃС‹
    query.exec("CREATE TABLE IF NOT EXISTS Questions ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "category_id INTEGER, "
               "text TEXT NOT NULL, "
               "code TEXT, "
               "explanation TEXT, "
               "points INTEGER DEFAULT 1, "
               "FOREIGN KEY(category_id) REFERENCES Categories(id))");

    // 3. Р’Р°СЂРёР°РЅС‚С‹ РѕС‚РІРµС‚РѕРІ
    query.exec("CREATE TABLE IF NOT EXISTS Answers ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "question_id INTEGER, "
               "text TEXT NOT NULL, "
               "is_correct INTEGER DEFAULT 0, "
               "FOREIGN KEY(question_id) REFERENCES Questions(id))");

    // 4. РђРєС‚РёРІРЅР°СЏ СЃРµСЃСЃРёСЏ РґР»СЏ Р°РІС‚РѕСЃРѕС…СЂР°РЅРµРЅРёСЏ (Рї. 1.1.3 РўР—)
    query.exec("CREATE TABLE IF NOT EXISTS ActiveSession ("
               "id INTEGER PRIMARY KEY CHECK (id = 1), "
               "mode INTEGER, "
               "category_id INTEGER, "
               "question_ids_json TEXT, "
               "current_index INTEGER, "
               "current_score INTEGER, "
               "time_left INTEGER, "
               "history_json TEXT)");

    // 5. РСЃС‚РѕСЂРёСЏ Р·Р°РІРµСЂС€РµРЅРЅС‹С… С‚РµСЃС‚РѕРІ
    query.exec("CREATE TABLE IF NOT EXISTS History ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "date TEXT, "
               "mode INTEGER, "
               "score INTEGER, "
               "max_score INTEGER, "
               "recommendations TEXT)");

    // РќР°РїРѕР»РЅСЏРµРј С‚РµСЃС‚РѕРІС‹РјРё РґР°РЅРЅС‹РјРё РїРѕ РўР—, РµСЃР»Рё С‚Р°Р±Р»РёС†Р° РєР°С‚РµРіРѕСЂРёР№ РїСѓСЃС‚Р°
    query.exec("SELECT COUNT(*) FROM Categories");
    if (query.next() && query.value(0).toInt() == 0) {
        seedQuestions();
    }
}

QMap<int, QString> DatabaseManager::getCategories() {
    QMap<int, QString> map;
    QSqlQuery query("SELECT id, name FROM Categories ORDER BY id");
    while (query.next()) {
        map.insert(query.value(0).toInt(), query.value(1).toString());
    }
    return map;
}

int DatabaseManager::getTotalQuestionsCount(int categoryId) {
    QSqlQuery query;
    if (categoryId == -1) {
        query.prepare("SELECT COUNT(*) FROM Questions");
    } else {
        query.prepare("SELECT COUNT(*) FROM Questions WHERE category_id = :catId");
        query.bindValue(":catId", categoryId);
    }
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

QVector<Question> DatabaseManager::getQuestions(int categoryId) {
    QVector<Question> list;
    QSqlQuery query;

    QString sql = "SELECT q.id, q.category_id, c.name, q.text, q.code, q.explanation, q.points "
                  "FROM Questions q JOIN Categories c ON q.category_id = c.id ";
    if (categoryId != -1) {
        sql += "WHERE q.category_id = :catId ";
    }
    sql += "ORDER BY RANDOM()"; // РџРµСЂРµРјРµС€РёРІР°РµРј РІРѕРїСЂРѕСЃС‹ РїСЂРё СЃС‚Р°СЂС‚Рµ РЅРѕРІРѕРіРѕ С‚РµСЃС‚Р°

    query.prepare(sql);
    if (categoryId != -1) {
        query.bindValue(":catId", categoryId);
    }

    if (query.exec()) {
        while (query.next()) {
            Question q;
            q.id = query.value(0).toInt();
            q.categoryId = query.value(1).toInt();
            q.categoryName = query.value(2).toString();
            q.text = query.value(3).toString();
            q.codeSnippet = query.value(4).toString();
            q.explanation = query.value(5).toString();
            q.points = query.value(6).toInt();

            // РџРѕРґРіСЂСѓР¶Р°РµРј РІР°СЂРёР°РЅС‚С‹ РѕС‚РІРµС‚РѕРІ
            QSqlQuery ansQuery;
            ansQuery.prepare("SELECT id, text, is_correct FROM Answers WHERE question_id = :qId");
            ansQuery.bindValue(":qId", q.id);
            if (ansQuery.exec()) {
                while (ansQuery.next()) {
                    AnswerOption opt;
                    opt.id = ansQuery.value(0).toInt();
                    opt.text = ansQuery.value(1).toString();
                    opt.isCorrect = (ansQuery.value(2).toInt() == 1);
                    q.options.append(opt);
                }
            }
            list.append(q);
        }
    }
    return list;
}

QVector<Question> DatabaseManager::getQuestionsByIds(const QVector<int> &ids) {
    QVector<Question> all = getQuestions(-1);
    QVector<Question> ordered;
    // Р’РѕСЃСЃС‚Р°РЅР°РІР»РёРІР°РµРј СЃС‚СЂРѕРіРёР№ РїРѕСЂСЏРґРѕРє РІРѕРїСЂРѕСЃРѕРІ РёР· СЃРѕС…СЂР°РЅРµРЅРЅРѕР№ СЃРµСЃСЃРёРё
    for (int id : ids) {
        for (const Question &q : all) {
            if (q.id == id) {
                ordered.append(q);
                break;
            }
        }
    }
    return ordered;
}

bool DatabaseManager::hasSavedSession() {
    QSqlQuery query("SELECT COUNT(*) FROM ActiveSession WHERE id = 1");
    return (query.exec() && query.next() && query.value(0).toInt() > 0);
}

bool DatabaseManager::saveSessionProgress(const SessionState &state) {
    // РЎРµСЂРёР°Р»РёР·СѓРµРј СЃРїРёСЃРѕРє ID РІРѕРїСЂРѕСЃРѕРІ РІ JSON
    QJsonArray qIdsArray;
    for (int id : state.questionIds) {
        qIdsArray.append(id);
    }

    // РЎРµСЂРёР°Р»РёР·СѓРµРј РёСЃС‚РѕСЂРёСЋ РѕС‚РІРµС‚РѕРІ РІ JSON
    QJsonArray histArray;
    for (const UserAnswerRecord &rec : state.history) {
        QJsonObject obj;
        obj["qId"] = rec.questionId;
        obj["aId"] = rec.selectedAnswerId;
        obj["ok"] = rec.isCorrect;
        histArray.append(obj);
    }

    QSqlQuery query;
    query.prepare("INSERT OR REPLACE INTO ActiveSession "
                  "(id, mode, category_id, question_ids_json, current_index, current_score, time_left, history_json) "
                  "VALUES (1, :mode, :catId, :qIds, :idx, :score, :time, :hist)");

    query.bindValue(":mode", static_cast<int>(state.mode));
    query.bindValue(":catId", state.categoryId);
    query.bindValue(":qIds", QString(QJsonDocument(qIdsArray).toJson(QJsonDocument::Compact)));
    query.bindValue(":idx", state.currentIndex);
    query.bindValue(":score", state.currentScore);
    query.bindValue(":time", state.timeLeftSeconds);
    query.bindValue(":hist", QString(QJsonDocument(histArray).toJson(QJsonDocument::Compact)));

    return query.exec();
}

SessionState DatabaseManager::loadSavedSession() {
    SessionState state;
    QSqlQuery query("SELECT mode, category_id, question_ids_json, current_index, current_score, time_left, history_json "
                    "FROM ActiveSession WHERE id = 1");

    if (query.exec() && query.next()) {
        state.hasActiveSession = true;
        state.mode = static_cast<QuizMode>(query.value(0).toInt());
        state.categoryId = query.value(1).toInt();

        QJsonArray qIdsArray = QJsonDocument::fromJson(query.value(2).toString().toUtf8()).array();
        for (const QJsonValue &val : qIdsArray) {
            state.questionIds.append(val.toInt());
        }
        state.currentIndex = query.value(3).toInt();
        state.currentScore = query.value(4).toInt();
        state.timeLeftSeconds = query.value(5).toInt();
        QJsonArray histArray = QJsonDocument::fromJson(query.value(6).toString().toUtf8()).array();
        for (const QJsonValue &val : histArray) {
        QJsonObject obj = val.toObject();
        UserAnswerRecord rec;
        rec.questionId = obj["qId"].toInt();
        rec.selectedAnswerId = obj["aId"].toInt();
        rec.isCorrect = obj["ok"].toBool();
        state.history.append(rec);
        }
        }
        return state;
        }
        void DatabaseManager::clearSavedSession() {
        QSqlQuery query("DELETE FROM ActiveSession WHERE id = 1");
        query.exec();
        }
        bool DatabaseManager::saveFinalResult(const QuizResult &result, QuizMode mode) {
        QSqlQuery query;
        query.prepare("INSERT INTO History (date, mode, score, max_score, recommendations) "
        "VALUES (:date, :mode, :score, :maxScore, :rec)");
        query.bindValue(":date", QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm"));
        query.bindValue(":mode", static_cast<int>(mode));
        query.bindValue(":score", result.earnedPoints);
        query.bindValue(":maxScore", result.maxPoints);
        query.bindValue(":rec", result.recommendations);
        return query.exec();
}
        void DatabaseManager::seedQuestions() {
            QSqlQuery query;

            // 4 темы строго по ТЗ
            query.exec("INSERT INTO Categories (id, name) VALUES (1, 'Указатели и ссылки')");
            query.exec("INSERT INTO Categories (id, name) VALUES (2, 'ООП (4 свойства)')");
            query.exec("INSERT INTO Categories (id, name) VALUES (3, 'Структуры данных и STL')");
            query.exec("INSERT INTO Categories (id, name) VALUES (4, 'Управление памятью и C++11')");

            // Вспомогательная лямбда-функция для удобного добавления вопросов
            auto addQuestion = [&](int catId, const QString &text, const QString &code,
                                   const QString &explanation, int points,
                                   const QStringList &options, int correctIndex) {
                QSqlQuery q;
                q.prepare("INSERT INTO Questions (category_id, text, code, explanation, points) "
                          "VALUES (:cat, :txt, :code, :exp, :pts)");
                q.bindValue(":cat", catId);
                q.bindValue(":txt", text);
                q.bindValue(":code", code);
                q.bindValue(":exp", explanation);
                q.bindValue(":pts", points);
                q.exec();

                int qId = q.lastInsertId().toInt();
                for (int i = 0; i < options.size(); ++i) {
                    QSqlQuery aq;
                    aq.prepare("INSERT INTO Answers (question_id, text, is_correct) VALUES (:qid, :txt, :corr)");
                    aq.bindValue(":qid", qId);
                    aq.bindValue(":txt", options[i]);
                    aq.bindValue(":corr", (i == correctIndex) ? 1 : 0);
                    aq.exec();
                }
            };

            // ==========================================
            // ТЕМА 1: УКАЗАТЕЛИ И ССЫЛКИ
            // ==========================================
            addQuestion(1,
                "Что произойдет при выполнении данного кода?",
                "int* ptr = nullptr;\n*ptr = 10;",
                "Разыменование нулевого указателя (nullptr) приводит к неопределенному поведению (UB) и аварийному завершению программы (Segmentation Fault).",
                2,
                {"Переменной присвоится значение 10", "Неопределенное поведение / сбой программы", "Ошибка компиляции"},
                1);

            addQuestion(1,
                "В чем главное отличие ссылки (reference) от указателя (pointer) в C++?",
                "",
                "Ссылка должна быть инициализирована при объявлении, не может быть равна nullptr и не может быть переназначена на другой объект после инициализации.",
                1,
                {"Ссылка занимает больше памяти, чем указатель", "Ссылку нельзя переназначить на другой объект и она не может быть пустой", "Указатели работают только с примитивными типами"},
                1);

            addQuestion(1,
                "Что выведет данный код на экран?",
                "int arr[] = {10, 20, 30, 40};\nint* p = arr;\nstd::cout << *(p + 2);",
                "Арифметика указателей сдвигает адрес на 2 элемента типа int вперед от начала массива (arr[0] -> arr[2]), что равно 30.",
                1,
                {"12", "20", "30", "Адрес третьего элемента"},
                2);

            addQuestion(1,
                "Что означает ключевое слово const в объявлении: const int* ptr;",
                "int a = 5;\nconst int* ptr = &a;",
                "Это указатель на константное значение: через ptr нельзя изменить значение переменной a (*ptr = 10 запрещено), но сам указатель можно перенаправить на другую переменную.",
                2,
                {"Нельзя изменять значение по указателю, но можно менять сам адрес в указателе", "Нельзя менять адрес в указателе, но можно менять значение", "Полностью неизменяемый указатель и значение"},
                0);

            // ==========================================
            // ТЕМА 2: ООП (4 СВОЙСТВА)
            // ==========================================
            addQuestion(2,
                "Какое свойство ООП позволяет скрыть внутреннюю реализацию класса и защитить данные через модификаторы private/protected?",
                "",
                "Инкапсуляция объединяет данные и методы работы с ними в одном классе, скрывая детали реализации от внешнего доступа.",
                1,
                {"Полиморфизм", "Наследование", "Инкапсуляция", "Абстракция"},
                2);

            addQuestion(2,
                "Какое ключевое слово необходимо для реализации динамического полиморфизма в C++?",
                "class Base {\npublic:\n    ??? void show();\n};",
                "Ключевое слово virtual создает таблицу виртуальных функций (vtable) и позволяет вызывать переопределенный метод наследника через указатель на базовый класс.",
                1,
                {"static", "virtual", "friend", "explicit"},
                1);

            addQuestion(2,
                "Зачем в базовом полиморфном классе деструктор обязательно объявляют виртуальным?",
                "Base* obj = new Derived();\ndelete obj;",
                "Если деструктор базового класса не виртуальный, при удалении объекта наследника через указатель на базовый класс вызовется только деструктор Base, что приведет к утечке ресурсов Derived.",
                2,
                {"Чтобы запретить создание объектов базового класса", "Чтобы корректно вызвался деструктор класса-наследника и не было утечки памяти", "Для ускорения работы оператора delete"},
                1);

            addQuestion(2,
                "Что такое чисто виртуальная функция (pure virtual function) в C++?",
                "virtual void draw() = 0;",
                "Чисто виртуальная функция не имеет реализации в базовом классе и делает класс абстрактным — создать его экземпляр напрямую нельзя, наследники обязаны её переопределить.",
                2,
                {"Функция, которая ничего не возвращает", "Функция, делающая класс абстрактным и требующая переопределения в наследниках", "Функция, вызываемая только при компиляции"},
                1);

            // ==========================================
            // ТЕМА 3: СТРУКТУРЫ ДАННЫХ И STL
            // ==========================================
            addQuestion(3,
                "Какова средняя временная сложность поиска элемента по ключу в std::unordered_map?",
                "",
                "std::unordered_map реализован на базе хэш-таблицы, поэтому в среднем поиск выполняется за константное время O(1).",
                1,
                {"O(1)", "O(log N)", "O(N)", "O(N log N)"},
                0);

            addQuestion(3,
                "Какая структура данных лежит в основе контейнера std::map в стандартной библиотеке C++?",
                "",
                "std::map хранит элементы в отсортированном виде и обычно реализован как сбалансированное красно-черное дерево (поиск за O(log N)).",
                1,
                {"Хэш-таблица", "Динамический массив", "Красно-черное дерево поиска", "Двусвязный список"},
                2);

            addQuestion(3,
                "В чем основное преимущество std::list перед std::vector?",
                "",
                "std::list — это двусвязный список: вставка и удаление элементов в середине контейнера происходят за O(1) без сдвига остальных элементов и инвалидации итераторов.",
                1,
                {"Быстрый доступ к элементу по индексу за O(1)", "Меньший расход памяти на каждый элемент", "Быстрая вставка и удаление в середине за O(1) без сдвига элементов"},
                2);

            addQuestion(3,
                "Что произойдет с итераторами std::vector при добавлении элемента (push_back), если size() достиг capacity()?",
                "std::vector<int> v = {1, 2};\nauto it = v.begin();\nv.push_back(3);",
                "Произойдет реаллокация: вектор выделит новый блок памяти большего размера, скопирует туда элементы и освободит старую память. Все старые итераторы и ссылки станут невалидными.",
                2,
                {"Итераторы останутся валидными", "Произойдет перевыделение памяти и все существующие итераторы станут невалидными", "Программа выбросит исключение std::out_of_range"},
                1);

            // ==========================================
            // ТЕМА 4: УПРАВЛЕНИЕ ПАМЯТЬЮ И C++11
            // ==========================================
            addQuestion(4,
                "Какой умный указатель из C++11 обеспечивает единоличное владение ресурсом и не может быть скопирован?",
                "",
                "std::unique_ptr гарантирует, что объектом владеет только один указатель. Копирование запрещено, доступно только перемещение через std::move.",
                1,
                {"std::shared_ptr", "std::weak_ptr", "std::unique_ptr", "std::auto_ptr"},
                2);

            addQuestion(4,
                "Для решения какой проблемы используется умный указатель std::weak_ptr?",
                "",
                "std::weak_ptr ссылается на объект под управлением shared_ptr, не увеличивая счетчик ссылок, что разрывает циклические зависимости и предотвращает утечку памяти.",
                2,
                {"Для ускорения копирования объектов", "Для разрыва циклических ссылок между std::shared_ptr", "Для работы с массивами в стиле C"},
                1);

            addQuestion(4,
                "В чем суть идиомы RAII (Resource Acquisition Is Initialization) в C++?",
                "",
                "Захват ресурса (память, файл, мьютекс) происходит в конструкторе объекта, а автоматическое освобождение — в его деструкторе при выходе из области видимости.",
                2,
                {"Ручной вызов delete для каждого new", "Привязка времени жизни ресурса к времени жизни объекта (захват в конструкторе, очистка в деструкторе)", "Использование сборщика мусора в фоновом потоке"},
                1);

            addQuestion(4,
                "Что произойдет, если память была выделена через new[], а освобождена через обычный delete (без скобок)?",
                "int* arr = new int[100];\ndelete arr;",
                "Вызов delete вместо delete[] для массива приводит к неопределенному поведению (UB) — деструкторы элементов массива (кроме первого) не вызовутся и память освободится некорректно.",
                2,
                {"Память освободится корректно", "Неопределенное поведение (UB) и утечка ресурсов элементов", "Компилятор сам заменит delete на delete[]"},
                1);
        }

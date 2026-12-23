#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QDebug>

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initDatabase(const QString &dbPath)
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qDebug() << "Ошибка открытия БД:" << m_db.lastError().text();
        return false;
    }

    createTablesIfNotExist();
    return true;
}

void DatabaseManager::createTablesIfNotExist()
{
    QSqlQuery query;

    query.exec("CREATE TABLE IF NOT EXISTS Users ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "login TEXT UNIQUE NOT NULL, "
               "password TEXT NOT NULL, "
               "full_name TEXT NOT NULL, "
               "role INTEGER NOT NULL DEFAULT 0)");

    query.exec("CREATE TABLE IF NOT EXISTS Categories ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "name TEXT NOT NULL)");

    query.exec("CREATE TABLE IF NOT EXISTS Questions ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "category_id INTEGER, "
               "text TEXT NOT NULL, "
               "code TEXT, "
               "explanation TEXT, "
               "points INTEGER DEFAULT 1, "
               "FOREIGN KEY(category_id) REFERENCES Categories(id))");

    query.exec("CREATE TABLE IF NOT EXISTS Answers ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "question_id INTEGER, "
               "text TEXT NOT NULL, "
               "is_correct INTEGER DEFAULT 0, "
               "FOREIGN KEY(question_id) REFERENCES Questions(id))");

    query.exec("CREATE TABLE IF NOT EXISTS ActiveSession ("
               "user_id INTEGER PRIMARY KEY, "
               "mode INTEGER, "
               "category_id INTEGER, "
               "question_ids_json TEXT, "
               "current_index INTEGER, "
               "current_score INTEGER, "
               "time_left INTEGER, "
               "history_json TEXT, "
               "FOREIGN KEY(user_id) REFERENCES Users(id))");

    query.exec("CREATE TABLE IF NOT EXISTS History ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "user_id INTEGER, "
               "category_name TEXT, "
               "date TEXT, "
               "mode INTEGER, "
               "score INTEGER, "
               "max_score INTEGER, "
               "recommendations TEXT, "
               "FOREIGN KEY(user_id) REFERENCES Users(id))");

    query.exec("SELECT COUNT(*) FROM Users");
    if (query.next() && query.value(0).toInt() == 0) {
        query.exec("INSERT INTO Users (login, password, full_name, role) "
                   "VALUES ('teacher', '1234', 'Преподаватель С++', 1)");
        query.exec("INSERT INTO Users (login, password, full_name, role) "
                   "VALUES ('student1', '1111', 'Иванов Иван', 0)");
    }

    query.exec("SELECT COUNT(*) FROM Categories");
    if (query.next() && query.value(0).toInt() == 0) {
        seedQuestions();
    }
}

UserInfo DatabaseManager::authenticateUser(const QString &login, const QString &password)
{
    UserInfo user;
    QSqlQuery query;
    query.prepare("SELECT id, login, full_name, role FROM Users WHERE login = :login AND password = :pass");
    query.bindValue(":login", login.trimmed());
    query.bindValue(":pass", password);

    if (query.exec() && query.next()) {
        user.id = query.value(0).toInt();
        user.login = query.value(1).toString();
        user.fullName = query.value(2).toString();
        user.role = static_cast<UserRole>(query.value(3).toInt());
    }
    return user;
}

bool DatabaseManager::addStudent(const QString &login, const QString &password, const QString &fullName)
{
    if (login.trimmed().isEmpty() || password.isEmpty() || fullName.trimmed().isEmpty()) {
        return false;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO Users (login, password, full_name, role) "
                  "VALUES (:login, :pass, :name, 0)");
    query.bindValue(":login", login.trimmed());
    query.bindValue(":pass", password);
    query.bindValue(":name", fullName.trimmed());

    return query.exec();
}

QVector<UserInfo> DatabaseManager::getAllStudents()
{
    QVector<UserInfo> students;
    QSqlQuery query("SELECT id, login, full_name, role FROM Users WHERE role = 0 ORDER BY full_name");
    while (query.next()) {
        UserInfo u;
        u.id = query.value(0).toInt();
        u.login = query.value(1).toString();
        u.fullName = query.value(2).toString();
        u.role = UserRole::Student;
        students.append(u);
    }
    return students;
}

QMap<int, QString> DatabaseManager::getCategories()
{
    QMap<int, QString> map;
    QSqlQuery query("SELECT id, name FROM Categories ORDER BY id");
    while (query.next()) {
        map.insert(query.value(0).toInt(), query.value(1).toString());
    }
    return map;
}

int DatabaseManager::getTotalQuestionsCount(int categoryId)
{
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

QVector<Question> DatabaseManager::getQuestions(int categoryId)
{
    QVector<Question> list;
    QSqlQuery query;
    QString sql = "SELECT q.id, q.category_id, c.name, q.text, q.code, q.explanation, q.points "
                  "FROM Questions q JOIN Categories c ON q.category_id = c.id ";
    if (categoryId != -1) {
        sql += "WHERE q.category_id = :catId ";
    }
    sql += "ORDER BY RANDOM()";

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

QVector<Question> DatabaseManager::getQuestionsByIds(const QVector<int> &ids)
{
    QVector<Question> all = getQuestions(-1);
    QVector<Question> ordered;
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

bool DatabaseManager::hasSavedSession(int userId)
{
    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM ActiveSession WHERE user_id = :uid");
    query.bindValue(":uid", userId);
    return (query.exec() && query.next() && query.value(0).toInt() > 0);
}

bool DatabaseManager::saveSessionProgress(const SessionState &state)
{
    QJsonArray qIdsArray;
    for (int id : state.questionIds) {
        qIdsArray.append(id);
    }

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
                  "(user_id, mode, category_id, question_ids_json, current_index, current_score, time_left, history_json) "
                  "VALUES (:uid, :mode, :catId, :qIds, :idx, :score, :time, :hist)");
    query.bindValue(":uid", state.userId);
    query.bindValue(":mode", static_cast<int>(state.mode));
    query.bindValue(":catId", state.categoryId);
    query.bindValue(":qIds", QString(QJsonDocument(qIdsArray).toJson(QJsonDocument::Compact)));
    query.bindValue(":idx", state.currentIndex);
    query.bindValue(":score", state.currentScore);
    query.bindValue(":time", state.timeLeftSeconds);
    query.bindValue(":hist", QString(QJsonDocument(histArray).toJson(QJsonDocument::Compact)));

    return query.exec();
}

SessionState DatabaseManager::loadSavedSession(int userId)
{
    SessionState state;
    QSqlQuery query;
    query.prepare("SELECT mode, category_id, question_ids_json, current_index, current_score, time_left, history_json "
                  "FROM ActiveSession WHERE user_id = :uid");
    query.bindValue(":uid", userId);

    if (query.exec() && query.next()) {
        state.hasActiveSession = true;
        state.userId = userId;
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

void DatabaseManager::clearSavedSession(int userId)
{
    QSqlQuery query;
    query.prepare("DELETE FROM ActiveSession WHERE user_id = :uid");
    query.bindValue(":uid", userId);
    query.exec();
}

bool DatabaseManager::saveFinalResult(int userId, const QuizResult &result, QuizMode mode)
{
    QSqlQuery query;
    query.prepare("INSERT INTO History (user_id, category_name, date, mode, score, max_score, recommendations) "
                  "VALUES (:uid, :catName, :date, :mode, :score, :maxScore, :rec)");
    query.bindValue(":uid", userId);
    query.bindValue(":catName", result.categoryName);
    query.bindValue(":date", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"));
    query.bindValue(":mode", static_cast<int>(mode));
    query.bindValue(":score", result.earnedPoints);
    query.bindValue(":maxScore", result.maxPoints);
    query.bindValue(":rec", result.recommendations);

    return query.exec();
}

QVector<StatRecord> DatabaseManager::getStatistics(int userId, const QString &dateFrom, const QString &dateTo)
{
    QVector<StatRecord> records;
    QString sql = "SELECT h.id, u.full_name, h.category_name, h.date, h.mode, h.score, h.max_score, h.recommendations "
                  "FROM History h JOIN Users u ON h.user_id = u.id WHERE 1=1 ";

    if (userId != -1) {
        sql += "AND h.user_id = :uid ";
    }
    if (!dateFrom.isEmpty()) {
        sql += "AND substr(h.date, 1, 10) >= :dateFrom ";
    }
    if (!dateTo.isEmpty()) {
        sql += "AND substr(h.date, 1, 10) <= :dateTo ";
    }
    sql += "ORDER BY h.date DESC";

    QSqlQuery query;
    query.prepare(sql);
    if (userId != -1) query.bindValue(":uid", userId);
    if (!dateFrom.isEmpty()) query.bindValue(":dateFrom", dateFrom);
    if (!dateTo.isEmpty()) query.bindValue(":dateTo", dateTo);

    if (query.exec()) {
        while (query.next()) {
            StatRecord rec;
            rec.id = query.value(0).toInt();
            rec.studentName = query.value(1).toString();
            rec.categoryName = query.value(2).toString();
            rec.date = query.value(3).toString();
            rec.mode = static_cast<QuizMode>(query.value(4).toInt());
            rec.score = query.value(5).toInt();
            rec.maxScore = query.value(6).toInt();
            rec.recommendations = query.value(7).toString();
            records.append(rec);
        }
    }
    return records;
}

void DatabaseManager::insertQuestionHelper(int catId, const QString &text, const QString &code,
                                           const QString &explanation, int points,
                                           const QStringList &options, int correctIndex)
{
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
}

void DatabaseManager::seedQuestions()
{
    QSqlQuery query;
    query.exec("INSERT INTO Categories (id, name) VALUES (1, 'Указатели и ссылки')");
    query.exec("INSERT INTO Categories (id, name) VALUES (2, 'ООП (4 свойства)')");
    query.exec("INSERT INTO Categories (id, name) VALUES (3, 'Структуры данных и STL')");
    query.exec("INSERT INTO Categories (id, name) VALUES (4, 'Управление памятью и C++11')");

    insertQuestionHelper(1,
        "Что произойдет при выполнении данного кода?",
        "int* ptr = nullptr;\n*ptr = 10;",
        "Разыменование нулевого указателя приводит к неопределенному поведению (UB) и аварийному завершению программы (Segmentation Fault).",
        2,
        QStringList() << "Переменной присвоится значение 10" << "Неопределенное поведение / сбой программы" << "Ошибка компиляции",
        1);

    insertQuestionHelper(1,
        "В чем главное отличие ссылки (reference) от указателя (pointer) в C++?",
        "",
        "Ссылка должна быть инициализирована при объявлении, не может быть равна NULL и не может быть переназначена на другой объект.",
        1,
        QStringList() << "Ссылка занимает больше памяти, чем указатель" << "Ссылку нельзя переназначить на другой объект и она не может быть пустой" << "Указатели работают только с примитивными типами",
        1);

    insertQuestionHelper(1,
        "Что выведет данный код на экран?",
        "int arr[] = {10, 20, 30, 40};\nint* p = arr;\nstd::cout << *(p + 2);",
        "Арифметика указателей сдвигает адрес на 2 элемента типа int вперед от начала массива, что равно 30.",
        1,
        QStringList() << "12" << "20" << "30" << "Адрес третьего элемента",
        2);

    insertQuestionHelper(1,
        "Что означает ключевое слово const в объявлении: const int* ptr;",
        "int a = 5;\nconst int* ptr = &a;",
        "Это указатель на константное значение: через ptr нельзя изменить значение переменной a, но сам указатель можно перенаправить.",
        2,
        QStringList() << "Нельзя изменять значение по указателю, но можно менять сам адрес в указателе" << "Нельзя менять адрес в указателе, но можно менять значение" << "Полностью неизменяемый указатель и значение",
        0);

    insertQuestionHelper(1,
        "Что означает объявление: int* const ptr = &a;",
        "int a = 5, b = 10;\nint* const ptr = &a;",
        "Это константный указатель: сам адрес в ptr изменять нельзя (ptr = &b вызовет ошибку компиляции), но значение по адресу менять можно (*ptr = 20 разрешено).",
        2,
        QStringList() << "Нельзя изменять значение переменной a через ptr" << "Нельзя перенаправить ptr на другой адрес, но можно менять значение *ptr" << "Указатель можно не инициализировать при объявлении",
        1);

    insertQuestionHelper(1,
        "Что такое «висячий указатель» (dangling pointer)?",
        "int* ptr = new int(42);\ndelete ptr;",
        "Висячий указатель ссылается на область памяти, которая уже была освобождена. Обращение к нему приводит к неопределенному поведению (UB).",
        1,
        QStringList() << "Указатель, инициализированный значением NULL" << "Указатель на уже освобожденную область памяти" << "Указатель на функцию без параметров",
        1);

    insertQuestionHelper(1,
        "Какой размер (sizeof) имеет указатель на char (char*) и указатель на double (double*) на 64-битной платформе?",
        "std::cout << sizeof(char*) << \" \" << sizeof(double*);",
        "Размер указателя зависит от архитектуры (разрядности шины адреса), а не от типа данных, на который он указывает. На 64-битной системе оба занимают 8 байт.",
        1,
        QStringList() << "1 и 8 байт" << "4 и 8 байт" << "Оба по 8 байт" << "Зависит от компилятора и оптимизации",
        2);

    insertQuestionHelper(1,
        "Что произойдет при попытке вернуть из функции ссылку на локальную переменную?",
        "int& getRef() {\n    int x = 10;\n    return x;\n}",
        "Локальная переменная x уничтожается при выходе из функции. Возвращаемая ссылка станет «висячей» (dangling reference), что приведет к UB.",
        2,
        QStringList() << "Все сработает корректно, вернется 10" << "Переменная x автоматически продлит время жизни" << "Неопределенное поведение (ссылка на уничтоженный объект в стеке)",
        2);

    insertQuestionHelper(1,
        "Можно ли создать массив ссылок в C++ (например, int& arr[5])?",
        "",
        "В C++ ссылки не являются полноценными объектами и не занимают гарантированного места в памяти, поэтому массивы ссылок, указатели на ссылки и ссылки на ссылки запрещены стандартом.",
        2,
        QStringList() << "Да, если сразу инициализировать все элементы" << "Нет, массивы ссылок запрещены стандартом C++" << "Да, но только внутри классов",
        1);

    insertQuestionHelper(1,
        "Для чего используется указатель типа void*?",
        "int a = 10;\nvoid* ptr = &a;",
        "void* — это нетипизированный указатель, способный хранить адрес объекта любого типа. Перед разыменованием его обязательно нужно привести к конкретному типу.",
        1,
        QStringList() << "Для хранения адреса любого типа данных без информации о самом типе" << "Для создания функций, которые ничего не возвращают" << "Для автоматического удаления объектов",
        0);

    insertQuestionHelper(2,
        "Какое свойство ООП позволяет скрыть внутреннюю реализацию класса и защитить данные через модификаторы private/protected?",
        "",
        "Инкапсуляция объединяет данные и методы работы с ними в одном классе, скрывая детали реализации от внешнего доступа.",
        1,
        QStringList() << "Полиморзм" << "Наследование" << "Инкапсуляция" << "Абстракция",
        2);

    insertQuestionHelper(2,
        "Какое ключевое слово необходимо для реализации динамического полиморфизма в C++?",
        "class Base {\npublic:\n    ??? void show();\n};",
        "Ключевое слово virtual создает таблицу виртуальных функций (vtable) и позволяет вызывать переопределенный метод наследника через указатель на базовый класс.",
        1,
        QStringList() << "static" << "virtual" << "friend" << "explicit",
        1);
    insertQuestionHelper(2,
        "Зачем в базовом полиморфном классе деструктор обязательно объявляют виртуальным?",
        "Base* obj = new Derived();\ndelete obj;",
        "Если деструктор базового класса не виртуальный, при удалении объекта наследника через указатель на базовый класс вызовется только деструктор Base.",
        2,
        QStringList() << "Чтобы запретить создание объектов базового класса" << "Чтобы корректно вызвался деструктор класса-наследника и не было утечки памяти" << "Для ускорения работы оператора delete",
        1);

    insertQuestionHelper(2,
        "Что такое чисто виртуальная функция (pure virtual function) в C++?",
        "virtual void draw() = 0;",
        "Чисто виртуальная функция не имеет реализации в базовом классе и делает класс абстрактным.",
        2,
        QStringList() << "Функция, которая ничего не возвращает" << "Функция, делающая класс абстрактным и требующая переопределения в наследниках" << "Функция, вызываемая только при компиляции",
        1);

    insertQuestionHelper(2,
        "В каком порядке вызываются конструкторы и деструкторы при наследовании (class Derived : public Base)?",
        "Derived* d = new Derived();\ndelete d;",
        "Конструкторы вызываются сверху вниз (сначала Base, затем Derived), а деструкторы — строго в обратном порядке (сначала Derived, затем Base).",
        1,
        QStringList() << "Конструктор: Base -> Derived; Деструктор: Base -> Derived" << "Конструктор: Derived -> Base; Деструктор: Base -> Derived" << "Конструктор: Base -> Derived; Деструктор: Derived -> Base",
        2);

    insertQuestionHelper(2,
        "Что произойдет при попытке создать экземпляр абстрактного класса напрямую?",
        "class Shape {\npublic:\n    virtual void area() = 0;\n};\nShape s;",
        "Создание объекта абстрактного класса (содержащего хотя бы одну чисто виртуальную функцию) запрещено и вызывает ошибку на этапе компиляции.",
        1,
        QStringList() << "Ошибка компиляции" << "Ошибка времени выполнения (Runtime Error)" << "Создастся пустой объект",
        0);

    insertQuestionHelper(2,
        "В чем разница между class и struct в C++?",
        "",
        "Единственное техническое отличие в C++: в struct по умолчанию все члены и наследование имеют модификатор public, а в class — private.",
        1,
        QStringList() << "В struct нельзя объявлять методы и конструкторы" << "struct выделяется только в стеке, а class только в куче" << "В struct доступ по умолчанию public, а в class — private",
        2);

    insertQuestionHelper(2,
        "Что такое «срезка объекта» (object slicing) в C++?",
        "Derived d;\nBase b = d;",
        "При присваивании объекта производного класса переменной базового класса по значению копируется только базовая часть, а все поля и переопределения наследника отбрасываются.",
        2,
        QStringList() << "Удаление части массива при выходе за границы" << "Потеря полей и поведения класса-наследника при копировании по значению в базовый класс" << "Разделение класса на заголовочный и cpp файлы",
        1);

    insertQuestionHelper(2,
        "Какую проблему решает виртуальное наследование (class B : virtual public A)?",
        "",
        "Виртуальное наследование решает «проблему ромба» (Diamond Problem) при множественном наследовании, гарантируя наличие только одной общей копии базового класса A.",
        2,
        QStringList() << "Ускоряет вызов виртуальных функций" << "Устраняет дублирование базового класса при ромбовидном множественном наследовании" << "Запрещает дальнейшее наследование от класса",
        1);

    insertQuestionHelper(2,
        "Что позволяет делать ключевое слово friend внутри класса?",
        "class Box {\n    friend void printWidth(Box b);\nprivate:\n    int width;\n};",
        "Дружественная функция или класс получает полный доступ к закрытым (private) и защищенным (protected) членам класса, не являясь его методом.",
        1,
        QStringList() << "Наследовать все методы без переопределения" << "Дать внешней функции или классу доступ к private и protected полям" << "Автоматически генерировать конструкторы",
        1);

    insertQuestionHelper(3,
        "Какова средняя временная сложность поиска элемента по ключу в std::unordered_map?",
        "",
        "std::unordered_map реализован на базе хэш-таблицы, поэтому в среднем поиск выполняется за константное время O(1).",
        1,
        QStringList() << "O(1)" << "O(log N)" << "O(N)" << "O(N log N)",
        0);

    insertQuestionHelper(3,
        "Какая структура данных лежит в основе контейнера std::map в стандартной библиотеке C++?",
        "",
        "std::map хранит элементы в отсортированном виде и реализован как сбалансированное красно-черное дерево (поиск за O(log N)).",
        1,
        QStringList() << "Хэш-таблица" << "Динамический массив" << "Красно-черное дерево поиска" << "Двусвязный список",
        2);

    insertQuestionHelper(3,
        "В чем основное преимущество std::list перед std::vector?",
        "",
        "std::list — это двусвязный список: вставка и удаление элементов в середине контейнера происходят за O(1) без сдвига остальных элементов.",
        1,
        QStringList() << "Быстрый доступ к элементу по индексу за O(1)" << "Меньший расход памяти на каждый элемент" << "Быстрая вставка и удаление в середине за O(1) без сдвига элементов",
        2);

    insertQuestionHelper(3,
        "Что произойдет с итераторами std::vector при добавлении элемента (push_back), если size() достиг capacity()?",
        "std::vector<int> v;\nv.push_back(1);\nauto it = v.begin();\nv.push_back(2);",
        "Произойдет реаллокация: вектор выделит новый блок памяти большего размера, скопирует туда элементы и освободит старую память.",
        2,
        QStringList() << "Итераторы останутся валидными" << "Произойдет перевыделение памяти и все существующие итераторы станут невалидными" << "Программа выбросит исключение std::out_of_range",
        1);

    insertQuestionHelper(3,
        "В чем разница между методами vector::resize(10) и vector::reserve(10)?",
        "",
        "reserve(10) только выделяет сырую память (меняет capacity), не создавая объекты. resize(10) изменяет реальное количество элементов (size) и вызывает для них конструкторы.",
        2,
        QStringList() << "Никакой разницы нет, это синонимы" << "reserve выделяет память под элементы без их создания, а resize изменяет фактический размер вектора" << "resize работает только для пустого вектора",
        1);

    insertQuestionHelper(3,
        "В чем ключевое отличие std::set от std::multiset?",
        "",
        "Оба контейнера хранят элементы в отсортированном порядке, но std::set допускает только уникальные ключи, а std::multiset позволяет хранить дубликаты.",
        1,
        QStringList() << "std::set отсортирован, а std::multiset нет" << "std::set хранит только уникальные элементы, а std::multiset допускает дубликаты" << "std::multiset работает на хэш-таблице",
        1);

    insertQuestionHelper(3,
        "Какая временная сложность алгоритма сортировки std::sort в стандартной библиотеке C++?",
        "",
        "std::sort использует гибридный алгоритм Introsort (быстрая сортировка + пирамидальная + вставками) и гарантирует сложность O(N log N) в среднем и худшем случаях.",
        1,
        QStringList() << "O(N)" << "O(N log N)" << "O(N^2)" << "O(log N)",
        1);

    insertQuestionHelper(3,
        "В чем главное отличие доступа к элементу вектора через v[i] и через v.at(i)?",
        "std::vector<int> v(3);\nint x = v.at(5);",
        "Оператор [] не проверяет выход за границы массива (приводит к UB), тогда как метод at() проверяет индекс и при ошибке выбрасывает исключение std::out_of_range.",
        1,
        QStringList() << "at() работает быстрее оператора []" << "at() проверяет выход за границы и выбрасывает исключение std::out_of_range" << "Оператор [] работает только для чтения",
        1);

    insertQuestionHelper(3,
        "Как в C++ правильно удалить все элементы со значением 5 из std::vector<int> (идиома Erase-Remove)?",
        "",
        "std::remove только сдвигает нужные элементы в начало контейнера и возвращает новый логический конец, после чего метод vector::erase физически удаляет хвост.",
        2,
        QStringList() << "std::remove(v.begin(), v.end(), 5);" << "v.erase(std::remove(v.begin(), v.end(), 5), v.end());" << "v.delete(5);",
        1);

    insertQuestionHelper(3,
        "Какой контейнер STL обеспечивает быструю вставку и удаление элементов как в начале, так и в конце за O(1)?",
        "",
        "std::deque (двусторонняя очередь) реализован как набор фиксированных блоков памяти и позволяет добавлять/удалять элементы с обоих концов за O(1).",
        1,
        QStringList() << "std::vector" << "std::deque" << "std::forward_list" << "std::priority_queue",
        1);

    insertQuestionHelper(4,
        "Какой умный указатель из C++11 обеспечивает единоличное владение ресурсом и не может быть скопирован?",
        "",
        "std::unique_ptr гарантирует, что объектом владеет только один указатель. Копирование запрещено, доступно только перемещение.",
        1,
        QStringList() << "std::shared_ptr" << "std::weak_ptr" << "std::unique_ptr" << "std::auto_ptr",
        2);

    insertQuestionHelper(4,
        "Для решения какой проблемы используется умный указатель std::weak_ptr?",
        "",
        "std::weak_ptr ссылается на объект под управлением shared_ptr, не увеличивая счетчик ссылок, что разрывает циклические зависимости.",
        2,
        QStringList() << "Для ускорения копирования объектов" << "Для разрыва циклических ссылок между std::shared_ptr" << "Для работы с массивами в стиле C",
        1);

    insertQuestionHelper(4,
        "В чем суть идиомы RAII (Resource Acquisition Is Initialization) в C++?",
        "",
        "Захват ресурса происходит в конструкторе объекта, а автоматическое освобождение — в его деструкторе при выходе из области видимости.",
        2,
        QStringList() << "Ручной вызов delete для каждого new" << "Привязка времени жизни ресурса к времени жизни объекта (захват в конструкторе, очистка в деструкторе)" << "Использование сборщика мусора в фоновом потоке",
        1);

    insertQuestionHelper(4,
        "Что произойдет, если память была выделена через new[], а освобождена через обычный delete (без скобок)?",
        "int* arr = new int[5];\ndelete arr;",
        "Вызов delete вместо delete[] для массива приводит к неопределенному поведению (UB).",
        2,
        QStringList() << "Память освободится корректно" << "Неопределенное поведение (UB) и утечка ресурсов элементов" << "Компилятор сам заменит delete на delete[]",
        1);

    insertQuestionHelper(4,
        "Что делает функция std::move в C++11?",
        "std::string s1 = \"Hello\";\nstd::string s2 = std::move(s1);",
        "std::move сама по себе ничего не перемещает в памяти — она лишь приводит объект к rvalue-ссылке, разрешая вызов конструктора перемещения (move constructor).",
        2,
        QStringList() << "Физически копирует байты из одной переменной в другую" << "Приводит объект к rvalue-ссылке, позволяя «украсть» его внутренние ресурсы без копирования" << "Удаляет исходный объект из памяти",
        1);

    insertQuestionHelper(4,
        "Где в памяти программы хранятся локальные переменные функции, а где память, выделенная через оператор new?",
        "",
        "Локальные переменные размещаются в стеке (Stack) и очищаются автоматически, а динамическая память через new выделяется в куче (Heap).",
        1,
        QStringList() << "Локальные — в куче (Heap), new — в стеке (Stack)" << "Локальные — в стеке (Stack), new — в куче (Heap)" << "Оба варианта хранятся в сегменте глобальных данных",
        1);

    insertQuestionHelper(4,
        "Почему в современном C++ предпочтительнее использовать std::make_shared<T>() вместо std::shared_ptr<T>(new T())?",
        "",
        "make_shared выделяет память под сам объект и под управляющий блок (счетчик ссылок) одной единой аллокацией, что быстрее и безопаснее при исключениях.",
        2,
        QStringList() << "Делает одну аллокацию памяти вместо двух и обеспечивает безопасность исключений" << "Позволяет изменять константные объекты" << "Автоматически преобразует указатель в unique_ptr",
        0);

    insertQuestionHelper(4,
        "Что означает ключевое слово override в C++11 при объявлении метода в классе-наследнике?",
        "class Derived : public Base {\npublic:\n    void print() override;\n};",
        "override заставляет компилятор проверить, действительно ли в базовом классе есть виртуальный метод с точно такой же сигнатурой, защищая от случайных опечаток.",
        1,
        QStringList() << "Запрещает переопределять метод в следующих наследниках" << "Просит компилятор проверить соответствие сигнатуры виртуальному методу базового класса" << "Делает метод статическим",
        1);

    insertQuestionHelper(4,
        "В чем разница между nullptr (C++11) и макросом NULL?",
        "",
        "NULL обычно определен как целочисленный 0, что вызывает неоднозначность при перегрузке функций. nullptr имеет собственный тип std::nullptr_t и приводится только к указателям.",
        1,
        QStringList() << "nullptr имеет собственный указательный тип и не конфликтует с int при перегрузке функций" << "NULL работает только в C, а в C++ вызывает ошибку" << "nullptr занимает 0 байт памяти",
        0);

    insertQuestionHelper(4,
        "Что такое утечка памяти (Memory Leak) в C++?",
        "void func() {\n    int* p = new int(5);\n}",
        "Утечка памяти возникает, когда память в куче была выделена через new, но все указатели на нее были потеряны до вызова delete — вернуть эту память системе до конца работы программы невозможно.",
        1,
        QStringList() << "Переполнение буфера при записи в массив" << "Потеря всех указателей на выделенную в куче память без ее освобождения" << "Обращение к нулевому указателю",
        1);
}


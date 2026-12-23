#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QFont>
#include <QTabWidget>
#include <QHeaderView>
#include <QDate>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("ИС: Проверка знаний по C++ (Подготовка к собеседованию)");
    resize(900, 650);

    m_db = new DatabaseManager(this);
    if (!m_db->initDatabase("cpp_quiz.db")) {
        QMessageBox::critical(this, "Ошибка БД", "Не удалось открыть базу данных SQLite!");
    }

    m_engine = new QuizEngine(m_db, this);

    setupCustomUI();

    connect(m_engine, &QuizEngine::questionChanged, this, &MainWindow::updateQuestionUI);
    connect(m_engine, &QuizEngine::answerChecked, this, &MainWindow::showAnswerFeedback);
    connect(m_engine, &QuizEngine::timerTick, this, &MainWindow::updateTimerUI);
    connect(m_engine, &QuizEngine::quizFinished, this, &MainWindow::showResultsUI);

    m_stackedWidget->setCurrentIndex(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupCustomUI()
{
    m_stackedWidget = new QStackedWidget(this);
    setCentralWidget(m_stackedWidget);

    m_stackedWidget->addWidget(createLoginPage());
    m_stackedWidget->addWidget(createMenuPage());
    m_stackedWidget->addWidget(createQuizPage());
    m_stackedWidget->addWidget(createResultPage());
    m_stackedWidget->addWidget(createStudentStatsPage());
    m_stackedWidget->addWidget(createTeacherPage());
}

QWidget* MainWindow::createLoginPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(page);
    mainLayout->addStretch();

    QGroupBox *loginBox = new QGroupBox("Авторизация в системе", page);
    loginBox->setMaximumWidth(400);
    QVBoxLayout *boxLayout = new QVBoxLayout(loginBox);
    boxLayout->setSpacing(12);

    QLabel *title = new QLabel("<h3>Вход в систему тестирования C++</h3>", page);
    title->setAlignment(Qt::AlignCenter);
    boxLayout->addWidget(title);

    boxLayout->addWidget(new QLabel("Логин:", page));
    m_loginEdit = new QLineEdit(page);
    m_loginEdit->setPlaceholderText("Введите логин (teacher или student1)");
    boxLayout->addWidget(m_loginEdit);

    boxLayout->addWidget(new QLabel("Пароль:", page));
    m_passwordEdit = new QLineEdit(page);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText("Введите пароль (1234 или 1111)");
    boxLayout->addWidget(m_passwordEdit);

    QPushButton *btnLogin = new QPushButton("Войти", page);
    btnLogin->setMinimumHeight(38);
    connect(btnLogin, &QPushButton::clicked, this, &MainWindow::onLoginClicked);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &MainWindow::onLoginClicked);
    boxLayout->addWidget(btnLogin);

    QHBoxLayout *centerLayout = new QHBoxLayout();
    centerLayout->addStretch();
    centerLayout->addWidget(loginBox);
    centerLayout->addStretch();

    mainLayout->addLayout(centerLayout);
    mainLayout->addStretch();
    return page;
}

QWidget* MainWindow::createMenuPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(12);
    layout->setContentsMargins(30, 20, 30, 20);

    QHBoxLayout *headerLayout = new QHBoxLayout();
    m_studentWelcomeLabel = new QLabel("<b>Ученик: ...</b>", page);
    QPushButton *btnStats = new QPushButton("Моя статистика", page);
    QPushButton *btnLogout = new QPushButton("Выйти из аккаунта", page);
    connect(btnStats, &QPushButton::clicked, this, &MainWindow::onStudentStatsClicked);
    connect(btnLogout, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);

    headerLayout->addWidget(m_studentWelcomeLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(btnStats);
    headerLayout->addWidget(btnLogout);
    layout->addLayout(headerLayout);

    QLabel *title = new QLabel("<h2>Система проверки знаний по языку C++</h2>", page);
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    QGroupBox *rulesBox = new QGroupBox("Правила тестирования и руководство", page);
    QVBoxLayout *rulesLayout = new QVBoxLayout(rulesBox);
    m_rulesLabel = new QLabel(page);
    m_rulesLabel->setWordWrap(true);
    rulesLayout->addWidget(m_rulesLabel);
    layout->addWidget(rulesBox);

    QGroupBox *settingsBox = new QGroupBox("Параметры тестирования", page);
    QVBoxLayout *setLayout = new QVBoxLayout(settingsBox);

    QHBoxLayout *catLayout = new QHBoxLayout();
    catLayout->addWidget(new QLabel("Выберите тему:", page));
    m_categoryCombo = new QComboBox(page);
    catLayout->addWidget(m_categoryCombo, 1);
    setLayout->addLayout(catLayout);

    m_radioTraining = new QRadioButton("Тренировочный режим (с подсказками и пояснениями после каждого ответа)", page);
    m_radioExam = new QRadioButton("Экзаменационный режим (без подсказок, ограничение времени — 10 минут)", page);
    m_radioTraining->setChecked(true);
    setLayout->addWidget(m_radioTraining);
    setLayout->addWidget(m_radioExam);
    layout->addWidget(settingsBox);

    QPushButton *btnStart = new QPushButton("Начать новое тестирование", page);
    btnStart->setMinimumHeight(40);
    connect(btnStart, &QPushButton::clicked, this, &MainWindow::onStartNewClicked);
    layout->addWidget(btnStart);

    m_btnResume = new QPushButton("Продолжить незавершенный тест (Автосохранение)", page);
    m_btnResume->setMinimumHeight(40);
    m_btnResume->setStyleSheet("background-color: #d9edf7; font-weight: bold;");
    connect(m_btnResume, &QPushButton::clicked, this, &MainWindow::onResumeClicked);
    layout->addWidget(m_btnResume);

    layout->addStretch();
    return page;
}

QWidget* MainWindow::createQuizPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(12);
    layout->setContentsMargins(25, 20, 25, 20);

    QHBoxLayout *topBar = new QHBoxLayout();
    m_progressLabel = new QLabel("Вопрос 1 из X", page);
    m_progressLabel->setStyleSheet("font-weight: bold;");
    m_categoryLabel = new QLabel("Тема: ...", page);
    m_timerLabel = new QLabel("Осталось: 10:00", page);
    m_timerLabel->setStyleSheet("color: #d9534f; font-weight: bold;");

    topBar->addWidget(m_progressLabel);
    topBar->addStretch();
    topBar->addWidget(m_categoryLabel);
    topBar->addStretch();
    topBar->addWidget(m_timerLabel);
    layout->addLayout(topBar);

    m_questionTextLabel = new QLabel(page);
    m_questionTextLabel->setWordWrap(true);
    m_questionTextLabel->setStyleSheet("font-size: 14px; font-weight: bold; margin-top: 10px;");
    layout->addWidget(m_questionTextLabel);

    m_codeEdit = new QTextEdit(page);
    m_codeEdit->setReadOnly(true);
    m_codeEdit->setMaximumHeight(130);
    QFont monoFont("Courier New", 10);
    m_codeEdit->setFont(monoFont);
    m_codeEdit->setStyleSheet("background-color: #f4f4f4; border: 1px solid #ccc;");
    layout->addWidget(m_codeEdit);

    QGroupBox *ansBox = new QGroupBox("Варианты ответа", page);
    m_answersLayout = new QVBoxLayout(ansBox);
    m_answersGroup = new QButtonGroup(this);
    layout->addWidget(ansBox);

    m_feedbackLabel = new QLabel(page);
    m_feedbackLabel->setWordWrap(true);
    m_feedbackLabel->setVisible(false);
    layout->addWidget(m_feedbackLabel);

    layout->addStretch();

    QHBoxLayout *btnBar = new QHBoxLayout();
    m_btnPrev = new QPushButton("<- Назад", page);
    m_btnPrev->setMinimumHeight(36);
    connect(m_btnPrev, &QPushButton::clicked, this, &MainWindow::onPrevQuestionClicked);

    m_btnSubmit = new QPushButton("Ответить", page);
    m_btnSubmit->setMinimumHeight(36);
    m_btnSubmit->setStyleSheet("font-weight: bold;");
    connect(m_btnSubmit, &QPushButton::clicked, this, &MainWindow::onSubmitAnswerClicked);

    m_btnNext = new QPushButton("Вперед ->", page);
    m_btnNext->setMinimumHeight(36);
    connect(m_btnNext, &QPushButton::clicked, this, &MainWindow::onNextQuestionClicked);

    m_btnFinish = new QPushButton("Завершить тест", page);
    m_btnFinish->setMinimumHeight(36);
    m_btnFinish->setStyleSheet("background-color: #f2dede; color: #a94442; font-weight: bold;");
    connect(m_btnFinish, &QPushButton::clicked, this, &MainWindow::onFinishQuizClicked);

    btnBar->addWidget(m_btnPrev);
    btnBar->addWidget(m_btnNext);
    btnBar->addStretch();
    btnBar->addWidget(m_btnSubmit);
    btnBar->addWidget(m_btnFinish);
    layout->addLayout(btnBar);

    return page;
}

QWidget* MainWindow::createResultPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(12);
    layout->setContentsMargins(25, 20, 25, 20);

    QLabel *title = new QLabel("<h2>Результаты тестирования</h2>", page);
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    m_resultSummaryLabel = new QLabel(page);
    m_resultSummaryLabel->setStyleSheet("font-size: 14px; font-weight: bold;");
    layout->addWidget(m_resultSummaryLabel);

    layout->addWidget(new QLabel("<b>Персональные рекомендации по итогам теста:</b>", page));
    m_recommendationsEdit = new QTextEdit(page);
    m_recommendationsEdit->setReadOnly(true);
    m_recommendationsEdit->setMaximumHeight(110);
    layout->addWidget(m_recommendationsEdit);

    layout->addWidget(new QLabel("<b>Разбор допущенных ошибок:</b>", page));
    m_mistakesEdit = new QTextEdit(page);
    m_mistakesEdit->setReadOnly(true);
    layout->addWidget(m_mistakesEdit);

    QPushButton *btnBack = new QPushButton("Вернуться в главное меню", page);
    btnBack->setMinimumHeight(40);
    connect(btnBack, &QPushButton::clicked, this, &MainWindow::onBackToMenuClicked);
    layout->addWidget(btnBack);

    return page;
}
QWidget* MainWindow::createStudentStatsPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(12);
    layout->setContentsMargins(25, 20, 25, 20);

    QLabel *title = new QLabel("<h2>Моя статистика прохождения тестов</h2>", page);
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    m_studentStatsTable = new QTableWidget(page);
    m_studentStatsTable->setColumnCount(5);
    m_studentStatsTable->setHorizontalHeaderLabels({"Дата и время", "Тема", "Режим", "Баллы", "Рекомендации"});
    m_studentStatsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_studentStatsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_studentStatsTable);

    QPushButton *btnBack = new QPushButton("Назад в меню", page);
    btnBack->setMinimumHeight(38);
    connect(btnBack, &QPushButton::clicked, this, &MainWindow::onBackToMenuClicked);
    layout->addWidget(btnBack);

    return page;
}

QWidget* MainWindow::createTeacherPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(page);
    mainLayout->setContentsMargins(20, 15, 20, 15);

    QHBoxLayout *topBar = new QHBoxLayout();
    topBar->addWidget(new QLabel("<h2>Кабинет преподавателя</h2>", page));
    topBar->addStretch();
    QPushButton *btnLogout = new QPushButton("Выйти из аккаунта", page);
    connect(btnLogout, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);
    topBar->addWidget(btnLogout);
    mainLayout->addLayout(topBar);

    QTabWidget *tabs = new QTabWidget(page);

    QWidget *statsTab = new QWidget(page);
    QVBoxLayout *statsLayout = new QVBoxLayout(statsTab);

    QHBoxLayout *filterBar = new QHBoxLayout();
    filterBar->addWidget(new QLabel("Ученик:", page));
    m_teacherStudentFilter = new QComboBox(page);
    filterBar->addWidget(m_teacherStudentFilter, 1);

    filterBar->addWidget(new QLabel("С:", page));
    m_teacherDateFrom = new QDateEdit(QDate::currentDate().addMonths(-1), page);
    m_teacherDateFrom->setCalendarPopup(true);
    m_teacherDateFrom->setDisplayFormat("yyyy-MM-dd");
    filterBar->addWidget(m_teacherDateFrom);

    filterBar->addWidget(new QLabel("По:", page));
    m_teacherDateTo = new QDateEdit(QDate::currentDate(), page);
    m_teacherDateTo->setCalendarPopup(true);
    m_teacherDateTo->setDisplayFormat("yyyy-MM-dd");
    filterBar->addWidget(m_teacherDateTo);

    QPushButton *btnFilter = new QPushButton("Показать", page);
    connect(btnFilter, &QPushButton::clicked, this, &MainWindow::onFilterStatsClicked);
    filterBar->addWidget(btnFilter);
    statsLayout->addLayout(filterBar);

    m_teacherStatsTable = new QTableWidget(page);
    m_teacherStatsTable->setColumnCount(6);
    m_teacherStatsTable->setHorizontalHeaderLabels({"ФИО ученика", "Дата", "Тема", "Режим", "Баллы", "Рекомендации"});
    m_teacherStatsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_teacherStatsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    statsLayout->addWidget(m_teacherStatsTable);

    tabs->addTab(statsTab, "Статистика учеников");

    QWidget *usersTab = new QWidget(page);
    QVBoxLayout *usersLayout = new QVBoxLayout(usersTab);

    QGroupBox *addBox = new QGroupBox("Добавить нового ученика в базу данных", page);
    QHBoxLayout *addForm = new QHBoxLayout(addBox);

    m_newStudentNameEdit = new QLineEdit(page);
    m_newStudentNameEdit->setPlaceholderText("ФИО ученика");
    m_newStudentLoginEdit = new QLineEdit(page);
    m_newStudentLoginEdit->setPlaceholderText("Логин");
    m_newStudentPassEdit = new QLineEdit(page);
    m_newStudentPassEdit->setPlaceholderText("Пароль");

    QPushButton *btnAddStudent = new QPushButton("Зарегистрировать", page);
    connect(btnAddStudent, &QPushButton::clicked, this, &MainWindow::onAddStudentClicked);

    addForm->addWidget(m_newStudentNameEdit, 2);
    addForm->addWidget(m_newStudentLoginEdit, 1);
    addForm->addWidget(m_newStudentPassEdit, 1);
    addForm->addWidget(btnAddStudent);
    usersLayout->addWidget(addBox);

    m_studentsListTable = new QTableWidget(page);
    m_studentsListTable->setColumnCount(3);
    m_studentsListTable->setHorizontalHeaderLabels({"ID", "ФИО ученика", "Логин"});
    m_studentsListTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_studentsListTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    usersLayout->addWidget(m_studentsListTable);

    tabs->addTab(usersTab, "Управление учениками");

    mainLayout->addWidget(tabs);
    return page;
}

void MainWindow::onLoginClicked()
{
    QString login = m_loginEdit->text();
    QString pass = m_passwordEdit->text();

    UserInfo user = m_db->authenticateUser(login, pass);
    if (!user.isValid()) {
        QMessageBox::warning(this, "Ошибка входа", "Неверный логин или пароль!");
        return;
    }

    m_currentUser = user;
    m_loginEdit->clear();
    m_passwordEdit->clear();

    if (m_currentUser.role == UserRole::Teacher) {
        refreshTeacherPanel();
        m_stackedWidget->setCurrentIndex(5);
    } else {
        refreshMenuState();
        m_stackedWidget->setCurrentIndex(1);
    }
}

void MainWindow::onLogoutClicked()
{
    m_currentUser = UserInfo();
    m_stackedWidget->setCurrentIndex(0);
}

void MainWindow::refreshMenuState()
{
    m_studentWelcomeLabel->setText(QString("<b>Ученик: %1</b>").arg(m_currentUser.fullName));

    int totalQ = m_db->getTotalQuestionsCount(-1);
    m_rulesLabel->setText(
        QString("• Общее количество вопросов в базе системы: <b>%1</b>.<br>"
                "• Система оценивания: за каждый правильный ответ начисляется от 1 до 2 баллов в зависимости от сложности.<br>"
                "• Надежность: прогресс автоматически сохраняется после каждого ответа или перехода. Вы можете пропускать сложные вопросы и возвращаться к ним позже.<br>"
                "• Выберите тему и режим ниже, чтобы приступить к проверке знаний.")
            .arg(totalQ)
    );

    m_categoryCombo->clear();
    m_categoryCombo->addItem("Все темы (Смешанный тест)", -1);
    QMap<int, QString> cats = m_db->getCategories();
    for (auto it = cats.begin(); it != cats.end(); ++it) {
        m_categoryCombo->addItem(it.value(), it.key());
    }

    m_btnResume->setVisible(m_db->hasSavedSession(m_currentUser.id));
}

void MainWindow::onStartNewClicked()
{
    int catId = m_categoryCombo->currentData().toInt();
    QString catName = m_categoryCombo->currentText();
    QuizMode mode = m_radioTraining->isChecked() ? QuizMode::Training : QuizMode::Exam;

    if (m_db->getTotalQuestionsCount(catId) == 0) {
        QMessageBox::warning(this, "Внимание", "В выбранной категории пока нет вопросов.");
        return;
    }

    m_timerLabel->setVisible(mode == QuizMode::Exam);
    m_engine->startNewQuiz(m_currentUser.id, catId, catName, mode, 600);
    m_stackedWidget->setCurrentIndex(2);
}

void MainWindow::onResumeClicked()
{
    if (m_engine->resumeSavedQuiz(m_currentUser.id)) {
        m_timerLabel->setVisible(m_engine->currentMode() == QuizMode::Exam);
        m_stackedWidget->setCurrentIndex(2);
    } else {
        QMessageBox::information(this, "Информация", "Не удалось восстановить сессию.");
        refreshMenuState();
    }
}

void MainWindow::onStudentStatsClicked()
{
    QVector<StatRecord> stats = m_db->getStatistics(m_currentUser.id);
    m_studentStatsTable->setRowCount(stats.size());

    for (int i = 0; i < stats.size(); ++i) {
        const StatRecord &rec = stats[i];
        m_studentStatsTable->setItem(i, 0, new QTableWidgetItem(rec.date));
        m_studentStatsTable->setItem(i, 1, new QTableWidgetItem(rec.categoryName));
        m_studentStatsTable->setItem(i, 2, new QTableWidgetItem(rec.mode == QuizMode::Training ? "Тренировка" : "Экзамен"));
        m_studentStatsTable->setItem(i, 3, new QTableWidgetItem(QString("%1 / %2").arg(rec.score).arg(rec.maxScore)));
        m_studentStatsTable->setItem(i, 4, new QTableWidgetItem(rec.recommendations));
    }

    m_stackedWidget->setCurrentIndex(4);
}

void MainWindow::updateQuestionUI(const Question &q, int index, int total)
{
    m_progressLabel->setText(QString("Вопрос %1 из %2 (отвечено: %3)")
                                 .arg(index + 1)
                                 .arg(total)
                                 .arg(m_engine->answeredCount()));
    m_categoryLabel->setText(QString("Тема: %1 (Баллов: %2)").arg(q.categoryName).arg(q.points));
    m_questionTextLabel->setText(q.text);

    if (q.codeSnippet.trimmed().isEmpty()) {
        m_codeEdit->setVisible(false);
    } else {
        m_codeEdit->setVisible(true);
        m_codeEdit->setPlainText(q.codeSnippet);
    }

    QLayoutItem *child;
    while ((child = m_answersLayout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            m_answersGroup->removeButton(qobject_cast<QAbstractButton*>(child->widget()));
            delete child->widget();
        }
        delete child;
    }

    int savedAnswerId = m_engine->savedAnswerForCurrentQuestion();
    int correctOptionId = -1;

    for (const AnswerOption &opt : q.options) {
        QRadioButton *rb = new QRadioButton(opt.text, this);
        m_answersLayout->addWidget(rb);
        m_answersGroup->addButton(rb, opt.id);
        if (opt.id == savedAnswerId) {
            rb->setChecked(true);
        }
        if (opt.isCorrect) {
            correctOptionId = opt.id;
        }
    }

    m_btnPrev->setEnabled(index > 0);
    m_btnNext->setEnabled(index + 1 < total);

    if (savedAnswerId != -1 && m_engine->currentMode() == QuizMode::Training) {
        showAnswerFeedback(savedAnswerId == correctOptionId, correctOptionId, q.explanation);
    } else {
        m_feedbackLabel->setVisible(false);
        m_btnSubmit->setEnabled(true);
    }
}

void MainWindow::onSubmitAnswerClicked()
{
    int selectedId = m_answersGroup->checkedId();
    if (selectedId == -1) {
        QMessageBox::information(this, "Выбор ответа", "Пожалуйста, выберите один из вариантов ответа или нажмите «Вперед ->», чтобы пропустить вопрос.");
        return;
    }

    m_engine->submitAnswer(selectedId);
}

void MainWindow::showAnswerFeedback(bool isCorrect, int correctAnswerId, const QString &explanation)
{
    for (QAbstractButton *btn : m_answersGroup->buttons()) {
        btn->setEnabled(false);
        if (m_answersGroup->id(btn) == correctAnswerId) {
            btn->setStyleSheet("color: green; font-weight: bold;");
        }
    }

    if (isCorrect) {
        m_feedbackLabel->setStyleSheet("background-color: #dff0d8; color: #3c763d; padding: 10px; border-radius: 4px;");
        m_feedbackLabel->setText("<b>Верно!</b><br>" + explanation);
    } else {
        m_feedbackLabel->setStyleSheet("background-color: #f2dede; color: #a94442; padding: 10px; border-radius: 4px;");
        m_feedbackLabel->setText("<b>Неверно.</b><br>" + explanation);
    }

    m_progressLabel->setText(QString("Вопрос %1 из %2 (отвечено: %3)")
                                 .arg(m_engine->currentQuestionIndex() + 1)
                                 .arg(m_engine->totalQuestions())
                                 .arg(m_engine->answeredCount()));
    m_feedbackLabel->setVisible(true);
    m_btnSubmit->setEnabled(false);
}

void MainWindow::onPrevQuestionClicked()
{
    m_engine->prevQuestion();
}

void MainWindow::onNextQuestionClicked()
{
    m_engine->nextQuestion();
}

void MainWindow::onFinishQuizClicked()
{
    int unanswered = m_engine->totalQuestions() - m_engine->answeredCount();
    if (unanswered > 0) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "Завершение теста",
            QString("У вас остались неотвеченные вопросы (%1 шт.). Они будут засчитаны как ошибочные.\n\nВы уверены, что хотите завершить тест?").arg(unanswered),
            QMessageBox::Yes | QMessageBox::No
        );
        if (reply != QMessageBox::Yes) {
            return;
        }
    }
    m_engine->forceFinish();
}

void MainWindow::updateTimerUI(int secondsLeft)
{
    int mins = secondsLeft / 60;
    int secs = secondsLeft % 60;
    m_timerLabel->setText(QString("Осталось: %1:%2")
                          .arg(mins, 2, 10, QChar('0'))
                          .arg(secs, 2, 10, QChar('0')));
}

void MainWindow::showResultsUI(const QuizResult &result)
{
    m_resultSummaryLabel->setText(
        QString("Правильных ответов: %1 из %2 | Итоговый балл: %3 из %4")
            .arg(result.correctCount)
            .arg(result.totalQuestions)
            .arg(result.earnedPoints)
            .arg(result.maxPoints)
    );

    m_recommendationsEdit->setPlainText(result.recommendations);

    QString mistakesText;
    QVector<Question> allQ = m_db->getQuestions(-1);
    int errNum = 1;

    for (const UserAnswerRecord &rec : result.detailedAnswers) {
        if (!rec.isCorrect) {
            for (const Question &q : allQ) {
                if (q.id == rec.questionId) {
                    QString userAnsText = "Вопрос пропущен (не выбран)";
                    QString rightAnsText = "";
                    for (const AnswerOption &opt : q.options) {
                        if (opt.id == rec.selectedAnswerId) userAnsText = opt.text;
                        if (opt.isCorrect) rightAnsText = opt.text;
                    }
                    mistakesText += QString("%1. Вопрос: %2\n   Ваш ответ: %3\n   Правильный ответ: %4\n\n")
                                        .arg(errNum++)
                                        .arg(q.text)
                                        .arg(userAnsText)
                                        .arg(rightAnsText);
                    break;
                }
            }
        }
    }

    if (mistakesText.isEmpty()) {
        mistakesText = "Ошибок нет! Вы ответили правильно на все вопросы.";
    }

    m_mistakesEdit->setPlainText(mistakesText);
    m_stackedWidget->setCurrentIndex(3);
}

void MainWindow::onBackToMenuClicked()
{
    refreshMenuState();
    m_stackedWidget->setCurrentIndex(1);
}

void MainWindow::refreshTeacherPanel()
{
    m_teacherStudentFilter->clear();
    m_teacherStudentFilter->addItem("Все ученики", -1);

    QVector<UserInfo> students = m_db->getAllStudents();
    for (const UserInfo &st : students) {
        m_teacherStudentFilter->addItem(QString("%1 (%2)").arg(st.fullName).arg(st.login), st.id);
    }

    loadStudentsListTable();
    loadTeacherStatsTable();
}

void MainWindow::onAddStudentClicked()
{
    QString name = m_newStudentNameEdit->text();
    QString login = m_newStudentLoginEdit->text();
    QString pass = m_newStudentPassEdit->text();

    if (m_db->addStudent(login, pass, name)) {
        QMessageBox::information(this, "Успех", "Ученик успешно добавлен в базу данных!");
        m_newStudentNameEdit->clear();
        m_newStudentLoginEdit->clear();
        m_newStudentPassEdit->clear();
        refreshTeacherPanel();
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось добавить ученика. Проверьте, что все поля заполнены, а логин уникален.");
    }
}

void MainWindow::onFilterStatsClicked()
{
    loadTeacherStatsTable();
}

void MainWindow::loadTeacherStatsTable()
{
    int studentId = m_teacherStudentFilter->currentData().toInt();
    QString dFrom = m_teacherDateFrom->date().toString("yyyy-MM-dd");
    QString dTo = m_teacherDateTo->date().toString("yyyy-MM-dd");

    QVector<StatRecord> stats = m_db->getStatistics(studentId, dFrom, dTo);
    m_teacherStatsTable->setRowCount(stats.size());

    for (int i = 0; i < stats.size(); ++i) {
        const StatRecord &rec = stats[i];
        m_teacherStatsTable->setItem(i, 0, new QTableWidgetItem(rec.studentName));
        m_teacherStatsTable->setItem(i, 1, new QTableWidgetItem(rec.date));
        m_teacherStatsTable->setItem(i, 2, new QTableWidgetItem(rec.categoryName));
        m_teacherStatsTable->setItem(i, 3, new QTableWidgetItem(rec.mode == QuizMode::Training ? "Тренировка" : "Экзамен"));
        m_teacherStatsTable->setItem(i, 4, new QTableWidgetItem(QString("%1 / %2").arg(rec.score).arg(rec.maxScore)));
        m_teacherStatsTable->setItem(i, 5, new QTableWidgetItem(rec.recommendations));
    }
}

void MainWindow::loadStudentsListTable()
{
    QVector<UserInfo> students = m_db->getAllStudents();
    m_studentsListTable->setRowCount(students.size());

    for (int i = 0; i < students.size(); ++i) {
        m_studentsListTable->setItem(i, 0, new QTableWidgetItem(QString::number(students[i].id)));
        m_studentsListTable->setItem(i, 1, new QTableWidgetItem(students[i].fullName));
        m_studentsListTable->setItem(i, 2, new QTableWidgetItem(students[i].login));
    }
}

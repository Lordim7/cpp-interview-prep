#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QFont>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("ИС: Проверка знаний по C++ (Подготовка к собеседованию)");
    resize(800, 600);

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

    refreshMenuState();
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (m_engine) {
        m_engine->saveStateOnExit();
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::setupCustomUI() {
    m_stackedWidget = new QStackedWidget(this);
    setCentralWidget(m_stackedWidget);

    m_stackedWidget->addWidget(createMenuPage());
    m_stackedWidget->addWidget(createQuizPage());
    m_stackedWidget->addWidget(createResultPage());
}

QWidget* MainWindow::createMenuPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(15);
    layout->setContentsMargins(30, 20, 30, 20);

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

    m_btnResume = new QPushButton("Продолжить прерванное тестирование", page);
    m_btnResume->setMinimumHeight(40);
    m_btnResume->setStyleSheet("background-color: #d9edf7; font-weight: bold;");
    connect(m_btnResume, &QPushButton::clicked, this, &MainWindow::onResumeClicked);
    layout->addWidget(m_btnResume);

    layout->addStretch();
    return page;
}

QWidget* MainWindow::createQuizPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(12);
    layout->setContentsMargins(25, 20, 25, 20);

    QHBoxLayout *topBar = new QHBoxLayout();
    m_progressLabel = new QLabel(page);
    m_progressLabel->setStyleSheet("font-weight: bold;");
    m_categoryLabel = new QLabel(page);
    m_timerLabel = new QLabel(page);
    m_timerLabel->setStyleSheet("color: #d9534f; font-weight: bold; font-size: 14px;");

    topBar->addWidget(m_progressLabel);
    topBar->addStretch();
    topBar->addWidget(m_categoryLabel);
    topBar->addStretch();
    topBar->addWidget(m_timerLabel);
    layout->addLayout(topBar);

    m_questionTextLabel = new QLabel(page);
    m_questionTextLabel->setWordWrap(true);
    m_questionTextLabel->setStyleSheet("font-size: 14px; font-weight: bold;");
    layout->addWidget(m_questionTextLabel);

    m_codeEdit = new QTextEdit(page);
    m_codeEdit->setReadOnly(true);
    m_codeEdit->setMaximumHeight(130);
    QFont codeFont("Courier New", 10);
    m_codeEdit->setFont(codeFont);
    m_codeEdit->setStyleSheet("background-color: #f5f5f5; border: 1px solid #ccc;");
    layout->addWidget(m_codeEdit);

    QGroupBox *answersBox = new QGroupBox("Варианты ответа", page);
    m_answersLayout = new QVBoxLayout(answersBox);
    m_answersGroup = new QButtonGroup(this);
    layout->addWidget(answersBox);

    m_feedbackLabel = new QLabel(page);
    m_feedbackLabel->setWordWrap(true);
    m_feedbackLabel->setVisible(false);
    layout->addWidget(m_feedbackLabel);

    layout->addStretch();

    QHBoxLayout *btnBar = new QHBoxLayout();
    QPushButton *btnAbort = new QPushButton("В меню", page);
    connect(btnAbort, &QPushButton::clicked, this, &MainWindow::onBackToMenuClicked);

    m_btnSubmit = new QPushButton("Ответить", page);
    m_btnSubmit->setMinimumHeight(36);
    connect(m_btnSubmit, &QPushButton::clicked, this, &MainWindow::onSubmitAnswerClicked);

    m_btnNext = new QPushButton("Следующий вопрос ->", page);
    m_btnNext->setMinimumHeight(36);
    m_btnNext->setVisible(false);
    connect(m_btnNext, &QPushButton::clicked, this, &MainWindow::onNextQuestionClicked);

    btnBar->addWidget(btnAbort);
    btnBar->addStretch();
    btnBar->addWidget(m_btnSubmit);
    btnBar->addWidget(m_btnNext);
    layout->addLayout(btnBar);

    return page;
}

QWidget* MainWindow::createResultPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setSpacing(12);
    layout->setContentsMargins(25, 20, 25, 20);

    QLabel *title = new QLabel("<h2>\xD0\xA0" "езультаты тестирования</h2>", page);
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

    layout->addWidget(new QLabel("<b>\xD0\xA0" "азбор допущенных ошибок:</b>", page));
    m_mistakesEdit = new QTextEdit(page);
    m_mistakesEdit->setReadOnly(true);
    layout->addWidget(m_mistakesEdit);

    QPushButton *btnBack = new QPushButton("Вернуться в главное меню", page);
    btnBack->setMinimumHeight(40);
    connect(btnBack, &QPushButton::clicked, this, &MainWindow::onBackToMenuClicked);
    layout->addWidget(btnBack);

    return page;
}

void MainWindow::refreshMenuState() {
    int totalQ = m_db->getTotalQuestionsCount(-1);

    m_rulesLabel->setText(
        QString("• Общее количество вопросов в базе системы: <b>%1</b>.<br>"
                "• Система оценивания: за каждый правильный ответ начисляется от 1 до 2 баллов в зависимости от сложности.<br>"
                "• Надежность: прогресс автоматически сохраняется после каждого ответа. При закрытии программы тест можно продолжить.<br>"
                "• Выберите тему и режим ниже, чтобы приступить к проверке знаний.")
        .arg(totalQ)
    );

    m_categoryCombo->clear();
    m_categoryCombo->addItem("Все темы (Смешанный тест)", -1);
    QMap<int, QString> cats = m_db->getCategories();
    for (auto it = cats.begin(); it != cats.end(); ++it) {
        m_categoryCombo->addItem(it.value(), it.key());
    }

    m_btnResume->setVisible(m_db->hasSavedSession());
}

void MainWindow::onStartNewClicked() {
    int catId = m_categoryCombo->currentData().toInt();
    QuizMode mode = m_radioTraining->isChecked() ? ModeTraining : ModeExam;

    if (m_db->getTotalQuestionsCount(catId) == 0) {
        QMessageBox::warning(this, "Внимание", "В выбранной категории пока нет вопросов.");
        return;
    }

    m_timerLabel->setVisible(mode == ModeExam);
    m_engine->startNewQuiz(catId, mode, 600);
    m_stackedWidget->setCurrentIndex(1);
}

void MainWindow::onResumeClicked() {
    if (m_engine->resumeSavedQuiz()) {
        if (m_stackedWidget->currentIndex() != 2) {
            m_timerLabel->setVisible(m_engine->currentMode() == ModeExam);
            m_stackedWidget->setCurrentIndex(1);
        }
    } else {
        QMessageBox::information(this, "Информация", "Не удалось восстановить сессию.");
        refreshMenuState();
    }
}

void MainWindow::updateQuestionUI(const Question &q, int index, int total) {
    m_progressLabel->setText(QString("Вопрос %1 из %2").arg(index + 1).arg(total));
    m_categoryLabel->setText(QString("Тема: %1 (Баллов: %2)").arg(q.categoryName).arg(q.points));
    m_questionTextLabel->setText(q.text);

    if (q.codeSnippet.trimmed().isEmpty()) {
        m_codeEdit->setVisible(false);
    } else {
        m_codeEdit->setVisible(true);
        m_codeEdit->setPlainText(q.codeSnippet);
    }

    QLayoutItem *child = nullptr;
    while ((child = m_answersLayout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            QAbstractButton *btn = qobject_cast<QAbstractButton*>(child->widget());
            if (btn) {
                m_answersGroup->removeButton(btn);
            }
            delete child->widget();
        }
        delete child;
    }

    for (int i = 0; i < q.options.size(); ++i) {
        const AnswerOption &opt = q.options[i];
        QRadioButton *rb = new QRadioButton(opt.text, this);
                m_answersLayout->addWidget(rb);
                m_answersGroup->addButton(rb, opt.id);
            }

    m_feedbackLabel->setVisible(false);
    m_btnSubmit->setVisible(true);
    m_btnSubmit->setEnabled(true);
    m_btnNext->setVisible(false);
}
void MainWindow::onSubmitAnswerClicked() {
    int selectedId = m_answersGroup->checkedId();
    if (selectedId == -1) {
        QMessageBox::information(this, "Выбор ответа", "Пожалуйста, выберите один из вариантов ответа.");
        return;
    }

    m_btnSubmit->setEnabled(false);
    m_engine->submitAnswer(selectedId);
}

void MainWindow::showAnswerFeedback(bool isCorrect, int correctAnswerId, const QString &explanation) {
    Q_UNUSED(correctAnswerId);

    for (QAbstractButton *btn : m_answersGroup->buttons()) {
        btn->setEnabled(false);
    }

    if (isCorrect) {
        m_feedbackLabel->setStyleSheet("background-color: #dff0d8; color: #3c763d; padding: 10px; border-radius: 4px;");
        m_feedbackLabel->setText("<b>Верно!</b><br>" + explanation);
    } else {
        m_feedbackLabel->setStyleSheet("background-color: #f2dede; color: #a94442; padding: 10px; border-radius: 4px;");
        m_feedbackLabel->setText("<b>Неверно!</b><br>Пояснение: " + explanation);
    }

    m_feedbackLabel->setVisible(true);
    m_btnSubmit->setVisible(false);
    m_btnNext->setVisible(true);
}

void MainWindow::onNextQuestionClicked() {
    m_engine->nextQuestion();
}

void MainWindow::updateTimerUI(int secondsLeft) {
    int mins = secondsLeft / 60;
    int secs = secondsLeft % 60;
    m_timerLabel->setText(QString("Осталось: %1:%2")
                          .arg(mins, 2, 10, QChar('0'))
                          .arg(secs, 2, 10, QChar('0')));
}

void MainWindow::showResultsUI(const QuizResult &result) {
    m_resultSummaryLabel->setText(
        QString("Правильных ответов: %1 из %2  |  Набрано баллов: %3 из %4")
        .arg(result.correctCount)
        .arg(result.totalQuestions)
        .arg(result.earnedPoints)
        .arg(result.maxPoints)
    );

    m_recommendationsEdit->setPlainText(result.recommendations);

    QVector<Question> allQuestions = m_db->getQuestions(-1);
    QMap<int, Question> questionMap;
    for (int i = 0; i < allQuestions.size(); ++i) {
        questionMap.insert(allQuestions[i].id, allQuestions[i]);
    }

    QMap<int, UserAnswerRecord> answersMap;
    for (int i = 0; i < result.detailedAnswers.size(); ++i) {
        answersMap.insert(result.detailedAnswers[i].questionId, result.detailedAnswers[i]);
    }

    QString mistakesText;
    int errorNum = 1;

    for (int i = 0; i < result.questionIds.size(); ++i) {
        int qId = result.questionIds[i];
        if (!questionMap.contains(qId)) continue;
        const Question &q = questionMap[qId];

        QString rightAns;
        for (int j = 0; j < q.options.size(); ++j) {
            if (q.options[j].isCorrect) {
                rightAns = q.options[j].text;
                break;
            }
        }

        if (answersMap.contains(qId)) {
            const UserAnswerRecord &rec = answersMap[qId];
            if (!rec.isCorrect) {
                QString userAns;
                for (int j = 0; j < q.options.size(); ++j) {
                    if (q.options[j].id == rec.selectedAnswerId) {
                        userAns = q.options[j].text;
                        break;
                    }
                }
                mistakesText += QString("%1) Вопрос: %2\n   Ваш ответ: %3\n   Правильный ответ: %4\n   Пояснение: %5\n\n")
                                .arg(errorNum++)
                                .arg(q.text)
                                .arg(userAns)
                                .arg(rightAns)
                                .arg(q.explanation);
            }
        } else {
            mistakesText += QString("%1) Вопрос: %2\n   Ваш ответ: [Не дан ответ — истекло время]\n   Правильный ответ: %3\n   Пояснение: %4\n\n")
                            .arg(errorNum++)
                            .arg(q.text)
                            .arg(rightAns)
                            .arg(q.explanation);
        }
    }

    if (mistakesText.isEmpty()) {
        mistakesText = "Ошибок не найдено! Поздравляем!";
    }

    m_mistakesEdit->setPlainText(mistakesText);
    m_stackedWidget->setCurrentIndex(2);
}

void MainWindow::onBackToMenuClicked() {
    m_engine->saveStateOnExit();
    refreshMenuState();
    m_stackedWidget->setCurrentIndex(0);
}

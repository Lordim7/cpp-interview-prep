#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QComboBox>
#include <QRadioButton>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QLineEdit>
#include <QTableWidget>
#include <QDateEdit>
#include <QVBoxLayout>
#include <QButtonGroup>
#include "DatabaseManager.h"
#include "QuizEngine.h"

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onLoginClicked();
    void onLogoutClicked();

    void onStartNewClicked();
    void onResumeClicked();
    void onStudentStatsClicked();
    void onSubmitAnswerClicked();
    void onPrevQuestionClicked();
    void onNextQuestionClicked();
    void onFinishQuizClicked();
    void onBackToMenuClicked();

    void onAddStudentClicked();
    void onFilterStatsClicked();

    void updateQuestionUI(const Question &q, int index, int total);
    void showAnswerFeedback(bool isCorrect, int correctAnswerId, const QString &explanation);
    void updateTimerUI(int secondsLeft);
    void showResultsUI(const QuizResult &result);

private:
    Ui::MainWindow *ui;
    DatabaseManager *m_db;
    QuizEngine *m_engine;
    UserInfo m_currentUser;

    QStackedWidget *m_stackedWidget;

    QLineEdit *m_loginEdit;
    QLineEdit *m_passwordEdit;

    QLabel *m_studentWelcomeLabel;
    QLabel *m_rulesLabel;
    QComboBox *m_categoryCombo;
    QRadioButton *m_radioTraining;
    QRadioButton *m_radioExam;
    QPushButton *m_btnResume;

    QLabel *m_progressLabel;
    QLabel *m_categoryLabel;
    QLabel *m_timerLabel;
    QLabel *m_questionTextLabel;
    QTextEdit *m_codeEdit;
    QVBoxLayout *m_answersLayout;
    QButtonGroup *m_answersGroup;
    QLabel *m_feedbackLabel;
    QPushButton *m_btnPrev;
    QPushButton *m_btnSubmit;
    QPushButton *m_btnNext;
    QPushButton *m_btnFinish;

    QLabel *m_resultSummaryLabel;
    QTextEdit *m_recommendationsEdit;
    QTextEdit *m_mistakesEdit;

    QTableWidget *m_studentStatsTable;

    QComboBox *m_teacherStudentFilter;
    QDateEdit *m_teacherDateFrom;
    QDateEdit *m_teacherDateTo;
    QTableWidget *m_teacherStatsTable;
    QLineEdit *m_newStudentNameEdit;
    QLineEdit *m_newStudentLoginEdit;
    QLineEdit *m_newStudentPassEdit;
    QTableWidget *m_studentsListTable;

    void setupCustomUI();
    QWidget* createLoginPage();
    QWidget* createMenuPage();
    QWidget* createQuizPage();
    QWidget* createResultPage();
    QWidget* createStudentStatsPage();
    QWidget* createTeacherPage();

    void refreshMenuState();
    void refreshTeacherPanel();
    void loadTeacherStatsTable();
    void loadStudentsListTable();
};

#endif

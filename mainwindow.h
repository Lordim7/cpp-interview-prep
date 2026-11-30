#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QComboBox>
#include <QRadioButton>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QButtonGroup>
#include "DatabaseManager.h"
#include "QuizEngine.h"
#include <QCloseEvent>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onStartNewClicked();
    void onResumeClicked();
    void onSubmitAnswerClicked();
    void onNextQuestionClicked();
    void onBackToMenuClicked();

    void updateQuestionUI(const Question &q, int index, int total);
    void showAnswerFeedback(bool isCorrect, int correctAnswerId, const QString &explanation);
    void updateTimerUI(int secondsLeft);
    void showResultsUI(const QuizResult &result);

private:
    Ui::MainWindow *ui;

    DatabaseManager *m_db;
    QuizEngine *m_engine;

    QStackedWidget *m_stackedWidget;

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
    QPushButton *m_btnSubmit;
    QPushButton *m_btnNext;


    QLabel *m_resultSummaryLabel;
    QTextEdit *m_recommendationsEdit;
    QTextEdit *m_mistakesEdit;


    void setupCustomUI();
    QWidget* createMenuPage();
    QWidget* createQuizPage();
    QWidget* createResultPage();
    void refreshMenuState();
};

#endif

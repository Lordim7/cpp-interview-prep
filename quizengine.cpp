#include "quizengine.h"

QuizEngine::QuizEngine(DatabaseManager *dbManager, QObject *parent)
    : QObject(parent), m_db(dbManager) {
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &QuizEngine::onTimerTimeout);
}

void QuizEngine::startNewQuiz(int categoryId, QuizMode mode, int examDurationSeconds) {
    m_timer->stop();
    m_questions = m_db->getQuestions(categoryId);

    m_state = SessionState();
    m_state.hasActiveSession = true;
    m_state.mode = mode;
    m_state.categoryId = categoryId;
    m_state.currentIndex = 0;
    m_state.currentScore = 0;
    m_state.timeLeftSeconds = examDurationSeconds;

    for (int i = 0; i < m_questions.size(); ++i) {
        m_state.questionIds.append(m_questions[i].id);
    }

    if (m_questions.isEmpty()) return;

    m_db->saveSessionProgress(m_state);

    if (mode == ModeExam) {
        emit timerTick(m_state.timeLeftSeconds);
        m_timer->start();
    }

    emit questionChanged(m_questions[0],0, m_questions.size());
}

bool QuizEngine::resumeSavedQuiz() {
    if (!m_db->hasSavedSession()) return false;

    m_state = m_db->loadSavedSession();
    m_questions = m_db->getQuestionsByIds(m_state.questionIds);

    if (m_questions.isEmpty()) {
        m_db->clearSavedSession();
        return false;
    }

    if (m_state.currentIndex >= m_questions.size()) {
        finishQuiz();
        return true;
    }

    if (m_state.mode == ModeExam) {
        if (m_state.timeLeftSeconds <= 0) {
            finishQuiz();
            return true;
        }
        emit timerTick(m_state.timeLeftSeconds);
        m_timer->start();
    }

    emit questionChanged(m_questions[m_state.currentIndex], m_state.currentIndex, m_questions.size());
    return true;
}

void QuizEngine::saveStateOnExit() {
    if (m_state.hasActiveSession && m_state.currentIndex < m_questions.size()) {
        m_db->saveSessionProgress(m_state);
    }
}

void QuizEngine::submitAnswer(int selectedAnswerId) {
    if (m_state.currentIndex >= m_questions.size()) return;

    const Question &currentQ = m_questions[m_state.currentIndex];
    bool isCorrect = false;
    int correctOptionId = -1;

    for (int i = 0; i < currentQ.options.size(); ++i) {
        const AnswerOption &opt = currentQ.options[i];
        if (opt.isCorrect) {
            correctOptionId = opt.id;
            if (opt.id == selectedAnswerId) {
                isCorrect = true;
            }
        }
    }

    if (isCorrect) {
        m_state.currentScore += currentQ.points;
    }

    UserAnswerRecord record;
    record.questionId = currentQ.id;
    record.selectedAnswerId = selectedAnswerId;
    record.isCorrect = isCorrect;
    m_state.history.append(record);

    m_state.currentIndex++;
    m_db->saveSessionProgress(m_state);

    if (m_state.mode == ModeTraining) {
        emit answerChecked(isCorrect, correctOptionId, currentQ.explanation);
    } else {
        nextQuestion();
    }
}

void QuizEngine::nextQuestion() {
    if (m_state.currentIndex < m_questions.size()) {
        emit questionChanged(m_questions[m_state.currentIndex], m_state.currentIndex, m_questions.size());
    } else {
        finishQuiz();
    }
}

void QuizEngine::onTimerTimeout() {
    m_state.timeLeftSeconds--;
    emit timerTick(m_state.timeLeftSeconds);

    if (m_state.timeLeftSeconds <= 0) {
        m_timer->stop();
        finishQuiz();
    }
}

void QuizEngine::finishQuiz() {
    m_timer->stop();
    m_state.hasActiveSession = false;
    m_db->clearSavedSession();

    QuizResult res;
    res.totalQuestions = m_questions.size();
    res.earnedPoints = m_state.currentScore;
    res.questionIds = m_state.questionIds;
    res.detailedAnswers = m_state.history;
    res.correctCount = 0;
    res.maxPoints = 0;

    for (int i = 0; i < m_questions.size(); ++i) {
        res.maxPoints += m_questions[i].points;
    }
    for (int i = 0; i < m_state.history.size(); ++i) {
        if (m_state.history[i].isCorrect) res.correctCount++;
    }

    res.recommendations = generateRecommendations();
    m_db->saveFinalResult(res, m_state.mode);

    emit quizFinished(res);
}

QString QuizEngine::generateRecommendations() const {
    QMap<QString, int> errorsByCategory;

    for (int i = 0; i < m_state.history.size(); ++i) {
        const UserAnswerRecord &rec = m_state.history[i];
        if (!rec.isCorrect) {
            for (int j = 0; j < m_questions.size(); ++j) {
                if (m_questions[j].id == rec.questionId) {
                    errorsByCategory[m_questions[j].categoryName]++;
                    break;
                }
            }
        }
    }

    if (m_state.history.size() < m_questions.size()) {
        for (int i = m_state.history.size(); i < m_questions.size(); ++i) {
            errorsByCategory[m_questions[i].categoryName]++;
        }
    }

    if (errorsByCategory.isEmpty()) {
        return "Отличный результат! Ошибок не допущено, все темы усвоены уверенно.";
    }

    QString recText = "Рекомендуется повторить следующие темы:\n";
    for (auto it = errorsByCategory.begin(); it != errorsByCategory.end(); ++it) {
        recText += QString("• %1 (ошибок/пропусков: %2)\n").arg(it.key()).arg(it.value());
    }
    return recText;
}

Question QuizEngine::currentQuestion() const {
    if (m_state.currentIndex < m_questions.size()) {
        return m_questions[m_state.currentIndex];
    }
    return Question();
}

int QuizEngine::currentQuestionIndex() const { return m_state.currentIndex; }
int QuizEngine::totalQuestions() const { return m_questions.size(); }
QuizMode QuizEngine::currentMode() const { return m_state.mode; }

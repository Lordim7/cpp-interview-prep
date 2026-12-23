#include "QuizEngine.h"

QuizEngine::QuizEngine(DatabaseManager *dbManager, QObject *parent)
    : QObject(parent), m_db(dbManager)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &QuizEngine::onTimerTimeout);
}

void QuizEngine::startNewQuiz(int userId, int categoryId, const QString &categoryName, QuizMode mode, int examDurationSeconds)
{
    m_timer->stop();
    m_questions = m_db->getQuestions(categoryId);
    m_currentCategoryName = categoryName;

    m_state = SessionState();
    m_state.hasActiveSession = true;
    m_state.userId = userId;
    m_state.mode = mode;
    m_state.categoryId = categoryId;
    m_state.currentIndex = 0;
    m_state.currentScore = 0;
    m_state.timeLeftSeconds = examDurationSeconds;

    for (const Question &q : m_questions) {
        m_state.questionIds.append(q.id);
    }

    if (m_questions.isEmpty()) return;

    m_db->saveSessionProgress(m_state);

    if (mode == QuizMode::Exam) {
        emit timerTick(m_state.timeLeftSeconds);
        m_timer->start();
    }

    emit questionChanged(m_questions[0], 0, m_questions.size());
}

bool QuizEngine::resumeSavedQuiz(int userId)
{
    if (!m_db->hasSavedSession(userId)) return false;

    m_state = m_db->loadSavedSession(userId);
    m_questions = m_db->getQuestionsByIds(m_state.questionIds);

    if (m_questions.isEmpty()) {
        m_db->clearSavedSession(userId);
        return false;
    }

    if (m_state.currentIndex >= m_questions.size()) {
        m_state.currentIndex = m_questions.size() - 1;
    }

    if (m_state.categoryId == -1) {
        m_currentCategoryName = "Все темы";
    } else {
        QMap<int, QString> cats = m_db->getCategories();
        m_currentCategoryName = cats.value(m_state.categoryId, "Выбранная тема");
    }

    if (m_state.mode == QuizMode::Exam) {
        emit timerTick(m_state.timeLeftSeconds);
        m_timer->start();
    }

    emit questionChanged(m_questions[m_state.currentIndex], m_state.currentIndex, m_questions.size());
    return true;
}

void QuizEngine::submitAnswer(int selectedAnswerId)
{
    if (m_state.currentIndex >= m_questions.size()) return;

    const Question &currentQ = m_questions[m_state.currentIndex];
    bool isCorrect = false;
    int correctOptionId = -1;

    for (const AnswerOption &opt : currentQ.options) {
        if (opt.isCorrect) {
            correctOptionId = opt.id;
            if (opt.id == selectedAnswerId) {
                isCorrect = true;
            }
        }
    }

    bool updated = false;
    for (int i = 0; i < m_state.history.size(); ++i) {
        if (m_state.history[i].questionId == currentQ.id) {
            m_state.history[i].selectedAnswerId = selectedAnswerId;
            m_state.history[i].isCorrect = isCorrect;
            updated = true;
            break;
        }
    }

    if (!updated) {
        UserAnswerRecord record;
        record.questionId = currentQ.id;
        record.selectedAnswerId = selectedAnswerId;
        record.isCorrect = isCorrect;
        m_state.history.append(record);
    }

    recalculateScore();

    if (m_state.mode == QuizMode::Training) {
        m_db->saveSessionProgress(m_state);
        emit answerChecked(isCorrect, correctOptionId, currentQ.explanation);
    } else {
        if (m_state.currentIndex + 1 < m_questions.size()) {
            m_state.currentIndex++;
        }
        m_db->saveSessionProgress(m_state);
        emit questionChanged(m_questions[m_state.currentIndex], m_state.currentIndex, m_questions.size());
    }
}

void QuizEngine::nextQuestion()
{
    if (m_state.currentIndex + 1 < m_questions.size()) {
        m_state.currentIndex++;
        m_db->saveSessionProgress(m_state);
        emit questionChanged(m_questions[m_state.currentIndex], m_state.currentIndex, m_questions.size());
    }
}

void QuizEngine::prevQuestion()
{
    if (m_state.currentIndex > 0) {
        m_state.currentIndex--;
        m_db->saveSessionProgress(m_state);
        emit questionChanged(m_questions[m_state.currentIndex], m_state.currentIndex, m_questions.size());
    }
}

void QuizEngine::forceFinish()
{
    finishQuiz();
}

void QuizEngine::recalculateScore()
{
    int score = 0;
    for (const UserAnswerRecord &rec : m_state.history) {
        if (rec.isCorrect) {
            for (const Question &q : m_questions) {
                if (q.id == rec.questionId) {
                    score += q.points;
                    break;
                }
            }
        }
    }
    m_state.currentScore = score;
}

void QuizEngine::onTimerTimeout()
{
    m_state.timeLeftSeconds--;
    emit timerTick(m_state.timeLeftSeconds);

    if (m_state.timeLeftSeconds <= 0) {
        m_timer->stop();
        finishQuiz();
    }
}

void QuizEngine::finishQuiz()
{
    m_timer->stop();
    m_db->clearSavedSession(m_state.userId);
    recalculateScore();

    QVector<UserAnswerRecord> completeHistory;
    for (const Question &q : m_questions) {
        bool found = false;
        for (const UserAnswerRecord &rec : m_state.history) {
            if (rec.questionId == q.id) {
                completeHistory.append(rec);
                found = true;
                break;
            }
        }
        if (!found) {
            UserAnswerRecord emptyRec;
            emptyRec.questionId = q.id;
            emptyRec.selectedAnswerId = -1;
            emptyRec.isCorrect = false;
            completeHistory.append(emptyRec);
        }
    }
    m_state.history = completeHistory;

    QuizResult res;
    res.totalQuestions = m_questions.size();
    res.earnedPoints = m_state.currentScore;
    res.detailedAnswers = m_state.history;
    res.categoryName = m_currentCategoryName;
    res.correctCount = 0;
    res.maxPoints = 0;

    for (const Question &q : m_questions) {
        res.maxPoints += q.points;
    }

    for (const UserAnswerRecord &rec : m_state.history) {
        if (rec.isCorrect) res.correctCount++;
    }

    res.recommendations = generateRecommendations();
    m_db->saveFinalResult(m_state.userId, res, m_state.mode);

    emit quizFinished(res);
}

QString QuizEngine::generateRecommendations() const
{
    QMap<QString, int> errorsByCategory;

    for (const UserAnswerRecord &rec : m_state.history) {
        if (!rec.isCorrect) {
            for (const Question &q : m_questions) {
                if (q.id == rec.questionId) {
                    errorsByCategory[q.categoryName]++;
                    break;
                }
            }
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

Question QuizEngine::currentQuestion() const
{
    if (m_state.currentIndex < m_questions.size()) {
        return m_questions[m_state.currentIndex];
    }
    return Question();
}

int QuizEngine::currentQuestionIndex() const { return m_state.currentIndex; }
int QuizEngine::totalQuestions() const { return m_questions.size(); }
QuizMode QuizEngine::currentMode() const { return m_state.mode; }

int QuizEngine::savedAnswerForCurrentQuestion() const
{
    if (m_state.currentIndex >= m_questions.size()) return -1;
    int qId = m_questions[m_state.currentIndex].id;
    for (const UserAnswerRecord &rec : m_state.history) {
        if (rec.questionId == qId) {
            return rec.selectedAnswerId;
        }
    }
    return -1;
}

int QuizEngine::answeredCount() const
{
    return m_state.history.size();
}

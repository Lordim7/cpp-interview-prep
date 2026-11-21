/* Реализация `QuizEngine.cpp`
Этот класс управляет процессом тестирования, таймером и формированием персональных рекомендаций (пункт 1.2.3 ТЗ)*/

#include "QuizEngine.h"

QuizEngine::QuizEngine(DatabaseManager *dbManager, QObject *parent)
    : QObject(parent), m_db(dbManager) {
    m_timer = new QTimer(this);
    m_timer->setInterval(1000); // Тик раз в 1 секунду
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

    for (const Question &q : m_questions) {
        m_state.questionIds.append(q.id);
    }

    if (m_questions.isEmpty()) return;

    // Сразу сохраняем начальное состояние (п. 1.1.3 ТЗ)
    m_db->saveSessionProgress(m_state);

    if (mode == QuizMode::Exam) {
        emit timerTick(m_state.timeLeftSeconds);
        m_timer->start();
    }

    emit questionChanged(m_questions[0], 0, m_questions.size());
}

bool QuizEngine::resumeSavedQuiz() {
    if (!m_db->hasSavedSession()) return false;

    m_state = m_db->loadSavedSession();
    m_questions = m_db->getQuestionsByIds(m_state.questionIds);

    if (m_questions.isEmpty() || m_state.currentIndex >= m_questions.size()) {
        m_db->clearSavedSession();
        return false;
    }

    if (m_state.mode == QuizMode::Exam) {
        emit timerTick(m_state.timeLeftSeconds);
        m_timer->start();
    }

    emit questionChanged(m_questions[m_state.currentIndex], m_state.currentIndex, m_questions.size());
    return true;
}

void QuizEngine::submitAnswer(int selectedAnswerId) {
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

    if (isCorrect) {
        m_state.currentScore += currentQ.points;
    }

    // Записываем ответ в историю сессии
    UserAnswerRecord record;
    record.questionId = currentQ.id;
    record.selectedAnswerId = selectedAnswerId;
    record.isCorrect = isCorrect;
    m_state.history.append(record);

    // Сдвигаем индекс на следующий вопрос и АВТОСОХРАНЯЕМ прогресс (п. 1.1.3 ТЗ)
    m_state.currentIndex++;
    m_db->saveSessionProgress(m_state);

    // В тренировочном режиме отправляем результат проверки для показа пояснения
    if (m_state.mode == QuizMode::Training) {
        emit answerChecked(isCorrect, correctOptionId, currentQ.explanation);
    } else {
        // В экзаменационном режиме сразу переходим дальше без подсказок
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
    m_db->clearSavedSession(); // Тест завершен, автосохранение больше не нужно

    QuizResult res;
    res.totalQuestions = m_questions.size();
    res.earnedPoints = m_state.currentScore;
    res.detailedAnswers = m_state.history;
    res.correctCount = 0;
    res.maxPoints = 0;

    for (const Question &q : m_questions) {
        res.maxPoints += q.points;
    }
    for (const UserAnswerRecord &rec : m_state.history) {
        if (rec.isCorrect) res.correctCount++;
    }

    res.recommendations = generateRecommendations();
    m_db->saveFinalResult(res, m_state.mode);

    emit quizFinished(res);
}

QString QuizEngine::generateRecommendations() const {
    QMap<QString, int> errorsByCategory;

    // Подсчитываем ошибки по каждой теме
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

    // Учитываем неотвеченные вопросы (если в экзамене закончилось время)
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

#ifndef QUIZMODELS_H
#define QUIZMODELS_H

#include <QString>
#include <QVector>
#include <QMap>

// Р РµР¶РёРјС‹ СЂР°Р±РѕС‚С‹ РїРѕ Рї. 1.1.1 РўР—
enum class QuizMode {
    Training = 0, // РўСЂРµРЅРёСЂРѕРІРѕС‡РЅС‹Р№ (РїРѕРґСЃРєР°Р·РєРё, РїРѕСЏСЃРЅРµРЅРёСЏ)
    Exam = 1      // Р­РєР·Р°РјРµРЅР°С†РёРѕРЅРЅС‹Р№ (С‚Р°Р№РјРµСЂ, Р±РµР· РїРѕРґСЃРєР°Р·РѕРє)
};

// Р’Р°СЂРёР°РЅС‚ РѕС‚РІРµС‚Р°
struct AnswerOption {
    int id;
    QString text;
    bool isCorrect;
};

// Р’РѕРїСЂРѕСЃ
struct Question {
    int id;
    int categoryId;
    QString categoryName;
    QString text;
    QString codeSnippet;  // Р¤СЂР°РіРјРµРЅС‚ РєРѕРґР° РЅР° C++ (РјРѕР¶РµС‚ Р±С‹С‚СЊ РїСѓСЃС‚С‹Рј)
    QString explanation;  // РџРѕСЏСЃРЅРµРЅРёРµ РґР»СЏ С‚СЂРµРЅРёСЂРѕРІРѕС‡РЅРѕРіРѕ СЂРµР¶РёРјР°
    int points;           // Р’РµСЃ РІРѕРїСЂРѕСЃР° РІ Р±Р°Р»Р»Р°С…
    QVector<AnswerOption> options;
};

// Р—Р°РїРёСЃСЊ РѕР± РѕС‚РІРµС‚Рµ РїРѕР»СЊР·РѕРІР°С‚РµР»СЏ (РґР»СЏ СЂР°Р·Р±РѕСЂР° РѕС€РёР±РѕРє РІ РєРѕРЅС†Рµ)
struct UserAnswerRecord {
    int questionId;
    int selectedAnswerId;
    bool isCorrect;
};

// РЎРѕСЃС‚РѕСЏРЅРёРµ Р°РєС‚РёРІРЅРѕР№ СЃРµСЃСЃРёРё РґР»СЏ Р°РІС‚РѕСЃРѕС…СЂР°РЅРµРЅРёСЏ (Рї. 1.1.3 РўР—)
struct SessionState {
    bool hasActiveSession = false;
    QuizMode mode;
    int categoryId;             // -1 РµСЃР»Рё РІС‹Р±СЂР°РЅС‹ "Р’СЃРµ С‚РµРјС‹"
    QVector<int> questionIds;   // РџРѕСЂСЏРґРѕРє РІРѕРїСЂРѕСЃРѕРІ РІ С‚РµРєСѓС‰РµР№ РїРѕРїС‹С‚РєРµ
    int currentIndex = 0;
    int currentScore = 0;
    int timeLeftSeconds = 0;
    QVector<UserAnswerRecord> history;
};

// РС‚РѕРіРѕРІС‹Р№ РѕС‚С‡РµС‚ (Рї. 1.2.3 РўР—)
struct QuizResult {
    int correctCount;
    int totalQuestions;
    int earnedPoints;
    int maxPoints;
    QString recommendations;    // РўРµРєСЃС‚ СЂРµРєРѕРјРµРЅРґР°С†РёР№ РїРѕ СЃР»Р°Р±С‹Рј С‚РµРјР°Рј
    QVector<UserAnswerRecord> detailedAnswers;
};

#endif // QUIZMODELS_H

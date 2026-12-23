QT += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

INCLUDEPATH += include

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/DatabaseManager.cpp \
    src/QuizEngine.cpp

HEADERS += \
    include/mainwindow.h \
    include/DatabaseManager.h \
    include/QuizEngine.h \
    include/QuizModels.h

FORMS += \
    mainwindow.ui

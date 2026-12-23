cmake_minimum_required(VERSION 3.16)

project(CppQuizSystem VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

include_directories(include)

set(PROJECT_SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/DatabaseManager.cpp
    src/QuizEngine.cpp
    include/mainwindow.h
    include/DatabaseManager.h
    include/QuizEngine.h
    include/QuizModels.h
    mainwindow.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(CppQuizSystem
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
    qt_finalize_executable(CppQuizSystem)
else()
    add_executable(CppQuizSystem
        ${PROJECT_SOURCES}
    )
endif()

target_link_libraries(CppQuizSystem PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)

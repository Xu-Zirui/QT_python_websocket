QT       += core gui widgets network websockets

TARGET = qt_core
TEMPLATE = app

# The following define makes your compiled executable compatible with desktop Qt libraries.
# This makes it possible to compile a Qt project with `qmake` on a desktop computer.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code compile with more recent C++ standards.
# CONFIG += c++11
# CONFIG += c++14
# CONFIG += c++17
# CONFIG += c++20

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h

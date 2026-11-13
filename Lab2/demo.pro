QT += widgets testlib
CONFIG += console c++11
TARGET = EditorDemo
SOURCES += demo.cpp window.cpp codeedit.cpp textops.cpp
HEADERS += window.h codeedit.h textops.h
FORMS += window.ui

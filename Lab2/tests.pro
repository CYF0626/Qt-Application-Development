QT += widgets testlib
CONFIG += c++11 console testcase
TARGET = EditorTests
SOURCES += tests.cpp textops.cpp window.cpp codeedit.cpp
HEADERS += textops.h window.h codeedit.h
FORMS += window.ui

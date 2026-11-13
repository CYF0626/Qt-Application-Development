QT += widgets
CONFIG += c++11
win32-g++: QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
TARGET = SimpleEditor
SOURCES += main.cpp window.cpp codeedit.cpp textops.cpp
HEADERS += window.h codeedit.h textops.h
FORMS += window.ui

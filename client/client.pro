QT += core gui widgets network
CONFIG += c++11 release
CONFIG -= debug
TEMPLATE = app
TARGET = ChatClient
DESTDIR = $$PWD/../../build/bin
SOURCES += main.cpp ../common/serverworker.cpp ../common/chatwidgets.cpp
HEADERS += ../common/serverworker.h ../common/chatwidgets.h
win32:QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

QT += core gui widgets network
CONFIG += console c++11 release
CONFIG -= debug app_bundle
TEMPLATE = app
TARGET = GuiChecks
isEmpty(CHAT_SOURCE_PATH): CHAT_SOURCE_PATH = $$PWD/../common
SOURCES += gui_checks.cpp $$CHAT_SOURCE_PATH/chatwidgets.cpp $$CHAT_SOURCE_PATH/serverworker.cpp
HEADERS += $$CHAT_SOURCE_PATH/chatwidgets.h $$CHAT_SOURCE_PATH/serverworker.h
INCLUDEPATH += $$CHAT_SOURCE_PATH
win32:QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

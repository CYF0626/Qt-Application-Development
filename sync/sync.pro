QT += core
QT -= gui
CONFIG += console c++11 release
CONFIG -= app_bundle debug
TEMPLATE = app
TARGET = SemaphoreDemo
DESTDIR = $$PWD/../../build/bin
SOURCES += main.cpp

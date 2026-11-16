QT += core gui widgets network
CONFIG += c++11 warn_on
TARGET = ttm
TEMPLATE = app
win32: QT += serialport
SOURCES += src/main.cpp src/protocol.cpp src/seriallink.cpp src/hardware.cpp src/mainwindow.cpp
HEADERS += src/protocol.h src/seriallink.h src/hardware.h src/mainwindow.h
win32-msvc*: QMAKE_CXXFLAGS += /utf-8

SOURCES += src/networklink.cpp
HEADERS += src/networklink.h

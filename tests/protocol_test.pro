QT += core testlib
QT -= gui
CONFIG += console testcase c++11
TARGET = protocol_test
SOURCES += protocol_test.cpp ../src/protocol.cpp ../src/hardware.cpp
HEADERS += ../src/protocol.h ../src/hardware.h

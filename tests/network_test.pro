QT += core network testlib
QT -= gui
CONFIG += console testcase c++11
TARGET = network_test
SOURCES += network_test.cpp ../src/networklink.cpp
HEADERS += ../src/networklink.h

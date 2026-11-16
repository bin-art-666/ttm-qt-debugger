QT += core gui widgets network serialport testlib
CONFIG += console testcase c++11
TARGET = network_gui_test
SOURCES += network_gui_test.cpp ../src/mainwindow.cpp ../src/networklink.cpp ../src/seriallink.cpp ../src/protocol.cpp ../src/hardware.cpp
HEADERS += ../src/mainwindow.h ../src/networklink.h ../src/seriallink.h ../src/protocol.h ../src/hardware.h

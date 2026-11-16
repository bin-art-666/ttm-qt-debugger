QT += network core gui widgets serialport testlib
CONFIG += c++11 console testcase
TARGET = windows_serial_test
SOURCES += ../src/networklink.cpp windows_serial_test.cpp ../src/mainwindow.cpp ../src/protocol.cpp ../src/seriallink.cpp ../src/hardware.cpp
HEADERS += ../src/networklink.h ../src/mainwindow.h ../src/protocol.h ../src/seriallink.h ../src/hardware.h

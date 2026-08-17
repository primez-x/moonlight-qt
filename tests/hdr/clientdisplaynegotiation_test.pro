TEMPLATE = app
TARGET = tst_clientdisplaynegotiation
QT += testlib
QT -= gui
CONFIG += console testcase c++17
CONFIG -= app_bundle

SOURCES += \
    $$PWD/tst_clientdisplaynegotiation.cpp \
    $$PWD/../../app/backend/clientdisplaynegotiation.cpp

INCLUDEPATH += $$PWD/../../app

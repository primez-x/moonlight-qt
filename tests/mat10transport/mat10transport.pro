TEMPLATE = app
CONFIG += console c99
QT -= core gui
TARGET = tst_mat10transport
INCLUDEPATH += $$PWD/../../moonlight-common-c/moonlight-common-c/src
SOURCES += $$PWD/tst_mat10transport.c \
    $$PWD/../../moonlight-common-c/moonlight-common-c/src/Mat10Transport.c

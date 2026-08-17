TEMPLATE = app
TARGET = tst_session_connection_handoff
QT += core network
QT -= gui
CONFIG += console c++17
CONFIG -= app_bundle

SOURCES += \
    $$PWD/tst_session_connection_handoff.cpp \
    $$PWD/../../app/backend/nvaddress.cpp

INCLUDEPATH += $$PWD/../../app
INCLUDEPATH += $$PWD/../../moonlight-common-c/moonlight-common-c/src
win32 {
    INCLUDEPATH += $$PWD/../../libs/windows/include
    INCLUDEPATH += $$PWD/../../libs/windows/include/x64
    INCLUDEPATH += $$PWD/../../libs/windows/include/x64/SDL2
}

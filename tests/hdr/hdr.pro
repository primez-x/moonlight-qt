TEMPLATE = subdirs
CONFIG += ordered

SUBDIRS += capabilities negotiation handoff

capabilities.file = $$PWD/clientdisplaycapabilities_test.pro
negotiation.file = $$PWD/clientdisplaynegotiation_test.pro
handoff.file = $$PWD/session_connection_handoff_test.pro

win32:!winrt {
    SUBDIRS += windows
    windows.file = $$PWD/clientdisplaycapabilities_win_test.pro
}

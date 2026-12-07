QT       += core gui network widgets

TARGET   = ChatClient
TEMPLATE  = app

INCLUDEPATH += ../shared

SOURCES += \
    main.cpp \
    chatclient.cpp \
    ../shared/banner.cpp

HEADERS += \
    chatclient.h \
    ../shared/banner.h

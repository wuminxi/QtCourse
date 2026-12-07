QT       += core gui network widgets

TARGET   = ChatServer
TEMPLATE  = app

INCLUDEPATH += ../shared

SOURCES += \
    main.cpp \
    server.cpp \
    clienthandler.cpp \
    ../shared/banner.cpp

HEADERS += \
    server.h \
    clienthandler.h \
    ../shared/banner.h

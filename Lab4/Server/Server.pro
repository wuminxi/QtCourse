QT       += core gui network widgets

TARGET   = ChatServer
TEMPLATE  = app

SOURCES += \
    main.cpp \
    server.cpp \
    clienthandler.cpp

HEADERS += \
    server.h \
    clienthandler.h

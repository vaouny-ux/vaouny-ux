QT += core gui widgets

CONFIG += c++17
TARGET = OSChatGUI
TEMPLATE = app

INCLUDEPATH += . Common SocketChat SharedMemoryChat GUI

HEADERS += \
    Common/IChatSystem.h \
    SocketChat/SocketChat.h \
    SharedMemoryChat/SharedMemoryChat.h \
    GUI/MainWindow.h \
    GUI/ChatWorker.h \
    GUI/MessageBubbleWidget.h

SOURCES += \
    SocketChat/SocketChat.cpp \
    SharedMemoryChat/SharedMemoryChat.cpp \
    GUI/main.cpp \
    GUI/MainWindow.cpp \
    GUI/ChatWorker.cpp \
    GUI/MessageBubbleWidget.cpp

win32 {
    LIBS += -lws2_32
}

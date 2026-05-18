QT += core gui network multimedia multimediawidgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = MeetingClient
TEMPLATE = app

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += \
    src \
    src/common \
    src/models \
    src/network \
    src/services \
    src/media \
    src/ui

SOURCES += \
    src/main.cpp \
    src/common/appconfig.cpp \
    src/common/usersession.cpp \
    src/models/apitypes.cpp \
    src/network/apihttpclient.cpp \
    src/network/signalingclient.cpp \
    src/services/authservice.cpp \
    src/services/userservice.cpp \
    src/services/meetingservice.cpp \
    src/services/memberservice.cpp \
    src/services/chatservice.cpp \
    src/services/fileservice.cpp \
    src/services/voteservice.cpp \
    src/services/minutesservice.cpp \
    src/services/clientmonitorservice.cpp \
    src/services/adminservice.cpp \
    src/media/mediaclient.cpp \
    src/ui/loginwindow.cpp \
    src/ui/mainwindow.cpp \
    src/ui/meetingwindow.cpp \
    src/ui/adminwindow.cpp

HEADERS += \
    src/common/appconfig.h \
    src/common/usersession.h \
    src/models/apitypes.h \
    src/network/apihttpclient.h \
    src/network/signalingclient.h \
    src/services/authservice.h \
    src/services/userservice.h \
    src/services/meetingservice.h \
    src/services/memberservice.h \
    src/services/chatservice.h \
    src/services/fileservice.h \
    src/services/voteservice.h \
    src/services/minutesservice.h \
    src/services/clientmonitorservice.h \
    src/services/adminservice.h \
    src/media/mediaclient.h \
    src/ui/loginwindow.h \
    src/ui/mainwindow.h \
    src/ui/meetingwindow.h \
    src/ui/adminwindow.h

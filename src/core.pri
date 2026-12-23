# SPDX-License-Identifier: GPL-3.0-only
# The app's C++ logic, shared by the app and the unit tests (tests/tests.pro).
INCLUDEPATH += $$PWD

HEADERS += \
    $$PWD/http.h \
    $$PWD/settings.h \
    $$PWD/network.h \
    $$PWD/hls.h \
    $$PWD/hlsresolver.h \
    $$PWD/subtitles.h \
    $$PWD/channelmodel.h \
    $$PWD/mediathekmodel.h \
    $$PWD/database.h \
    $$PWD/showlistmodel.h \
    $$PWD/downloadmanager.h \
    $$PWD/showutil.h

SOURCES += \
    $$PWD/http.cpp \
    $$PWD/settings.cpp \
    $$PWD/network.cpp \
    $$PWD/hls.cpp \
    $$PWD/hlsresolver.cpp \
    $$PWD/subtitles.cpp \
    $$PWD/channelmodel.cpp \
    $$PWD/mediathekmodel.cpp \
    $$PWD/database.cpp \
    $$PWD/showlistmodel.cpp \
    $$PWD/downloadmanager.cpp \
    $$PWD/showutil.cpp

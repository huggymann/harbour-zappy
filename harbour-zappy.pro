# SPDX-License-Identifier: GPL-3.0-only
TARGET = harbour-zappy

VERSION = 0.2.0
DEFINES += APP_VERSION=\\\"$$VERSION\\\"

# id-based translations (qsTrId) like Jolla's apps; the base .ts holds the English (//% comments).
CONFIG += sailfishapp sailfishapp_i18n sailfishapp_i18n_idbased sailfishapp_i18n_unfinished c++14
QT += network sql xml concurrent

QMAKE_CXXFLAGS += -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wall -Wextra
QMAKE_LFLAGS += -Wl,-z,relro,-z,now

include(src/core.pri)
# GObject only (Harbour allows it, GStreamer not): src/playertuning.cpp
QMAKE_CXXFLAGS += $$system(pkg-config --cflags gobject-2.0)
LIBS += $$system(pkg-config --libs gobject-2.0)
HEADERS += src/playertuning.h
SOURCES += src/main.cpp src/playertuning.cpp

DISTFILES += \
    qml/harbour-zappy.qml \
    qml/cover/*.qml \
    qml/pages/*.qml \
    qml/components/*.qml \
    qml/components/*.js \
    rpm/harbour-zappy.spec \
    harbour-zappy.desktop

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172

data.files = data/channels.json
data.path = /usr/share/$${TARGET}/data
licenses.files = LICENSE THIRD-PARTY-NOTICES.txt
licenses.path = /usr/share/$${TARGET}/licenses
INSTALLS += data licenses

TRANSLATIONS += translations/harbour-zappy.ts \
    translations/harbour-zappy-de.ts

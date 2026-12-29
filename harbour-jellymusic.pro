TARGET = harbour-jellymusic

CONFIG += sailfishapp
CONFIG += sailfishapp_i18n
TRANSLATIONS += translations/harbour-jellymusic-en.ts
contains(CONFIG, jellymusic_debug): DEFINES += JELLYMUSIC_DEBUG
QT += network multimedia

HEADERS += \
    src/jellyfinclient.h \
    src/imagecache.h \
    src/downloads.h \
    src/rows.h \
    src/player.h

SOURCES += \
    src/main.cpp \
    src/jellyfinclient.cpp \
    src/imagecache.cpp \
    src/downloads.cpp \
    src/player.cpp

DISTFILES += \
    qml/harbour-jellymusic.qml \
    qml/cover/CoverPage.qml \
    qml/components/*.qml \
    qml/pages/*.qml \
    rpm/harbour-jellymusic.spec \
    rpm/harbour-jellymusic.changes \
    harbour-jellymusic.desktop

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172
CONFIG += link_pkgconfig
PKGCONFIG += sailfishapp sailfishsecrets
SOURCES += src/sessionstore.cpp src/secretbackend.cpp
HEADERS += src/sessionstore.h src/secretbackend.h

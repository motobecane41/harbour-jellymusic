QT += network multimedia

CONFIG += console c++14
INCLUDEPATH += ../src
HEADERS += ../src/player.h ../src/imagecache.h ../src/downloads.h ../src/jellyfinclient.h
SOURCES += ../src/player.cpp ../src/imagecache.cpp offline.cpp ../src/downloads.cpp ../src/jellyfinclient.cpp

contains(CONFIG, real_secrets) {
    CONFIG += link_pkgconfig
    PKGCONFIG += sailfishsecrets
    SOURCES += ../src/secretbackend.cpp
} else {
    DEFINES += MOCK_SECRETS
    SOURCES += mocksecrets.cpp
}
SOURCES += ../src/sessionstore.cpp
HEADERS += ../src/sessionstore.h

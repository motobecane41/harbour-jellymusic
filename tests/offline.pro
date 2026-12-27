QT += network multimedia

CONFIG += console c++14
INCLUDEPATH += ../src
HEADERS += ../src/player.h ../src/imagecache.h ../src/downloads.h ../src/jellyfinclient.h
SOURCES += ../src/player.cpp ../src/imagecache.cpp offline.cpp ../src/downloads.cpp ../src/jellyfinclient.cpp

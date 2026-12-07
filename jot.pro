QT += core gui qml quick quickcontrols2 dbus pdf

CONFIG += c++17 release
TARGET = jot
TEMPLATE = app

HEADERS += \
    src/annotations.h \
    src/annotationitem.h \
    src/annotationpainter.h \
    src/backend.h \
    src/exporter.h \
    src/filepicker.h \
    src/pageprovider.h \
    src/portalfilepicker.h \
    src/textlayout.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/annotationitem.cpp \
    src/annotationpainter.cpp \
    src/backend.cpp \
    src/exporter.cpp \
    src/main.cpp \
    src/pageprovider.cpp \
    src/portalfilepicker.cpp \
    src/textlayout.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc

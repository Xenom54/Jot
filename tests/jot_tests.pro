QT += core gui quick quickcontrols2 testlib pdf
CONFIG += c++17 testcase
TARGET = jot_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += \
    ../src/annotations.h \
    ../src/annotationitem.h \
    ../src/annotationpainter.h \
    ../src/backend.h \
    ../src/exporter.h \
    ../src/filepicker.h \
    ../src/pageprovider.h \
    ../src/textlayout.h \
    ../src/theme.h \
    ../src/translator.h

SOURCES += \
    jot_tests.cpp \
    ../src/annotationitem.cpp \
    ../src/annotationpainter.cpp \
    ../src/backend.cpp \
    ../src/exporter.cpp \
    ../src/pageprovider.cpp \
    ../src/textlayout.cpp \
    ../src/theme.cpp \
    ../src/translator.cpp

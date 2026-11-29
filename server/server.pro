QT += core widgets network

CONFIG += c++17
TARGET = ClockServer
TEMPLATE = app

INCLUDEPATH += $$PWD/../common
DEPENDPATH  += $$PWD/../common

# --- линковка статической библиотеки common ---
# На Windows при сборке debug_and_release библиотека лежит в
# common/debug или common/release, на unix — прямо в common/.
win32:CONFIG(release, debug|release): \
    LIBS += -L$$OUT_PWD/../common/release/ -lcommon
else:win32:CONFIG(debug, debug|release): \
    LIBS += -L$$OUT_PWD/../common/debug/ -lcommon
else:unix: \
    LIBS += -L$$OUT_PWD/../common/ -lcommon

win32:CONFIG(release, debug|release): \
    PRE_TARGETDEPS += $$OUT_PWD/../common/release/$${QMAKE_PREFIX_STATICLIB}common.$${QMAKE_EXTENSION_STATICLIB}
else:win32:CONFIG(debug, debug|release): \
    PRE_TARGETDEPS += $$OUT_PWD/../common/debug/$${QMAKE_PREFIX_STATICLIB}common.$${QMAKE_EXTENSION_STATICLIB}
else:unix: \
    PRE_TARGETDEPS += $$OUT_PWD/../common/$${QMAKE_PREFIX_STATICLIB}common.$${QMAKE_EXTENSION_STATICLIB}

SOURCES += \
    main.cpp \
    serverwindow.cpp

HEADERS += \
    serverwindow.h

FORMS += \
    serverwindow.ui
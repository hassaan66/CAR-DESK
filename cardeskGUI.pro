QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

QMAKE_CFLAGS_WARN_OFF += -Wno-unused-parameter

INCLUDEPATH += $$PWD/backend $$PWD/backend/sqlite

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    backend/showroom_backend.cpp \
    backend/sqlite/sqlite3.c

HEADERS += \
    mainwindow.h \
    backend/showroom_backend.h \
    backend/sqlite/sqlite3.h

FORMS += \
    mainwindow.ui

# Windows application icon (.ico file placed next to cardeskGUI.pro)
win32 {
    RC_ICONS = $$PWD/app_icon.ico
}

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
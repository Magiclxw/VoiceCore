QT += widgets network

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    src/core/envconfig.cpp \
    src/core/keyaction.cpp \
    src/core/hidmanager.cpp \
    src/core/macrorecorder.cpp \
    src/core/voicecommanddata.cpp \
    src/protocol/hidprotocol.cpp \
    src/widgets/devicepanel.cpp \
    src/widgets/autoclickdialog.cpp \
    src/widgets/keyconfigwidget.cpp \
    src/widgets/loadingwindow.cpp \
    src/widgets/macroeditor.cpp \
    src/widgets/devicestatuswidget.cpp \
    src/widgets/screenpicker.cpp \
    src/widgets/recordedmacroeditor.cpp \
    src/widgets/voiceactiondialog.cpp \
    src/widgets/voicecommandwidget.cpp \
    src/widgets/voicemodedialog.cpp \
    src/widgets/cloudbuilddialog.cpp

HEADERS += \
    mainwindow.h \
    src/core/envconfig.h \
    src/core/keyaction.h \
    src/core/hidmanager.h \
    src/core/macrorecorder.h \
    src/protocol/hidprotocol.h \
    src/widgets/devicepanel.h \
    src/widgets/autoclickdialog.h \
    src/widgets/keyconfigwidget.h \
    src/widgets/loadingwindow.h \
    src/widgets/macroeditor.h \
    src/widgets/devicestatuswidget.h \
    src/widgets/screenpicker.h \
    src/widgets/recordedmacroeditor.h \
    src/widgets/voiceactiondialog.h \
    src/widgets/voicecommandwidget.h \
    src/widgets/voicemodedialog.h \
    src/core/voicecommanddata.h \
    src/widgets/cloudbuilddialog.h

# hidapi
win32: LIBS += -L$$PWD/lib -lhidapi -luser32
unix:  LIBS += -L$$PWD/lib -lhidapi

INCLUDEPATH += $$PWD
DEPENDPATH += $$PWD

RESOURCES += \
    res.qrc

RC_ICONS = res/icon.ico

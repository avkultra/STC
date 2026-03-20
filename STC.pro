QT += core gui sql concurrent widgets

greaterThan(QT_MAJOR_VERSION, 4) : QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    Controller/datacontroller.cpp \
    Database/database.cpp \
    ProgressDialog/progressdlg.cpp \
    main.cpp \
    mainwindow.cpp \
    Model\tabledatamodel.cpp

HEADERS += \
    Controller/datacontroller.h \
    Database/database.h \
    ProgressDialog/progressdlg.h \
    Util/parser.h \
    mainwindow.h \
    Model\tabledatamodel.h


FORMS += \
    mainwindow.ui

TRANSLATIONS += \
    STC_ru_RU.ts
CONFIG += lrelease
CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    TestFolder/atom.xml \
    TestFolder/notepad++.xml \
    TestFolder/notepad.xml \
    TestFolder/sublime.json \
    TestFolder/vim.json \
    TestFolder/vscode.json \
    test files/test_data.json \
    test files/test_data.xml

!include("../Common/retroshare_plugin.pri"): error("Could not include file ../Common/retroshare_plugin.pri")
!include("../../libretroshare/src/use_libretroshare.pri"):error("Including")

############################ RetroPaint own version #################################
# Version numbers are in retropaint_version.h.in; the git commit is read here.
RETROPAINT_GIT_REV = 0000000
exists($$PWD/.git/HEAD) {
	RETROPAINT_GIT_SHA = $$cat($$PWD/.git/HEAD)
	contains(RETROPAINT_GIT_SHA, "ref:"): RETROPAINT_GIT_SHA = $$cat($$PWD/.git/$$last(RETROPAINT_GIT_SHA))
	!isEmpty(RETROPAINT_GIT_SHA): RETROPAINT_GIT_REV = $$str_member($$RETROPAINT_GIT_SHA, 0, 6)
	# re-run qmake on the next "make" after a commit, pull or checkout
	QMAKE_INTERNAL_INCLUDED_FILES += $$PWD/.git/HEAD $$PWD/.git/logs/HEAD
}
QMAKE_SUBSTITUTES += retropaint_version.h.in
INCLUDEPATH += $$OUT_PWD
INCLUDEPATH += canvas gui tools

CONFIG += qt uic qrc resources
TARGET = RetroPaint

greaterThan(QT_MAJOR_VERSION, 4) {
	# Qt 5
	QT += widgets
}

QT += core gui

INCLUDEPATH += ../../retroshare-gui/src/temp/ui------------------------------------------

L#IBS += -lopengl32

# The following define makes your compiler emit warnings if you use
# any feature of Qt which as been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0


SOURCES += \
    paintchatplugin.cpp \
    canvas/layer.cpp \
    canvas/paintarea.cpp \
    canvas/paintwidget.cpp \
    canvas/selection.cpp \
    gui/colorlabel.cpp \
    gui/colorpalette.cpp \
    gui/layerslist.cpp \
    gui/mainwindow.cpp \
    gui/newimagedialog.cpp \
    gui/optionsbar.cpp \
    gui/paintchatpopupchatdialog.cpp \
    gui/resizedialog.cpp \
    gui/shapemenu.cpp \
    gui/textdialog.cpp \
    gui/zoomslider.cpp \
    tools/arrowtool.cpp \
    tools/brushtool.cpp \
    tools/colorpickertool.cpp \
    tools/ellipsetool.cpp \
    tools/erasertool.cpp \
    tools/floodfilltool.cpp \
    tools/linetool.cpp \
    tools/rectangletool.cpp \
    tools/shapes.cpp \
    tools/shapetool.cpp \
    tools/spraytool.cpp \
    tools/texttool.cpp

HEADERS += \
    paintchatplugin.h \
    canvas/layer.h \
    canvas/paintarea.h \
    canvas/paintwidget.h \
    canvas/selection.h \
    gui/colorlabel.h \
    gui/colorpalette.h \
    gui/layerslist.h \
    gui/mainwindow.h \
    gui/newimagedialog.h \
    gui/optionsbar.h \
    gui/paintchatpopupchatdialog.h \
    gui/resizedialog.h \
    gui/shapemenu.h \
    gui/textdialog.h \
    gui/zoomslider.h \
    tools/arrowtool.h \
    tools/brushtool.h \
    tools/colorpickertool.h \
    tools/ellipsetool.h \
    tools/erasertool.h \
    tools/floodfilltool.h \
    tools/linetool.h \
    tools/paintevent.h \
    tools/painttool.h \
    tools/rectangletool.h \
    tools/selecttool.h \
    tools/shapes.h \
    tools/shapetool.h \
    tools/spraytool.h \
    tools/texttool.h

FORMS += \
    gui/layerslist.ui \
    gui/mainwindow.ui \
    gui/newimagedialog.ui \
    gui/optionsbar.ui \
    gui/resizedialog.ui \
    gui/textdialog.ui \
    gui/zoomslider.ui


RESOURCES += \
    resources.qrc



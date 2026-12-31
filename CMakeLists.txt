# plugins/RetroPaint/CMakeLists.txt
#
# CMake build of the RetroPaint plugin (the twin of RetroPaint.pro; keep the file
# lists of both in sync). Works from the RetroShare super-project
# (add_subdirectory(RetroPaint) in plugins/CMakeLists.txt) and standalone:
#
#   cmake -S plugins/RetroPaint -B build-RetroPaint
#   cmake --build build-RetroPaint

cmake_minimum_required(VERSION 3.18)
project(RetroPaintPlugin LANGUAGES CXX)

if(NOT DEFINED QT_VERSION_MAJOR)
    find_package(Qt6 QUIET COMPONENTS Core)
    if(Qt6_FOUND)
        set(QT_VERSION_MAJOR 6)
    else()
        find_package(Qt5 COMPONENTS Core REQUIRED)
        set(QT_VERSION_MAJOR 5)
    endif()
endif()
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Gui Widgets REQUIRED)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# main.cpp (the standalone paint program) and painter.cpp are not part of the
# plugin, as in RetroPaint.pro.
add_library(RetroPaint MODULE
    paintchatplugin.cpp
    paintchatplugin.h

    canvas/layer.cpp
    canvas/layer.h
    canvas/paintarea.cpp
    canvas/paintarea.h
    canvas/paintwidget.cpp
    canvas/paintwidget.h
    canvas/selection.cpp
    canvas/selection.h

    gui/colorlabel.cpp
    gui/colorlabel.h
    gui/colorpalette.cpp
    gui/colorpalette.h
    gui/layerslist.cpp
    gui/layerslist.h
    gui/layerslist.ui
    gui/mainwindow.cpp
    gui/mainwindow.h
    gui/mainwindow.ui
    gui/newimagedialog.cpp
    gui/newimagedialog.h
    gui/newimagedialog.ui
    gui/optionsbar.cpp
    gui/optionsbar.h
    gui/optionsbar.ui
    gui/paintchatpopupchatdialog.cpp
    gui/paintchatpopupchatdialog.h
    gui/resizedialog.cpp
    gui/resizedialog.h
    gui/resizedialog.ui
    gui/shapemenu.cpp
    gui/shapemenu.h
    gui/textdialog.cpp
    gui/textdialog.h
    gui/textdialog.ui
    gui/zoomslider.cpp
    gui/zoomslider.h
    gui/zoomslider.ui

    tools/arrowtool.cpp
    tools/arrowtool.h
    tools/brushtool.cpp
    tools/brushtool.h
    tools/colorpickertool.cpp
    tools/colorpickertool.h
    tools/ellipsetool.cpp
    tools/ellipsetool.h
    tools/erasertool.cpp
    tools/erasertool.h
    tools/floodfilltool.cpp
    tools/floodfilltool.h
    tools/linetool.cpp
    tools/linetool.h
    tools/paintevent.h
    tools/painttool.h
    tools/rectangletool.cpp
    tools/rectangletool.h
    tools/selecttool.h
    tools/shapes.cpp
    tools/shapes.h
    tools/shapetool.cpp
    tools/shapetool.h
    tools/spraytool.cpp
    tools/spraytool.h
    tools/texttool.cpp
    tools/texttool.h

    resources.qrc
)

# --- RetroPaint own version (numbers in retropaint_version.h.in) -------------------
set(RETROPAINT_GIT_REV 0000000)
find_package(Git QUIET)
if(GIT_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git/HEAD")
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
                    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                    OUTPUT_VARIABLE RETROPAINT_GIT_HEAD OUTPUT_STRIP_TRAILING_WHITESPACE
                    ERROR_QUIET)
    # Git may refuse the folder (a clone owned by another user): the default stays.
    # Seven digits exactly: the number has to fit an int.
    if(RETROPAINT_GIT_HEAD MATCHES "^[0-9a-f]+$")
        string(SUBSTRING "${RETROPAINT_GIT_HEAD}" 0 7 RETROPAINT_GIT_REV)
    endif()
    # re-run CMake after a commit, pull or checkout
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                 "${CMAKE_CURRENT_SOURCE_DIR}/.git/HEAD" "${CMAKE_CURRENT_SOURCE_DIR}/.git/logs/HEAD")
endif()
# The template uses qmake's $$RETROPAINT_GIT_REV syntax
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/retropaint_version.h.in" RETROPAINT_VERSION_H)
string(REPLACE "$$RETROPAINT_GIT_REV" "${RETROPAINT_GIT_REV}" RETROPAINT_VERSION_H "${RETROPAINT_VERSION_H}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/retropaint_version.h.tmp" "${RETROPAINT_VERSION_H}")
configure_file("${CMAKE_CURRENT_BINARY_DIR}/retropaint_version.h.tmp"
               "${CMAKE_CURRENT_BINARY_DIR}/retropaint_version.h" COPYONLY)

set_target_properties(RetroPaint PROPERTIES
    PREFIX "lib"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
)

# Resolve the RetroShare super-project root so this file works both from the
# super-project (add_subdirectory) and standalone (cmake run in this dir),
# as long as the plugin lives in <root>/plugins/RetroPaint.
get_filename_component(RS_SUPERPROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

if(WIN32)
    target_compile_definitions(RetroPaint PRIVATE WINDOWS_SYS)

    # A Windows DLL has to resolve every symbol at link time, so it links
    # against RetroShare itself: the CMake targets in the super-project, or the
    # import libraries of a RetroShare build tree when standalone (MinGW writes
    # libretroshare.dll.a and libretroshare-gui.dll.a).
    if(TARGET retroshare AND TARGET retroshare-gui)
        target_link_libraries(RetroPaint PRIVATE retroshare retroshare-gui)
    else()
        set(RS_BUILD_DIR "${RS_SUPERPROJECT_ROOT}/Build-cmake" CACHE PATH
            "RetroShare build directory to link against when building standalone")

        find_library(RS_LIBRETROSHARE_IMPLIB NAMES retroshare
                     HINTS "${RS_BUILD_DIR}/libretroshare" NO_DEFAULT_PATH)
        find_library(RS_GUI_IMPLIB NAMES retroshare-gui
                     HINTS "${RS_BUILD_DIR}/retroshare-gui" NO_DEFAULT_PATH)

        if(NOT RS_LIBRETROSHARE_IMPLIB OR NOT RS_GUI_IMPLIB)
            message(FATAL_ERROR
                "Standalone Windows build needs the import libraries of a built "
                "RetroShare. Looked in ${RS_BUILD_DIR} for libretroshare.dll.a and "
                "libretroshare-gui.dll.a. Build RetroShare first, or point "
                "-DRS_BUILD_DIR=<its build directory> at it.")
        endif()

        message(STATUS "RetroPaint: standalone Windows link against ${RS_BUILD_DIR}")
        target_link_libraries(RetroPaint PRIVATE
            "${RS_LIBRETROSHARE_IMPLIB}" "${RS_GUI_IMPLIB}")
    endif()
elseif(NOT APPLE)
    # RetroPaint and the RetroShare GUI both have a class named MainWindow. On ELF
    # the symbols of the executable win, so the plugin would use the vtable of
    # RetroShare's MainWindow; -Bsymbolic makes it use its own.
    target_link_options(RetroPaint PRIVATE "LINKER:-Bsymbolic")
endif()

target_link_libraries(RetroPaint PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
)

target_compile_definitions(RetroPaint PRIVATE RS_NO_WARN_DEPRECATED)

# Must match the host build: RS_USE_CALENDAR adds a member to RsPlugInInterfaces
# (retroshare/rsplugin.h). ON by default, like libretroshare.
option(RS_USE_CALENDAR "Build against a RetroShare with the GXS Calendar service (default in CMake builds)" ON)
if(RS_USE_CALENDAR)
    target_compile_definitions(RetroPaint PRIVATE RS_USE_CALENDAR)
endif()

target_compile_options(RetroPaint PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall;-Wextra;-Wno-deprecated-declarations>
    $<$<AND:$<CXX_COMPILER_ID:GNU>,$<VERSION_GREATER_EQUAL:$<CXX_COMPILER_VERSION>,15>>:-Wno-template-body>
)

if(RS_DEVELOPMENT_BUILD)
    target_compile_options(RetroPaint PRIVATE $<$<CXX_COMPILER_ID:GNU>:-g;-O0>)
endif()

# Not retroshare-gui/src/gui: its MainWindow.h is the same file name as our
# mainwindow.h on Windows.
target_include_directories(RetroPaint PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/canvas
    ${CMAKE_CURRENT_SOURCE_DIR}/gui
    ${CMAKE_CURRENT_SOURCE_DIR}/tools
    ${CMAKE_CURRENT_BINARY_DIR}   # generated retropaint_version.h
    ${RS_SUPERPROJECT_ROOT}/libretroshare/src
    ${RS_SUPERPROJECT_ROOT}/retroshare-gui/src
    ${RS_SUPERPROJECT_ROOT}/supportlibs/rapidjson/include
)

install(TARGETS RetroPaint DESTINATION lib/retroshare/plugins)

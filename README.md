# RetroPaint

![RetroPaint with the GNU head opened](RetroPaint.png)

Simple graphics editor using Qt 5 library.

Based on QtPaint by [SillyLossy](https://github.com/SillyLossy) (2017, LGPL v3 or later),
modified by the RetroShare Team as a RetroShare plugin.

Features:

- Tools: brush, spray, eraser, flood fill, color picker, text, line, arrow,
  rectangle and ellipse (hold Shift for straight lines, squares and circles)
- Shapes: polygons, stars, arrows, speech bubbles and symbols
- Select tool: move, resize, copy, cut, delete or crop an area
- Shapes, lines, text and pasted images can be moved and resized until you click
  somewhere else
- Undo and redo
- Brush size: list, own number, or the + and - keys
- Color palette: left click sets the stroke color, right click the fill color
- Layers, rotate, flip, zoom
- Open, save, copy and paste images

Uses icons from [Oxygen theme](https://github.com/KDE/oxygen-icons5/) by The Oxygen Team (LGPL v3).

The RetroPaint logo (`icons/app.png`, `icons/retropaint-logo-palette.svg`) is
Copyright (C) 2026 RetroShare Team, licensed under the GPL v3 or later.

# RetroPaint plugin for RetroShare chat rooms

Adds a paint button to the chat bar of RetroShare chat rooms.

## Source code

| Folder | Content |
|--------|---------|
| `canvas/` | the picture: drawing area, layers, selection, undo |
| `gui/` | window, dialogs, bars and the button in the chat (`.ui` files for Qt Designer) |
| `tools/` | the painting tools and shapes |
| `icons/` | icons and logo |

A new tool is a class based on `tools/painttool.h`. Add it to the list in
`canvas/paintarea.h`, and a button to `gui/mainwindow.ui` whose property
`paintTool` is the icon name of the tool.

## Build

Clone RetroPaint into the `plugins` folder of the RetroShare source tree:

```bash
cd RetroShare/plugins
git clone https://github.com/RetroShare/RetroPaint.git
```

On Windows, run the commands below in the MSYS2 MinGW 64-bit shell. The plugin
links against RetroShare there, so build RetroShare first, with the same build
system (qmake or CMake) as the plugin.

### qmake

```bash
cd RetroShare/plugins/RetroPaint
qmake
make              # Windows: mingw32-make
```

The plugin is `lib/RetroPaint.dll` on Windows and `libRetroPaint.so` on Linux.

### CMake, plugin only

Run this in the RetroShare folder:

```bash
cmake -G Ninja -S plugins/RetroPaint -B build-RetroPaint -DQT_VERSION_MAJOR=5
cmake --build build-RetroPaint
```

The plugin is `build-RetroPaint/plugins/libRetroPaint.dll` on Windows and
`build-RetroPaint/plugins/libRetroPaint.so` on Linux.

- `QT_VERSION_MAJOR` must be the Qt version RetroShare was built with.
- On Windows, the RetroShare build is expected in `RetroShare/Build-cmake`. Add
  `-DRS_BUILD_DIR=<path>` if it is somewhere else.
- If you built with qmake before, delete `retropaint_version.h` in the RetroPaint
  folder first. Otherwise the plugin can report an old commit.

### CMake, together with RetroShare

Add this line to `RetroShare/plugins/CMakeLists.txt`, inside `if(RS_GUI)`:

```cmake
add_subdirectory(RetroPaint)
```

Then configure RetroShare with `-DRS_PLUGINS=ON`, as described in its
`BUILD-cmake.md`. The plugin ends up in `Build-cmake/plugins/`.

## Install

1. Copy the plugin into the `extensions6` folder of RetroShare:
   - Windows: `%APPDATA%\RetroShare\extensions6`, or `Data\extensions6` for the
     portable version
   - Linux: `~/.retroshare/extensions6`
2. Delete `QtPaint.dll`, `libQtPaint.dll` or `libQtPaint.so` there if you used
   the plugin under its old name, QtPaint.
3. Keep only one copy there. qmake names the file `RetroPaint.dll` and CMake names
   it `libRetroPaint.dll`, so a new build may not replace the old one.
4. Restart RetroShare and enable RetroPaint in the plugin settings if asked.
5. Open a chat room and click the paint button in the chat bar.

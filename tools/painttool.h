/*
Copyright 2017 SillyLossy.
This program is free software; you can redistribute it and/or
modify it under the terms of the Lesser GNU General Public License
as published by the Free Software Foundation; either version 3
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the Lesser GNU General Public License for more details.
You should have received a copy of the Lesser GNU General Public License
along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef PAINTTOOL_H
#define PAINTTOOL_H

#include "paintevent.h"

class PaintArea;
class LineTool;

class PaintTool {
public:
    virtual const QString toolName() = 0;
    virtual const QString iconName() = 0;
    virtual void onMousePress(PaintEvent*) = 0;
    virtual void onMouseRelease(PaintEvent*) = 0;
    virtual void onMouseMove(PaintEvent*) = 0;
    // Diameter of the circle shown at the mouse, in pixels of the picture.
    // 0 for tools that do not use the brush size.
    virtual int cursorSize(int penWidth) const { return penWidth; }
    // Not null for tools that draw a shape from one point to another. The
    // shape can be moved and resized until something else is clicked.
    virtual LineTool* shapeTool() { return nullptr; }
    // True for the tool that selects an area
    virtual bool marksArea() const { return false; }
};

#endif // PAINTTOOL_H

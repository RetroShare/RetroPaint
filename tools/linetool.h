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

#ifndef LINETOOL_H
#define LINETOOL_H

#include "painttool.h"

class LineTool : public PaintTool {
public:
    // PaintTool interface
public:
    virtual const QString toolName() override;
    virtual const QString iconName() override;
    virtual void onMousePress(PaintEvent*) override;
    virtual void onMouseRelease(PaintEvent*) override;
    virtual void onMouseMove(PaintEvent*) override;
    virtual LineTool* shapeTool() override { return this; }

    // True if the shape is a line between the points and not the frame
    virtual bool isLine() const { return true; }
    QPoint shapeStart() const { return m_originPoint; }
    // End of the shape for this mouse position, see endPoint()
    virtual QPoint shapeEnd(const PaintEvent* event) const { return endPoint(event); }
    // Paints the shape again, from start to the current point of the event.
    // temporary: on the tool layer
    void paintShape(PaintEvent* event, const QPoint& start, bool temporary);
protected:
    QPoint m_originPoint;
    virtual void paint(PaintEvent* event, bool temporary);
    void clearToolLayer(QPixmap*);
    // Where the shape ends. With Shift, lines snap to 45 degrees and
    // rectangles and ellipses become squares and circles.
    QPoint endPoint(const PaintEvent* event) const;
    QPoint squareEndPoint(const PaintEvent* event) const;
};

#endif // LINETOOL_H

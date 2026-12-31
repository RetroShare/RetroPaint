/*******************************************************************************
 * selection.h                                                                 *
 *                                                                             *
 * Copyright (C) 2026 Retroshare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as              *
 * published by the Free Software Foundation, either version 3 of the          *
 * License, or (at your option) any later version.                             *
 *                                                                             *
 * This program is distributed in the hope that it will be useful,             *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of              *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the                *
 * GNU Affero General Public License for more details.                         *
 *                                                                             *
 * You should have received a copy of the GNU Affero General Public License    *
 * along with this program. If not, see <https://www.gnu.org/licenses/>.       *
 *                                                                             *
 *******************************************************************************/


#ifndef SELECTION_H
#define SELECTION_H

#include <QImage>
#include <QPoint>
#include <QRectF>
#include <QVector>

class LineTool;

// The marked area or object that can be moved and resized with the mouse. It
// only does the geometry, PaintArea paints it. All positions are pixels of the
// picture.
class Selection {
public:
    enum Kind {
        NONE,
        AREA,  // marked area, the picture is not changed yet
        IMAGE, // floating image: moved area, pasted image or text
        SHAPE  // shape of a tool, painted new at every size
    };
    // Part under the mouse, or the number of a handle
    enum Part { OUTSIDE = -2, INSIDE = -1 };

    Kind kind() const { return m_kind; }
    void clear();
    void setArea(const QRect& rect);
    void setImage(const QImage& image, const QRect& rect);
    // Turns the area into a floating image, a drag that already started goes on
    void liftArea(const QImage& image);
    void setShape(LineTool* tool, const QPoint& start, const QPoint& end);

    QRectF rect() const;
    const QImage& image() const { return m_image; }
    LineTool* shapeTool() const { return m_tool; }
    QPoint shapeStart() const { return m_start; }
    QPoint shapeEnd() const { return m_end; }

    // Lines have a handle at both ends, everything else 8 around the frame
    bool isLine() const;
    QVector<QPointF> handles() const;
    // margin: how far from a handle or the frame still counts
    int partAt(const QPoint& pos, qreal margin) const;
    Qt::CursorShape cursorFor(int part) const;

    void startDrag(int part, const QPoint& pos);
    void dragTo(const QPoint& pos, bool keepRatio);

private:
    Kind m_kind = NONE;
    QRectF m_rect; // AREA and IMAGE
    QImage m_image;
    LineTool* m_tool = nullptr;
    QPoint m_start; // SHAPE
    QPoint m_end;

    int m_dragPart = OUTSIDE;
    QPoint m_dragPos;
    QRectF m_dragRect;
    QPoint m_dragStart;
    QPoint m_dragEnd;
};

#endif // SELECTION_H

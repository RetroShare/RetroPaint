/*******************************************************************************
 * selection.cpp                                                               *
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


#include "selection.h"
#include "linetool.h"

#include <QLineF>

// Position of the handles on the frame, clockwise from the top left corner
static const int HANDLE_COUNT = 8;
static const qreal HANDLE_X[HANDLE_COUNT] = { 0, 0.5, 1, 1, 1, 0.5, 0, 0 };
static const qreal HANDLE_Y[HANDLE_COUNT] = { 0, 0, 0, 0.5, 1, 1, 1, 0.5 };

void Selection::clear()
{
    m_kind = NONE;
    m_image = QImage();
    m_tool = nullptr;
}

void Selection::setArea(const QRect& rect)
{
    clear();
    m_kind = AREA;
    m_rect = rect;
}

void Selection::setImage(const QImage& image, const QRect& rect)
{
    clear();
    m_kind = IMAGE;
    m_image = image;
    m_rect = rect;
}

void Selection::liftArea(const QImage& image)
{
    m_kind = IMAGE;
    m_image = image;
}

void Selection::setShape(LineTool* tool, const QPoint& start, const QPoint& end)
{
    clear();
    m_kind = SHAPE;
    m_tool = tool;
    m_start = start;
    m_end = end;
}

QRectF Selection::rect() const
{
    if (m_kind == SHAPE) {
        return QRectF(m_start, m_end).normalized();
    }
    return m_rect;
}

bool Selection::isLine() const
{
    return m_kind == SHAPE && m_tool->isLine();
}

QVector<QPointF> Selection::handles() const
{
    QVector<QPointF> points;
    if (m_kind == NONE) {
        return points;
    }
    if (isLine()) {
        points << m_start << m_end;
        return points;
    }
    const QRectF frame = rect();
    for (int i = 0; i < HANDLE_COUNT; i++) {
        points << QPointF(frame.left() + frame.width() * HANDLE_X[i], frame.top() + frame.height() * HANDLE_Y[i]);
    }
    return points;
}

int Selection::partAt(const QPoint& pos, qreal margin) const
{
    if (m_kind == NONE) {
        return OUTSIDE;
    }
    // The corners are more useful than the sides if they overlap
    const QVector<QPointF> points = handles();
    const int step = isLine() ? 1 : 2;
    for (int first = 0; first < step; first++) {
        for (int i = first; i < points.size(); i += step) {
            const QPointF distance = points[i] - pos;
            if (qAbs(distance.x()) <= margin && qAbs(distance.y()) <= margin) {
                return i;
            }
        }
    }
    return rect().adjusted(-margin, -margin, margin, margin).contains(pos) ? INSIDE : OUTSIDE;
}

Qt::CursorShape Selection::cursorFor(int part) const
{
    if (part == OUTSIDE) {
        return Qt::CrossCursor;
    }
    if (part == INSIDE) {
        return Qt::SizeAllCursor;
    }
    if (isLine()) {
        return Qt::PointingHandCursor;
    }
    static const Qt::CursorShape SHAPES[4] = { Qt::SizeFDiagCursor, Qt::SizeVerCursor, Qt::SizeBDiagCursor, Qt::SizeHorCursor };
    return SHAPES[part % 4];
}

void Selection::startDrag(int part, const QPoint& pos)
{
    m_dragPart = part;
    m_dragPos = pos;
    m_dragRect = rect();
    m_dragStart = m_start;
    m_dragEnd = m_end;
}

void Selection::dragTo(const QPoint& pos, bool keepRatio)
{
    const QPoint delta = pos - m_dragPos;

    if (m_dragPart == INSIDE) {
        m_rect = m_dragRect.translated(delta);
        m_start = m_dragStart + delta;
        m_end = m_dragEnd + delta;
        return;
    }
    if (isLine()) {
        m_start = m_dragPart == 0 ? m_dragStart + delta : m_dragStart;
        m_end = m_dragPart == 1 ? m_dragEnd + delta : m_dragEnd;
        return;
    }

    // The frame after the drag. The size is negative if a handle was dragged
    // over to the other side.
    const qreal hx = HANDLE_X[m_dragPart];
    const qreal hy = HANDLE_Y[m_dragPart];
    qreal width = m_dragRect.width() + (hx == 1 ? delta.x() : hx == 0 ? -delta.x() : 0);
    qreal height = m_dragRect.height() + (hy == 1 ? delta.y() : hy == 0 ? -delta.y() : 0);
    if (keepRatio && hx != 0.5 && hy != 0.5) {
        const qreal scale = qMax(qAbs(width) / m_dragRect.width(), qAbs(height) / m_dragRect.height());
        width = qRound(m_dragRect.width() * scale) * (width < 0 ? -1 : 1);
        height = qRound(m_dragRect.height() * scale) * (height < 0 ? -1 : 1);
    }
    if (qAbs(width) < 1 || qAbs(height) < 1) {
        return;
    }
    const qreal left = hx == 0 ? m_dragRect.right() - width : m_dragRect.left();
    const qreal top = hy == 0 ? m_dragRect.bottom() - height : m_dragRect.top();

    if (m_kind == SHAPE) {
        const auto map = [&](const QPoint& point) {
            return QPointF(left + (point.x() - m_dragRect.left()) * width / m_dragRect.width(),
                           top + (point.y() - m_dragRect.top()) * height / m_dragRect.height()).toPoint();
        };
        m_start = map(m_dragStart);
        m_end = map(m_dragEnd);
    } else {
        m_rect = QRectF(left, top, width, height).normalized();
    }
}

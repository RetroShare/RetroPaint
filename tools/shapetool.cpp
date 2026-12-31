/*******************************************************************************
 * shapetool.cpp                                                               *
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


#include "shapetool.h"
#include "shapes.h"

#include <QPainter>

const QString ShapeTool::toolName()
{
    return QStringLiteral("Shape");
}

const QString ShapeTool::iconName()
{
    return QStringLiteral("shape");
}

void ShapeTool::setShape(int shape)
{
    m_shape = shape;
}

void ShapeTool::onMouseMove(PaintEvent* event)
{
    if (event->currentPoint.x() == m_originPoint.x() || event->currentPoint.y() == m_originPoint.y()) {
        return; // no area yet
    }
    paint(event, true);
}

void ShapeTool::paint(PaintEvent* event, bool temporary)
{
    clearToolLayer(event->toolLayer);
    const QPoint end = squareEndPoint(event);
    const QRectF rect = QRectF(m_originPoint, end).normalized();

    QPaintDevice* device = event->selectedLayer;
    if (temporary) {
        device = event->toolLayer;
    }
    QPainter painter(device);
    painter.setRenderHint(QPainter::Antialiasing, event->antialiasingEnabled);
    painter.setPen(event->pen);
    painter.setBrush(event->brush);
    painter.translate(rect.topLeft());
    if (end.x() < m_originPoint.x()) {
        // Drawn to the left: mirrored, so that arrows follow the mouse
        painter.translate(rect.width(), 0);
        painter.scale(-1, 1);
    }
    painter.drawPath(Shapes::path(m_shape, rect.size()));
}

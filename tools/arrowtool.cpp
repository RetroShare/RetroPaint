/*******************************************************************************
 * arrowtool.cpp                                                               *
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


#include "arrowtool.h"

#include <QLineF>
#include <QPainter>
#include <QPolygonF>

const QString ArrowTool::toolName()
{
    return QStringLiteral("Arrow");
}

const QString ArrowTool::iconName()
{
    return QStringLiteral("arrow");
}

void ArrowTool::paint(PaintEvent* event, bool temporary)
{
    clearToolLayer(event->toolLayer);
    const QPointF tip = endPoint(event);
    QLineF back(tip, m_originPoint);
    if (back.length() < 1) {
        return;
    }

    // The head grows with the pen, but is never longer than the arrow
    const qreal headLength = qMin(qMax(12.0, event->pen.width() * 3.5), back.length());
    const qreal headAngle = 27;
    QLineF side = back;
    side.setLength(headLength);
    QPolygonF head;
    head << tip;
    side.setAngle(back.angle() + headAngle);
    head << side.p2();
    side.setAngle(back.angle() - headAngle);
    head << side.p2();

    QPaintDevice* device = event->selectedLayer;
    if (temporary) {
        device = event->toolLayer;
    }
    QPainter painter(device);
    painter.setRenderHint(QPainter::Antialiasing, event->antialiasingEnabled);
    painter.setPen(event->pen);
    // The line ends inside the head, so that it does not blunt the tip
    painter.drawLine(QLineF(m_originPoint, back.pointAt(headLength * 0.8 / back.length())));
    painter.setPen(Qt::NoPen);
    painter.setBrush(event->pen.color());
    painter.drawPolygon(head);
}

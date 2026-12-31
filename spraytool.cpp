/*******************************************************************************
 * spraytool.cpp                                                               *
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


#include "spraytool.h"

#include <QLineF>
#include <QPainter>
#include <QRandomGenerator>
#include <QtMath>

const QString SprayTool::toolName()
{
    return QStringLiteral("Spray");
}

const QString SprayTool::iconName()
{
    return QStringLiteral("spray");
}

void SprayTool::onMousePress(PaintEvent* event)
{
    spray(event);
}

void SprayTool::onMouseRelease(PaintEvent*)
{

}

void SprayTool::onMouseMove(PaintEvent* event)
{
    spray(event);
}

int SprayTool::sprayRadius(int penWidth)
{
    return qMax(8, penWidth * 2);
}

int SprayTool::cursorSize(int penWidth) const
{
    return sprayRadius(penWidth) * 2;
}

void SprayTool::spray(PaintEvent* event)
{
    const int radius = sprayRadius(event->pen.width());
    const int dots = radius * 2;
    QRandomGenerator* random = QRandomGenerator::global();

    QPainter painter(event->selectedLayer);
    painter.setPen(event->pen.color());
    // Fast mouse moves are far apart, spray along the way too
    const QLineF way(event->previousPoint, event->currentPoint);
    const int steps = qMax(1, qCeil(way.length() / radius));
    for (int step = 1; step <= steps; step++) {
        const QPointF center = way.pointAt(qreal(step) / steps);
        for (int i = 0; i < dots; i++) {
            const qreal angle = random->generateDouble() * 2 * M_PI;
            const qreal distance = random->generateDouble() * radius;
            painter.drawPoint((center + QPointF(qCos(angle), qSin(angle)) * distance).toPoint());
        }
    }
}

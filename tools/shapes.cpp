/*******************************************************************************
 * shapes.cpp                                                                  *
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


#include "shapes.h"

#include <QCoreApplication>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <QtMath>

namespace {

typedef QPainterPath (*PathFunction)(const QSizeF& size);

// Scales a path of any size to fill the rectangle
QPainterPath fit(const QPainterPath& path, const QSizeF& size)
{
    const QRectF bounds = path.boundingRect();
    QTransform transform;
    transform.scale(size.width() / bounds.width(), size.height() / bounds.height());
    transform.translate(-bounds.left(), -bounds.top());
    return transform.map(path);
}

QPainterPath closedPath(const QPolygonF& polygon)
{
    QPainterPath path;
    path.addPolygon(polygon);
    path.closeSubpath();
    return path;
}

// Corners on a circle, the first one on top. With an inner radius, every
// second corner is on the inner circle (star).
QPainterPath regular(int corners, const QSizeF& size, qreal innerRadius = 0, qreal startAngle = -90)
{
    QPolygonF polygon;
    const int points = innerRadius > 0 ? corners * 2 : corners;
    for (int i = 0; i < points; i++) {
        const qreal angle = qDegreesToRadians(startAngle + 360.0 * i / points);
        const qreal radius = innerRadius > 0 && i % 2 ? innerRadius : 1;
        polygon << QPointF(qCos(angle), qSin(angle)) * radius;
    }
    return fit(closedPath(polygon), size);
}

QPainterPath points(const QSizeF& size, const QPolygonF& polygon)
{
    return fit(closedPath(polygon), size);
}

// ---- Basic ----

QPainterPath rectangle(const QSizeF& size)
{
    QPainterPath path;
    path.addRect(QRectF(QPointF(0, 0), size));
    return path;
}

QPainterPath ellipse(const QSizeF& size)
{
    QPainterPath path;
    path.addEllipse(QRectF(QPointF(0, 0), size));
    return path;
}

QPainterPath roundedRectangle(const QSizeF& size)
{
    const qreal radius = qMin(size.width(), size.height()) * 0.2;
    QPainterPath path;
    path.addRoundedRect(QRectF(QPointF(0, 0), size), radius, radius);
    return path;
}

QPainterPath diamond(const QSizeF& size) { return regular(4, size); }
QPainterPath trapezoid(const QSizeF& size) { return points(size, QPolygonF() << QPointF(2, 0) << QPointF(8, 0) << QPointF(10, 10) << QPointF(0, 10)); }
QPainterPath parallelogram(const QSizeF& size) { return points(size, QPolygonF() << QPointF(3, 0) << QPointF(10, 0) << QPointF(7, 10) << QPointF(0, 10)); }
QPainterPath triangle(const QSizeF& size) { return points(size, QPolygonF() << QPointF(5, 0) << QPointF(10, 10) << QPointF(0, 10)); }
QPainterPath rightTriangle(const QSizeF& size) { return points(size, QPolygonF() << QPointF(0, 0) << QPointF(10, 10) << QPointF(0, 10)); }

// ---- Polygons and stars ----

QPainterPath pentagon(const QSizeF& size) { return regular(5, size); }
QPainterPath hexagon(const QSizeF& size) { return regular(6, size, 0, 0); }
QPainterPath octagon(const QSizeF& size) { return regular(8, size, 0, -67.5); }
QPainterPath star4(const QSizeF& size) { return regular(4, size, 0.35); }
QPainterPath star5(const QSizeF& size) { return regular(5, size, 0.4); }
QPainterPath star6(const QSizeF& size) { return regular(6, size, 0.58); }

// ---- Arrows ----

QPainterPath blockArrow(const QSizeF& size)
{
    return points(size, QPolygonF() << QPointF(0, 3) << QPointF(6, 3) << QPointF(6, 0) << QPointF(10, 5)
                  << QPointF(6, 10) << QPointF(6, 7) << QPointF(0, 7));
}

QPainterPath doubleArrow(const QSizeF& size)
{
    return points(size, QPolygonF() << QPointF(0, 5) << QPointF(3, 0) << QPointF(3, 3) << QPointF(7, 3) << QPointF(7, 0)
                  << QPointF(10, 5) << QPointF(7, 10) << QPointF(7, 7) << QPointF(3, 7) << QPointF(3, 10));
}

QPainterPath signArrow(const QSizeF& size)
{
    return points(size, QPolygonF() << QPointF(0, 0) << QPointF(6.5, 0) << QPointF(10, 5) << QPointF(6.5, 10) << QPointF(0, 10));
}

QPainterPath chevron(const QSizeF& size)
{
    return points(size, QPolygonF() << QPointF(0, 0) << QPointF(6.5, 0) << QPointF(10, 5) << QPointF(6.5, 10) << QPointF(0, 10) << QPointF(3.5, 5));
}

// ---- Callouts, the tail points to the lower left ----

QPainterPath withTail(const QPainterPath& bubble, const QSizeF& size)
{
    const qreal w = size.width();
    const qreal h = size.height();
    return bubble.united(closedPath(QPolygonF() << QPointF(w * 0.2, h * 0.6) << QPointF(w * 0.45, h * 0.6) << QPointF(w * 0.12, h))).simplified();
}

QPainterPath rectangleCallout(const QSizeF& size)
{
    QPainterPath bubble;
    bubble.addRect(0, 0, size.width(), size.height() * 0.75);
    return withTail(bubble, size);
}

QPainterPath roundedCallout(const QSizeF& size)
{
    return withTail(roundedRectangle(QSizeF(size.width(), size.height() * 0.75)), size);
}

QPainterPath ellipseCallout(const QSizeF& size)
{
    QPainterPath bubble;
    bubble.addEllipse(0, 0, size.width(), size.height() * 0.8);
    return withTail(bubble, size);
}

QPainterPath thoughtCallout(const QSizeF& size)
{
    // Overlapping circles as a cloud, and two small ones as the tail
    QPainterPath cloud;
    cloud.addEllipse(QRectF(0.8, 1.6, 8.4, 4.4));
    static const qreal PUFFS[][3] = {
        {2.2, 2.4, 1.7}, {4.7, 1.7, 1.7}, {7.3, 2.2, 1.7}, {8.4, 4.1, 1.6},
        {6.7, 5.6, 1.6}, {4.0, 5.8, 1.6}, {1.7, 4.6, 1.7}
    };
    for (const auto& puff : PUFFS) {
        QPainterPath circle;
        circle.addEllipse(QPointF(puff[0], puff[1]), puff[2], puff[2]);
        cloud = cloud.united(circle);
    }
    cloud = cloud.simplified();
    cloud.addEllipse(QPointF(2.0, 7.9), 0.8, 0.8);
    cloud.addEllipse(QPointF(0.9, 9.5), 0.5, 0.5);
    return fit(cloud, size);
}

// ---- Symbols ----

QPainterPath lightning(const QSizeF& size)
{
    return points(size, QPolygonF() << QPointF(4.5, 0) << QPointF(8.5, 0) << QPointF(6.2, 3.8) << QPointF(9, 3.8)
                  << QPointF(2.2, 10) << QPointF(4.2, 5.6) << QPointF(1.5, 5.6));
}

QPainterPath checkMark(const QSizeF& size)
{
    return points(size, QPolygonF() << QPointF(0, 5.6) << QPointF(1.8, 3.8) << QPointF(3.9, 5.9) << QPointF(8.2, 0)
                  << QPointF(10, 1.5) << QPointF(4.1, 9.4));
}

QPainterPath cross(const QSizeF& size)
{
    return points(size, QPolygonF() << QPointF(2, 0) << QPointF(5, 3) << QPointF(8, 0) << QPointF(10, 2) << QPointF(7, 5) << QPointF(10, 8)
                  << QPointF(8, 10) << QPointF(5, 7) << QPointF(2, 10) << QPointF(0, 8) << QPointF(3, 5) << QPointF(0, 2));
}

QPainterPath gear(const QSizeF& size)
{
    static const int TEETH = 8;
    QPolygonF polygon;
    for (int i = 0; i < TEETH; i++) {
        const qreal center = 360.0 * i / TEETH;
        const qreal corners[][2] = { {-13, 0.74}, {-8, 1}, {8, 1}, {13, 0.74} };
        for (const auto& corner : corners) {
            const qreal angle = qDegreesToRadians(center + corner[0]);
            polygon << QPointF(qCos(angle), qSin(angle)) * corner[1];
        }
    }
    QPainterPath path = closedPath(polygon);
    path.addEllipse(QPointF(0, 0), 0.34, 0.34); // the hole
    return fit(path, size);
}

QPainterPath heart(const QSizeF& size)
{
    QPainterPath path(QPointF(5, 10));
    path.cubicTo(2, 7.2, 0, 5.4, 0, 3);
    path.cubicTo(0, 1.2, 1.3, 0, 2.7, 0);
    path.cubicTo(3.7, 0, 4.6, 0.6, 5, 1.7);
    path.cubicTo(5.4, 0.6, 6.3, 0, 7.3, 0);
    path.cubicTo(8.7, 0, 10, 1.2, 10, 3);
    path.cubicTo(10, 5.4, 8, 7.2, 5, 10);
    path.closeSubpath();
    return fit(path, size);
}

struct Shape {
    Shapes::Group group;
    const char* name;
    PathFunction path;
};

const Shape SHAPES[] = {
    // The first ones in the order of the enum in shapes.h
    { Shapes::BASIC, QT_TRANSLATE_NOOP("Shapes", "Rectangle"), rectangle },
    { Shapes::BASIC, QT_TRANSLATE_NOOP("Shapes", "Ellipse"), ellipse },
    { Shapes::BASIC, QT_TRANSLATE_NOOP("Shapes", "Rounded rectangle"), roundedRectangle },
    { Shapes::BASIC, QT_TRANSLATE_NOOP("Shapes", "Diamond"), diamond },
    { Shapes::BASIC, QT_TRANSLATE_NOOP("Shapes", "Trapezoid"), trapezoid },
    { Shapes::BASIC, QT_TRANSLATE_NOOP("Shapes", "Parallelogram"), parallelogram },
    { Shapes::BASIC, QT_TRANSLATE_NOOP("Shapes", "Triangle"), triangle },
    { Shapes::BASIC, QT_TRANSLATE_NOOP("Shapes", "Right triangle"), rightTriangle },
    { Shapes::POLYGONS, QT_TRANSLATE_NOOP("Shapes", "Pentagon"), pentagon },
    { Shapes::POLYGONS, QT_TRANSLATE_NOOP("Shapes", "Hexagon"), hexagon },
    { Shapes::POLYGONS, QT_TRANSLATE_NOOP("Shapes", "Octagon"), octagon },
    { Shapes::POLYGONS, QT_TRANSLATE_NOOP("Shapes", "Star with 4 points"), star4 },
    { Shapes::POLYGONS, QT_TRANSLATE_NOOP("Shapes", "Star with 5 points"), star5 },
    { Shapes::POLYGONS, QT_TRANSLATE_NOOP("Shapes", "Star with 6 points"), star6 },
    { Shapes::ARROWS, QT_TRANSLATE_NOOP("Shapes", "Block arrow"), blockArrow },
    { Shapes::ARROWS, QT_TRANSLATE_NOOP("Shapes", "Double arrow"), doubleArrow },
    { Shapes::ARROWS, QT_TRANSLATE_NOOP("Shapes", "Sign"), signArrow },
    { Shapes::ARROWS, QT_TRANSLATE_NOOP("Shapes", "Chevron"), chevron },
    { Shapes::CALLOUTS, QT_TRANSLATE_NOOP("Shapes", "Speech bubble"), roundedCallout },
    { Shapes::CALLOUTS, QT_TRANSLATE_NOOP("Shapes", "Rectangular speech bubble"), rectangleCallout },
    { Shapes::CALLOUTS, QT_TRANSLATE_NOOP("Shapes", "Oval speech bubble"), ellipseCallout },
    { Shapes::CALLOUTS, QT_TRANSLATE_NOOP("Shapes", "Thought bubble"), thoughtCallout },
    { Shapes::SYMBOLS, QT_TRANSLATE_NOOP("Shapes", "Heart"), heart },
    { Shapes::SYMBOLS, QT_TRANSLATE_NOOP("Shapes", "Lightning"), lightning },
    { Shapes::SYMBOLS, QT_TRANSLATE_NOOP("Shapes", "Check mark"), checkMark },
    { Shapes::SYMBOLS, QT_TRANSLATE_NOOP("Shapes", "Cross"), cross },
    { Shapes::SYMBOLS, QT_TRANSLATE_NOOP("Shapes", "Gear"), gear },
};

const char* const GROUP_NAMES[Shapes::GROUP_COUNT] = {
    QT_TRANSLATE_NOOP("Shapes", "Basic"),
    QT_TRANSLATE_NOOP("Shapes", "Polygons and stars"),
    QT_TRANSLATE_NOOP("Shapes", "Arrows"),
    QT_TRANSLATE_NOOP("Shapes", "Speech bubbles"),
    QT_TRANSLATE_NOOP("Shapes", "Symbols"),
};

}

int Shapes::count()
{
    return int(sizeof(SHAPES) / sizeof(SHAPES[0]));
}

Shapes::Group Shapes::group(int shape)
{
    return SHAPES[shape].group;
}

QString Shapes::groupName(int group)
{
    return QCoreApplication::translate("Shapes", GROUP_NAMES[group]);
}

QString Shapes::name(int shape)
{
    return QCoreApplication::translate("Shapes", SHAPES[shape].name);
}

QPainterPath Shapes::path(int shape, const QSizeF& size)
{
    return SHAPES[shape].path(size);
}

QIcon Shapes::icon(int shape)
{
    static const int SIZE = 22;
    static const int SCALE = 2; // sharp on high resolution screens too
    QPixmap pixmap(SIZE * SCALE, SIZE * SCALE);
    pixmap.setDevicePixelRatio(SCALE);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(0x14, 0x6c, 0x99), 1.2));
    painter.setBrush(QColor(0x1e, 0x9a, 0xd6));
    painter.translate(2.5, 3);
    painter.drawPath(path(shape, QSizeF(SIZE - 5, SIZE - 6)));
    painter.end();
    return QIcon(pixmap);
}

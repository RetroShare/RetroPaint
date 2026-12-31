#ifndef PAINTEVENT_H
#define PAINTEVENT_H

#include <QPixmap>
#include <QBrush>
#include <QPen>
#include <QColor>

class PaintWidget;

struct PaintEvent {
    QPen pen;
    QBrush brush;
    QImage* selectedLayer;
    QPixmap* toolLayer;
    QPoint currentPoint;
    QPoint previousPoint;
    bool antialiasingEnabled;
    Qt::KeyboardModifiers modifiers;
    PaintWidget* paintWidget;

    // Results of a tool, handled by PaintArea
    QColor pickedColor;         // valid: use it as the stroke color
    bool textRequested = false; // ask for a text at currentPoint
};

#endif // PAINTEVENT_H

/*******************************************************************************
 * colorpalette.cpp                                                            *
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


#include "colorpalette.h"

#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

static const int FIELD_SIZE = 18;
static const int FIELD_SPACING = 3;
static const int GROUP_SPACING = 10;
static const int ROWS = 2;
static const int DEFAULT_COLUMNS = 10;
static const int CUSTOM_COLUMNS = 5;
static const int DEFAULT_COUNT = ROWS * DEFAULT_COLUMNS;
static const int CUSTOM_COUNT = ROWS * CUSTOM_COLUMNS;

// The fields: default colors row by row, custom colors row by row, "no fill"
static const QRgb DEFAULT_COLORS[DEFAULT_COUNT] = {
    // black, dark gray, dark red, red, orange, yellow, green, sky blue, blue, purple
    0xff000000, 0xff7f7f7f, 0xff8b1a1a, 0xffe5252a, 0xffff7f27,
    0xffffee00, 0xff22a84a, 0xff1e9ad6, 0xff3b48c8, 0xff9b45a0,
    // white, light gray, brown, pink, gold, cream, lime, light blue, steel blue, lavender
    0xffffffff, 0xffc3c3c3, 0xffb5764f, 0xffffaec9, 0xffffc90e,
    0xfff0e4b0, 0xffb0e020, 0xff99d9ea, 0xff7092be, 0xffc8bfe7
};

ColorPalette::ColorPalette(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize ColorPalette::sizeHint() const
{
    const QRect last = fieldRect(fieldCount() - 1);
    return QSize(last.right() + 1, ROWS * (FIELD_SIZE + FIELD_SPACING) - FIELD_SPACING);
}

QSize ColorPalette::minimumSizeHint() const
{
    return sizeHint();
}

int ColorPalette::fieldCount() const
{
    return DEFAULT_COUNT + CUSTOM_COUNT + 1;
}

bool ColorPalette::isNoFill(int index) const
{
    return index == DEFAULT_COUNT + CUSTOM_COUNT;
}

QRect ColorPalette::fieldRect(int index) const
{
    const int step = FIELD_SIZE + FIELD_SPACING;
    int left = 0;
    int columns = DEFAULT_COLUMNS;
    if (index >= DEFAULT_COUNT) {
        index -= DEFAULT_COUNT;
        left += DEFAULT_COLUMNS * step + GROUP_SPACING;
        columns = CUSTOM_COLUMNS;
        if (index >= CUSTOM_COUNT) {
            index -= CUSTOM_COUNT;
            left += CUSTOM_COLUMNS * step + GROUP_SPACING;
            columns = 1;
        }
    }
    return QRect(left + (index % columns) * step, (index / columns) * step, FIELD_SIZE, FIELD_SIZE);
}

int ColorPalette::fieldAt(const QPoint& pos) const
{
    for (int i = 0; i < fieldCount(); i++) {
        if (fieldRect(i).contains(pos)) {
            return i;
        }
    }
    return -1;
}

QColor ColorPalette::colorAt(int index) const
{
    if (index >= 0 && index < DEFAULT_COUNT) {
        return QColor(DEFAULT_COLORS[index]);
    }
    return m_customColors.value(index - DEFAULT_COUNT);
}

void ColorPalette::addCustomColor(const QColor& color)
{
    if (!color.isValid() || color.alpha() == 0) {
        return;
    }
    for (int i = 0; i < DEFAULT_COUNT; i++) {
        if (color.rgba() == DEFAULT_COLORS[i]) {
            return;
        }
    }
    const QColor rgb = QColor::fromRgba(color.rgba());
    m_customColors.removeAll(rgb);
    m_customColors.prepend(rgb);
    if (m_customColors.size() > CUSTOM_COUNT) {
        m_customColors.removeLast();
    }
    update();
}

void ColorPalette::mousePressEvent(QMouseEvent* event)
{
    const int index = fieldAt(event->pos());
    const bool left = event->button() == Qt::LeftButton;
    if (index < 0 || (!left && event->button() != Qt::RightButton)) {
        return;
    }
    if (isNoFill(index)) {
        emit fillColorPicked(QColor(255, 255, 255, 0));
        return;
    }
    const QColor color = colorAt(index);
    if (!color.isValid()) {
        return;
    }
    if (left) {
        emit strokeColorPicked(color);
    } else {
        emit fillColorPicked(color);
    }
}

bool ColorPalette::event(QEvent* event)
{
    if (event->type() != QEvent::ToolTip) {
        return QWidget::event(event);
    }
    auto help = static_cast<QHelpEvent*>(event);
    const int index = fieldAt(help->pos());
    if (index < 0) {
        QToolTip::hideText();
        event->ignore();
        return true;
    }
    QString text;
    if (isNoFill(index)) {
        text = tr("No fill color");
    } else if (colorAt(index).isValid()) {
        text = tr("Left click: stroke color\nRight click: fill color");
    } else {
        text = tr("Colors from the color dialog are added here");
    }
    QToolTip::showText(help->globalPos(), text, this, fieldRect(index));
    return true;
}

void ColorPalette::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    for (int i = 0; i < fieldCount(); i++) {
        const QRect rect = fieldRect(i).adjusted(0, 0, -1, -1);
        const QColor color = colorAt(i);
        if (color.isValid() || isNoFill(i)) {
            painter.fillRect(rect, Qt::white);
        }
        if (color.isValid()) {
            painter.fillRect(rect, color);
        } else if (isNoFill(i)) {
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(QPen(Qt::red, 2));
            painter.drawLine(rect.bottomLeft() + QPoint(2, -2), rect.topRight() + QPoint(-2, 2));
            painter.setRenderHint(QPainter::Antialiasing, false);
        }
        painter.setPen(palette().color(QPalette::Mid));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(rect);
    }
}

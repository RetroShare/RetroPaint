/*******************************************************************************
 * colorpalette.h                                                              *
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


#ifndef COLORPALETTE_H
#define COLORPALETTE_H

#include <QColor>
#include <QVector>
#include <QWidget>

// Bar with ready-made colors: left click sets the stroke color, right click
// the fill color. Colors from the color dialog are added to the free fields.
class ColorPalette : public QWidget {
    Q_OBJECT
public:
    explicit ColorPalette(QWidget* parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public slots:
    void addCustomColor(const QColor& color);

signals:
    void strokeColorPicked(const QColor& color);
    void fillColorPicked(const QColor& color);

protected:
    bool event(QEvent* event) override; // tooltips
    void mousePressEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    int fieldCount() const;
    QRect fieldRect(int index) const;
    int fieldAt(const QPoint& pos) const;
    bool isNoFill(int index) const;
    // Invalid for an empty custom field and for "no fill"
    QColor colorAt(int index) const;

    QVector<QColor> m_customColors; // latest first
};

#endif // COLORPALETTE_H

/*******************************************************************************
 * optionsbar.h                                                                *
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


#ifndef OPTIONSBAR_H
#define OPTIONSBAR_H

#include <QColor>
#include <QWidget>

namespace Ui {
class OptionsBar;
}

// Bar on top of the window with the brush size, the colors and antialiasing
class OptionsBar : public QWidget {
    Q_OBJECT
public:
    explicit OptionsBar(QWidget* parent = nullptr);
    ~OptionsBar();

    int penWidth() const;
    void setPenWidth(int width);
    void setAntialiasing(bool enabled);

public slots:
    void setStrokeColor(const QColor& color);
    void setFillColor(const QColor& color);
    void openStrokeColorDialog();
    // Next bigger or smaller size, as with the + and - buttons
    void increasePenWidth();
    void decreasePenWidth();

signals:
    void penWidthChanged(int width);
    void strokeColorChanged(const QColor& color);
    void fillColorChanged(const QColor& color);
    void antialiasingChanged(bool enabled);

private:
    Ui::OptionsBar* ui;
};

#endif // OPTIONSBAR_H

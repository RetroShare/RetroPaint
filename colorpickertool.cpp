/*******************************************************************************
 * colorpickertool.cpp                                                         *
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


#include "colorpickertool.h"
#include "paintwidget.h"

const QString ColorPickerTool::toolName()
{
    return QStringLiteral("Pick color");
}

const QString ColorPickerTool::iconName()
{
    return QStringLiteral("color-picker");
}

void ColorPickerTool::onMousePress(PaintEvent* event)
{
    // The color as it is visible, from all layers
    const QImage picture = event->paintWidget->renderImage();
    if (!picture.valid(event->currentPoint)) {
        return;
    }
    const QColor color = picture.pixelColor(event->currentPoint);
    if (color.alpha() > 0) {
        event->pickedColor = color;
    }
}

void ColorPickerTool::onMouseRelease(PaintEvent*)
{

}

void ColorPickerTool::onMouseMove(PaintEvent*)
{

}

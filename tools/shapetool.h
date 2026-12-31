/*******************************************************************************
 * shapetool.h                                                                 *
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


#ifndef SHAPETOOL_H
#define SHAPETOOL_H

#include "linetool.h"

// Draws one of the ready-made shapes, see shapes.h
class ShapeTool : public LineTool {
public:
    const QString toolName() override;
    const QString iconName() override;

    void setShape(int shape);

    void onMouseMove(PaintEvent* event) override;
    bool isLine() const override { return false; }
    QPoint shapeEnd(const PaintEvent* event) const override { return squareEndPoint(event); }

protected:
    void paint(PaintEvent* event, bool temporary) override;

private:
    int m_shape = 0;
};

#endif // SHAPETOOL_H

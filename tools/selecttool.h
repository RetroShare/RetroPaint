/*******************************************************************************
 * selecttool.h                                                                *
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


#ifndef SELECTTOOL_H
#define SELECTTOOL_H

#include "painttool.h"

// Marks an area of the picture. PaintArea does the work, see selection.h.
class SelectTool : public PaintTool {
public:
    const QString toolName() override { return QStringLiteral("Select"); }
    const QString iconName() override { return QStringLiteral("select"); }
    void onMousePress(PaintEvent*) override {}
    void onMouseRelease(PaintEvent*) override {}
    void onMouseMove(PaintEvent*) override {}
    int cursorSize(int) const override { return 0; }
    bool marksArea() const override { return true; }
};

#endif // SELECTTOOL_H

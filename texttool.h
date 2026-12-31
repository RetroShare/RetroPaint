/*******************************************************************************
 * texttool.h                                                                  *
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


#ifndef TEXTTOOL_H
#define TEXTTOOL_H

#include "painttool.h"

// Only reports the click, the window asks for the text and draws it with
// PaintArea::drawText()
class TextTool : public PaintTool {
public:
    const QString toolName() override;
    const QString iconName() override;
    void onMousePress(PaintEvent*) override;
    void onMouseRelease(PaintEvent*) override;
    void onMouseMove(PaintEvent*) override;
    int cursorSize(int) const override { return 0; }
};

#endif // TEXTTOOL_H

/*******************************************************************************
 * shapes.h                                                                    *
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


#ifndef SHAPES_H
#define SHAPES_H

#include <QIcon>
#include <QPainterPath>
#include <QString>

// The ready-made shapes of the shape tool
namespace Shapes {

enum Group { BASIC, POLYGONS, ARROWS, CALLOUTS, SYMBOLS, GROUP_COUNT };

// The shapes with an own shortcut key, all others are only in the menu
enum { RECTANGLE, ELLIPSE };

int count();
Group group(int shape);
QString groupName(int group);
QString name(int shape);

// Fills the rectangle from (0,0) to size
QPainterPath path(int shape, const QSizeF& size);
QIcon icon(int shape);

}

#endif // SHAPES_H

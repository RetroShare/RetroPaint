/*******************************************************************************
 * shapemenu.h                                                                 *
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


#ifndef SHAPEMENU_H
#define SHAPEMENU_H

#include <QMenu>
#include <QVector>

class QToolButton;

// Menu with a button for every shape, sorted by group
class ShapeMenu : public QMenu {
    Q_OBJECT
public:
    explicit ShapeMenu(QWidget* parent = nullptr);

    // Shows the shortcut key of a shape in its tooltip
    void setShortcut(int shape, const QString& key);

signals:
    void shapeSelected(int shape);

private:
    QVector<QToolButton*> m_buttons; // by shape
};

#endif // SHAPEMENU_H

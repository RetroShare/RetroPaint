/*******************************************************************************
 * shapemenu.cpp                                                               *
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


#include "shapemenu.h"
#include "shapes.h"

#include <QGridLayout>
#include <QLabel>
#include <QToolButton>
#include <QWidgetAction>

ShapeMenu::ShapeMenu(QWidget* parent) : QMenu(parent)
{
    static const int COLUMNS = 6;

    auto panel = new QWidget(this);
    auto layout = new QGridLayout(panel);
    layout->setContentsMargins(6, 4, 6, 6);
    layout->setSpacing(2);
    layout->setColumnStretch(COLUMNS, 1);

    m_buttons.resize(Shapes::count());
    int row = 0;
    for (int group = 0; group < Shapes::GROUP_COUNT; group++) {
        layout->addWidget(new QLabel(Shapes::groupName(group), panel), row++, 0, 1, COLUMNS + 1);
        int column = 0;
        for (int shape = 0; shape < Shapes::count(); shape++) {
            if (Shapes::group(shape) != group) {
                continue;
            }
            if (column == COLUMNS) {
                column = 0;
                row++;
            }
            auto button = new QToolButton(panel);
            button->setAutoRaise(true);
            button->setIconSize(QSize(22, 22));
            button->setIcon(Shapes::icon(shape));
            button->setToolTip(Shapes::name(shape));
            m_buttons[shape] = button;
            connect(button, &QToolButton::clicked, this, [this, shape]() {
                close();
                emit shapeSelected(shape);
            });
            layout->addWidget(button, row, column++);
        }
        row++;
    }

    auto action = new QWidgetAction(this);
    action->setDefaultWidget(panel);
    addAction(action);
}

void ShapeMenu::setShortcut(int shape, const QString& key)
{
    m_buttons[shape]->setToolTip(QStringLiteral("%1 (%2)").arg(Shapes::name(shape), key));
}

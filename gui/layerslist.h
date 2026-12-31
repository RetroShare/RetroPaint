/*
Copyright 2017 SillyLossy.
This program is free software; you can redistribute it and/or
modify it under the terms of the Lesser GNU General Public License
as published by the Free Software Foundation; either version 3
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the Lesser GNU General Public License for more details.
You should have received a copy of the Lesser GNU General Public License
along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef LAYERSLIST_H
#define LAYERSLIST_H

#include <QWidget>

class PaintWidget;

namespace Ui {
class LayersList;
}

class LayersList : public QWidget
{
    Q_OBJECT

public:
    explicit LayersList(QWidget *parent = 0);
    ~LayersList();

    // The panel shows and edits the layers of this widget
    void setPaintWidget(PaintWidget* paintWidget);

private slots:
    void updateList();
    void on_layersListWidget_currentRowChanged(int row);
    void on_visibilityButton_clicked(bool checked);
    void on_newLayerButton_clicked();
    void on_deleteLayerButton_clicked();
    void on_duplicateLayerButton_clicked();

private:
    // The list shows the top layer first, the layer index starts at the bottom
    int rowToLayer(int row) const;

    Ui::LayersList *ui;
    PaintWidget* m_paintWidget;
};

#endif // LAYERSLIST_H

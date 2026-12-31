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

#include "layerslist.h"
#include "ui_layerslist.h"
#include "paintwidget.h"

#include <QSignalBlocker>

LayersList::LayersList(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::LayersList),
    m_paintWidget(nullptr)
{
    ui->setupUi(this);
    setWindowFlag(Qt::Tool);
}

LayersList::~LayersList()
{
    delete ui;
}

void LayersList::setPaintWidget(PaintWidget* paintWidget)
{
    m_paintWidget = paintWidget;
    connect(m_paintWidget, &PaintWidget::layersChanged, this, &LayersList::updateList);
    updateList();
}

int LayersList::rowToLayer(int row) const
{
    return m_paintWidget->layerCount() - 1 - row;
}

void LayersList::updateList()
{
    static const QString VISIBLE_ICON = QStringLiteral(":/icons/visible-on.png");
    static const QString HIDDEN_ICON = QStringLiteral(":/icons/visible-off.png");

    const QSignalBlocker blocker(ui->layersListWidget);
    const int count = m_paintWidget->layerCount();
    const int selected = m_paintWidget->selectedLayer();

    ui->layersListWidget->clear();
    for (int row = 0; row < count; row++) {
        const int layer = rowToLayer(row);
        const QIcon icon(m_paintWidget->layerVisible(layer) ? VISIBLE_ICON : HIDDEN_ICON);
        ui->layersListWidget->addItem(new QListWidgetItem(icon, m_paintWidget->layerName(layer)));
    }
    ui->layersListWidget->setCurrentRow(count - 1 - selected);
    ui->visibilityButton->setChecked(m_paintWidget->layerVisible(selected));
    ui->deleteLayerButton->setEnabled(count > 1);
}

void LayersList::on_layersListWidget_currentRowChanged(int row)
{
    if (row < 0) {
        return;
    }
    // Queued: selecting rebuilds the list, which must not happen inside its own signal
    const int layer = rowToLayer(row);
    QMetaObject::invokeMethod(this, [this, layer]() { m_paintWidget->selectLayer(layer); }, Qt::QueuedConnection);
}

void LayersList::on_visibilityButton_clicked(bool checked)
{
    m_paintWidget->setLayerVisible(m_paintWidget->selectedLayer(), checked);
}

void LayersList::on_newLayerButton_clicked()
{
    m_paintWidget->newLayer();
}

void LayersList::on_deleteLayerButton_clicked()
{
    m_paintWidget->deleteLayer(m_paintWidget->selectedLayer());
}

void LayersList::on_duplicateLayerButton_clicked()
{
    m_paintWidget->duplicateLayer(m_paintWidget->selectedLayer());
}

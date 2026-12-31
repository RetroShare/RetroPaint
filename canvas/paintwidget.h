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

#ifndef PAINTWIDGET_H
#define PAINTWIDGET_H

#include <QWidget>
#include "layer.h"

class PaintWidget : public QWidget {
    Q_OBJECT
public:
    explicit PaintWidget(QWidget* parent = nullptr);
    // qwidget overrides
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void leaveEvent(QEvent* event) override;
    // Frame and handles of the selection, in pixels of the picture. An empty
    // list of handles removes it.
    void setSelectionFrame(const QRectF& frame, const QVector<QPointF>& handles);
    // Diameter of the brush circle at the mouse, in pixels of the picture
    void setCursorSize(int size);
    QPixmap* toolLayer();
    void setSingleLayer(const QImage&);
    void setToolLayer(const QSize&);
    QImage renderImage();
    void rotate(int degree);
    void flipHorizontal();
    void flipVertical();
    void rezoom(int zoom);

    // size of the picture itself, independent of the zoom
    QSize imageSize() const;

    // The complete picture, for undo. Copies are cheap, the images are shared.
    struct State {
        QVector<Layer> layers;
        int selectedLayer = 0;
        int layerCounter = 1;
        bool samePicture(const State& other) const;
    };
    State state() const;
    void setState(const State& state);

    // Image of the selected layer
    QImage* selectedImage();

    // Cuts all layers to this part
    void crop(const QRect& rect);

    // Layers, index 0 is the bottom one
    int layerCount() const;
    QString layerName(int index) const;
    bool layerVisible(int index) const;
    void setLayerVisible(int index, bool visible);
    int selectedLayer() const;
    void selectLayer(int index);
    void newLayer();
    void duplicateLayer(int index);
    void deleteLayer(int index);

signals:
    // Mouse moved without a button
    void mouseHover(const QPoint&);
    // Emitted before the layers are changed or another one is selected
    void aboutToChangeLayers();
    // layers were added, removed, renamed, selected, shown or hidden
    void layersChanged();
    // a layer operation changed the picture
    void contentChanged();
    void mousePress(const QPoint&, QImage*);
    void mouseMove(const QPoint&, QImage*);
    void mouseRelease(const QPoint&, QImage*);

private:
    QBrush m_checkeredBackground;

    void moveCursor(const QPoint& pos);
    void paintCursor(QPainter& painter, qreal scale);
    void paintSelectionFrame(QPainter& painter, qreal scale);
    bool validLayer(int index) const;
    void insertLayer(int index, const Layer& layer);

    int m_selectedLayer;

    QRectF m_selectionFrame;
    QVector<QPointF> m_selectionHandles;

    int m_cursorSize = 0;
    QPoint m_cursorPos;
    bool m_cursorVisible = false; // the mouse is over the picture

    int m_layerCounter; // for the names of new layers

    QVector<Layer> m_layers;

    QPixmap m_toolLayer;
};

#endif // PAINTWIDGET_H

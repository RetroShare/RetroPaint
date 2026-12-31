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

#include "paintwidget.h"
#include "paintarea.h"
#include <QPainter>
#include <QBitmap>
#include <QDebug>
#include <QMouseEvent>
#include <memory>

PaintWidget::PaintWidget(QWidget *parent) : QWidget(parent), m_selectedLayer(0), m_layerCounter(1)
{
    QCursor cursor;
    cursor.setShape(Qt::CrossCursor);
    setCursor(cursor);
    setMouseTracking(true); // the brush circle follows the mouse
    QBitmap bitmap;
    if (!bitmap.load(QStringLiteral(":/background.bmp"))){
        qDebug() << "Can't load bitmap";
    }
    m_checkeredBackground.setTexture(bitmap);
    m_checkeredBackground.setColor(Qt::gray);
}

void PaintWidget::mouseMoveEvent(QMouseEvent* event)
{
    moveCursor(event->pos());
    // Only paint while the left button is actually held down
    if (!(event->buttons() & Qt::LeftButton)) {
        emit mouseHover(event->pos());
        return;
    }
    emit mouseMove(event->pos(), m_layers[m_selectedLayer].image());
}

void PaintWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_layers[m_selectedLayer].visible()) {
        emit mousePress(event->pos(), m_layers[m_selectedLayer].image());
    }
}

void PaintWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        emit mouseRelease(event->pos(), m_layers[m_selectedLayer].image());
    }
}

void PaintWidget::paintEvent(QPaintEvent* event)
{
    auto eventRect = event->rect();
    QPainter painter(this);
    painter.fillRect(rect(), m_checkeredBackground);
    if (m_layers.size() == 0)
        return;
    qreal scaleX = size().width() / qreal(m_layers[0].image()->size().width());
    qreal scaleY = size().height() / qreal(m_layers[0].image()->size().height());
    qreal scale = qMin(scaleX, scaleY);
    auto imageRect = QRectF(eventRect.x() / scale, eventRect.y() / scale, eventRect.width() / scale, eventRect.height() / scale);
    for (int i = 0; i < m_layers.size(); i++) {
        if (m_layers[i].visible()) {
            painter.drawImage(eventRect, *m_layers[i].image(), imageRect);
            if (i == m_selectedLayer) {
                painter.drawPixmap(eventRect, m_toolLayer, imageRect);
            }
        }
    }
    paintSelectionFrame(painter, scale);
    paintCursor(painter, scale);
}

void PaintWidget::setSelectionFrame(const QRectF& frame, const QVector<QPointF>& handles)
{
    m_selectionFrame = frame;
    m_selectionHandles = handles;
    update();
}

void PaintWidget::paintSelectionFrame(QPainter& painter, qreal scale)
{
    static const qreal HANDLE_SIZE = 6;
    if (m_selectionHandles.isEmpty()) {
        return;
    }
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setBrush(Qt::NoBrush);
    // White below the dashes, to be visible on every color
    const QRectF frame(m_selectionFrame.topLeft() * scale, m_selectionFrame.size() * scale);
    painter.setPen(QPen(Qt::white, 1));
    painter.drawRect(frame);
    painter.setPen(QPen(QColor(0x00, 0x78, 0xd7), 1, Qt::DashLine));
    painter.drawRect(frame);

    painter.setPen(QPen(QColor(0x33, 0x33, 0x33), 1));
    painter.setBrush(Qt::white);
    for (const QPointF& handle : m_selectionHandles) {
        painter.drawRect(QRectF(handle * scale - QPointF(HANDLE_SIZE, HANDLE_SIZE) / 2, QSizeF(HANDLE_SIZE, HANDLE_SIZE)));
    }
}

void PaintWidget::crop(const QRect& rect)
{
    const QRect part = rect.intersected(QRect(QPoint(0, 0), imageSize()));
    if (part.isEmpty()) {
        return;
    }
    for (int i = 0; i < m_layers.size(); i++) {
        m_layers[i].setImage(m_layers[i].image()->copy(part));
    }
    resize(part.size());
    setToolLayer(part.size());
    update();
}

void PaintWidget::setCursorSize(int size)
{
    m_cursorSize = size;
    update();
}

void PaintWidget::moveCursor(const QPoint& pos)
{
    m_cursorPos = pos;
    m_cursorVisible = true;
    if (m_cursorSize > 0) {
        update();
    }
}

void PaintWidget::leaveEvent(QEvent* event)
{
    m_cursorVisible = false;
    update();
    QWidget::leaveEvent(event);
}

void PaintWidget::paintCursor(QPainter& painter, qreal scale)
{
    // A smaller circle would be hidden behind the cross of the mouse cursor
    static const qreal MIN_DIAMETER = 4;
    const qreal radius = m_cursorSize * scale / 2;
    if (!m_cursorVisible || radius * 2 < MIN_DIAMETER) {
        return;
    }
    // Black and white, to be visible on every color
    const QPointF center = QPointF(m_cursorPos) + QPointF(0.5, 0.5);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(Qt::white, 1));
    painter.drawEllipse(center, radius + 1, radius + 1);
    painter.setPen(QPen(Qt::black, 1));
    painter.drawEllipse(center, radius, radius);
}

QPixmap *PaintWidget::toolLayer()
{
    return &m_toolLayer;
}

void PaintWidget::rezoom(int zoom)
{
    if (m_layers.size() == 0) {
        return;
    }
    auto layerSize = m_layers[0].image()->size();
    auto newSize = layerSize * (zoom / 100.0);
    resize(newSize);
}

void PaintWidget::setLayerVisible(int index, bool visible)
{
    if (!validLayer(index) || m_layers[index].visible() == visible) {
        return;
    }
    emit aboutToChangeLayers();
    m_layers[index].setVisible(visible);
    update();
    emit layersChanged();
    emit contentChanged();
}

bool PaintWidget::validLayer(int index) const
{
    return index >= 0 && index < m_layers.size();
}

int PaintWidget::layerCount() const
{
    return m_layers.size();
}

QString PaintWidget::layerName(int index) const
{
    return validLayer(index) ? m_layers[index].name() : QString();
}

bool PaintWidget::layerVisible(int index) const
{
    return validLayer(index) && m_layers[index].visible();
}

int PaintWidget::selectedLayer() const
{
    return m_selectedLayer;
}

void PaintWidget::selectLayer(int index)
{
    if (!validLayer(index) || index == m_selectedLayer) {
        return;
    }
    emit aboutToChangeLayers();
    m_selectedLayer = index;
    emit layersChanged();
}

void PaintWidget::insertLayer(int index, const Layer& layer)
{
    m_layers.insert(index, layer);
    m_selectedLayer = index;
    update();
    emit layersChanged();
    emit contentChanged();
}

void PaintWidget::newLayer()
{
    if (m_layers.size() == 0) {
        return;
    }
    emit aboutToChangeLayers();
    QImage image(imageSize(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    insertLayer(m_selectedLayer + 1, Layer(image, tr("Layer %1").arg(++m_layerCounter)));
}

void PaintWidget::duplicateLayer(int index)
{
    if (!validLayer(index)) {
        return;
    }
    emit aboutToChangeLayers();
    Layer copy = m_layers[index];
    copy.setName(tr("%1 copy").arg(copy.name()));
    insertLayer(index + 1, copy);
}

void PaintWidget::deleteLayer(int index)
{
    // the picture always keeps at least one layer
    if (!validLayer(index) || m_layers.size() == 1) {
        return;
    }
    emit aboutToChangeLayers();
    m_layers.remove(index);
    if (m_selectedLayer > index || m_selectedLayer == m_layers.size()) {
        m_selectedLayer--;
    }
    update();
    emit layersChanged();
    emit contentChanged();
}

bool PaintWidget::State::samePicture(const State& other) const
{
    if (layers.size() != other.layers.size()) {
        return false;
    }
    for (int i = 0; i < layers.size(); i++) {
        const Layer& a = layers[i];
        const Layer& b = other.layers[i];
        if (a.name() != b.name() || a.visible() != b.visible() || !a.sameImage(b)) {
            return false;
        }
    }
    return true;
}

PaintWidget::State PaintWidget::state() const
{
    State state;
    state.layers = m_layers;
    state.selectedLayer = m_selectedLayer;
    state.layerCounter = m_layerCounter;
    return state;
}

void PaintWidget::setState(const State& state)
{
    m_layers = state.layers;
    m_selectedLayer = state.selectedLayer;
    m_layerCounter = state.layerCounter;
    resize(imageSize());
    setToolLayer(imageSize());
    update();
    emit layersChanged();
}

QImage* PaintWidget::selectedImage()
{
    return m_layers[m_selectedLayer].image();
}

QSize PaintWidget::imageSize() const
{
    // not size(): the widget is scaled by the zoom
    return m_layers.isEmpty() ? QSize() : m_layers[0].imageSize();
}

void PaintWidget::rotate(int degree)
{
    if (m_layers.size() == 0) {
        return;
    }
    std::unique_ptr<QTransform> transform(new QTransform);
    transform->rotate(qreal(degree));
    for(int i = 0; i < m_layers.size(); i++) {
        m_layers[i].setImage(m_layers[i].image()->transformed(*transform));
    }
    auto size = m_layers[0].image()->size();
    resize(size);
    setToolLayer(size);
}

void PaintWidget::flipHorizontal()
{
    for(int i = 0; i < m_layers.size(); i++) {
        m_layers[i].setImage(m_layers[i].image()->mirrored(true,false));
    }
}

void PaintWidget::flipVertical()
{
    for(int i = 0; i < m_layers.size(); i++) {
        m_layers[i].setImage(m_layers[i].image()->mirrored(false,true));
    }
}

void PaintWidget::setToolLayer(const QSize & size)
{
    m_toolLayer = QPixmap(size);
    m_toolLayer.fill(Qt::transparent);
}

QImage PaintWidget::renderImage()
{
    if (m_layers.size() == 0) {
        return QImage();
    }
    QImage result(imageSize(), QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    for (int i = 0; i < m_layers.size(); i++) {
        if (m_layers[i].visible()) {
            auto image = m_layers[i].image();
            painter.drawImage(QPoint(0, 0), *image);
            if (i == m_selectedLayer) {
                painter.drawPixmap(QPoint(0, 0), m_toolLayer); // e.g. a shape that can still be moved
            }
        }
    }
    painter.end();
    return result;
}

void PaintWidget::setSingleLayer(const QImage& image)
{
    m_layers.clear();
    m_layers.append(Layer(image, tr("Background")));
    m_selectedLayer = 0;
    m_layerCounter = 1;
    resize(image.size());
    setToolLayer(image.size());
    repaint();
    emit layersChanged();
}

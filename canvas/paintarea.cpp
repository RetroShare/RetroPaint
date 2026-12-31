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

#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QApplication>
#include <QDebug>
#include <QBitmap>
#include <QClipboard>
#include <QTransform>
#include <memory>

#include "paintarea.h"
#include <QFontMetrics>
#include "paintevent.h"

static const int DEFAULT_ZOOM = 100;

// Undo steps: as many as fit into the memory limit, within these bounds
static const int MIN_UNDO_STEPS = 5;
static const int MAX_UNDO_STEPS = 50;
static const int UNDO_MEMORY = 200 * 1024 * 1024;

PaintArea::PaintArea(QWidget* parent) : QScrollArea(parent), m_paintWidget(new PaintWidget())
{
    m_collectMouseMove = false;
    m_antialiasingEnabled = false;
    m_selectedTool = 0;
    m_brush = QColor(0xFF, 0xFF, 0xFF, 0x00);
    m_zoom = DEFAULT_ZOOM;
    setAlignment(Qt::AlignCenter);
    setBackgroundRole(QPalette::Midlight);
    setBlankLayer();
    resetHistory();
    setDefaultPen();
    setWidget(m_paintWidget);
    connect(m_paintWidget, &PaintWidget::mouseMove, this, &PaintArea::mouseMove);
    connect(m_paintWidget, &PaintWidget::mouseRelease, this, &PaintArea::mouseRelease);
    connect(m_paintWidget, &PaintWidget::mousePress, this, &PaintArea::mousePress);
    connect(m_paintWidget, &PaintWidget::mouseHover, this, &PaintArea::mouseHover);
    connect(m_paintWidget, &PaintWidget::aboutToChangeLayers, this, &PaintArea::dropSelection);
    connect(m_paintWidget, &PaintWidget::contentChanged, this, &PaintArea::commitChange);
}

void PaintArea::setPenColor(const QColor& color)
{
    m_pen.setColor(color);
    updateSelection();
}

void PaintArea::setPenWidth(int value)
{
    m_pen.setWidth(value);
    updateCursorSize();
    updateSelection();
}

void PaintArea::updateCursorSize()
{
    m_paintWidget->setCursorSize(m_tools[m_selectedTool]->cursorSize(m_pen.width()));
}

PaintArea::~PaintArea()
{
    delete m_paintWidget;
}

bool PaintArea::loadImage(const QString& path)
{
    auto image = QImage();
    bool success = image.load(path);
    if (!success) {
        return false;
    }
    image = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    dropSelection();
    m_paintWidget->setSingleLayer(image);
    m_paintWidget->rezoom(m_zoom); // keep widget size in sync with the zoom used by adjustedPos()
    commitChange();
    return true;
}

QSize PaintArea::imageSize() const
{
    return m_paintWidget->imageSize();
}

PaintWidget* PaintArea::paintWidget() const
{
    return m_paintWidget;
}

void PaintArea::setBlankLayer(int width, int height, QColor fill)
{
    dropSelection();
    auto pixmap = QPixmap(width, height);
    pixmap.fill(fill);
    QImage image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    m_paintWidget->setSingleLayer(image);
    m_paintWidget->rezoom(m_zoom); // keep widget size in sync with the zoom used by adjustedPos()
    commitChange();
}

void PaintArea::mouseHover(const QPoint& pos)
{
    const int part = selectionPartAt(adjustedPos(pos));
    m_paintWidget->setCursor(m_selection.cursorFor(part));
    // No brush circle while the click would move the selection
    if (part == Selection::OUTSIDE) {
        updateCursorSize();
    } else {
        m_paintWidget->setCursorSize(0);
    }
}

void PaintArea::mouseMove(const QPoint& pos, QImage* layer)
{
    const QPoint adjusted = adjustedPos(pos);
    if (m_dragSelection) {
        if (adjusted != m_prevPoint) {
            m_prevPoint = adjusted;
            if (m_selection.kind() == Selection::AREA) {
                liftSelection();
            }
            m_selection.dragTo(adjusted, QApplication::keyboardModifiers() & Qt::ShiftModifier);
            updateSelection();
        }
    } else if (m_markArea) {
        const QRect area = QRect(m_markStart, adjusted).normalized().intersected(QRect(QPoint(0, 0), imageSize()));
        if (area.width() > 1 && area.height() > 1) {
            m_selection.setArea(area);
        } else {
            m_selection.clear();
        }
        updateSelection();
    } else if (m_collectMouseMove) {
        std::shared_ptr<PaintEvent> event (fillPaintEvent(adjusted,layer));
        m_tools[m_selectedTool]->onMouseMove(event.get());
        m_prevPoint = adjusted;
        m_paintWidget->repaint();
    }
}

void PaintArea::mousePress(const QPoint& pos, QImage*)
{
    const QPoint adjusted = adjustedPos(pos);
    PaintTool* tool = m_tools[m_selectedTool];
    m_prevPoint = adjusted;

    if (m_selection.kind() != Selection::NONE) {
        const int part = selectionPartAt(adjusted);
        if (part != Selection::OUTSIDE) {
            m_selection.startDrag(part, adjusted);
            m_dragSelection = true;
            return;
        }
        dropSelection();
        if (!tool->shapeTool() && !tool->marksArea()) {
            return; // this click only ends the selection, e.g. of a text
        }
    }
    if (tool->marksArea()) {
        m_markArea = true;
        m_markStart = adjusted;
        return;
    }

    m_collectMouseMove = true;
    // Dropping the selection may have changed the image of the layer
    std::shared_ptr<PaintEvent> event (fillPaintEvent(adjusted, m_paintWidget->selectedImage()));
    tool->onMousePress(event.get());
    m_paintWidget->repaint();
    if (event->pickedColor.isValid()) {
        emit colorPicked(event->pickedColor);
    }
}

void PaintArea::mouseRelease(const QPoint& pos, QImage* layer)
{
    if (m_dragSelection || m_markArea) {
        m_dragSelection = false;
        m_markArea = false;
        if (isFloating()) {
            emit contentChanged(); // moved
        }
        return;
    }
    // no matching press, e.g. the selected layer is hidden
    if (!m_collectMouseMove)
        return;
    m_collectMouseMove = false;
    std::shared_ptr<PaintEvent> event (fillPaintEvent(adjustedPos(pos),layer));

    if (LineTool* tool = m_tools[m_selectedTool]->shapeTool()) {
        // Not painted yet, the shape can be moved and resized first
        const QPoint start = tool->shapeStart();
        const QPoint end = tool->shapeEnd(event.get());
        const bool empty = tool->isLine() ? start == end : start.x() == end.x() || start.y() == end.y();
        if (empty) {
            m_paintWidget->toolLayer()->fill(Qt::transparent);
            m_paintWidget->update();
            return;
        }
        m_selection.setShape(tool, start, end);
        startFloating();
        return;
    }

    m_tools[m_selectedTool]->onMouseRelease(event.get());
    m_paintWidget->repaint();

    // Trigger the update!
    commitChange();

    if (event->textRequested) {
        emit textRequested(event->currentPoint);
    }
}

void PaintArea::mousePressEvent(QMouseEvent* event)
{
    // Click beside the picture
    dropSelection();
    QScrollArea::mousePressEvent(event);
}

int PaintArea::selectionPartAt(const QPoint& pos) const
{
    static const qreal MARGIN = 5; // on the screen
    return m_selection.partAt(pos, MARGIN * 100 / m_zoom);
}

bool PaintArea::isFloating() const
{
    return m_selection.kind() == Selection::IMAGE || m_selection.kind() == Selection::SHAPE;
}

void PaintArea::updateSelection()
{
    if (isFloating()) {
        paintSelection(true);
    }
    m_paintWidget->setSelectionFrame(m_selection.rect(), m_selection.handles());
    emit selectionChanged(m_selection.kind() != Selection::NONE);
}

void PaintArea::startFloating()
{
    updateSelection();
    emitHistoryChanged();
    emit contentChanged();
}

void PaintArea::paintSelection(bool temporary)
{
    if (m_selection.kind() == Selection::SHAPE) {
        std::shared_ptr<PaintEvent> event (fillPaintEvent(m_selection.shapeEnd(), m_paintWidget->selectedImage()));
        m_selection.shapeTool()->paintShape(event.get(), m_selection.shapeStart(), temporary);
        return;
    }
    m_paintWidget->toolLayer()->fill(Qt::transparent);
    QPaintDevice* device = m_paintWidget->toolLayer();
    if (!temporary) {
        device = m_paintWidget->selectedImage();
    }
    QPainter painter(device);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(m_selection.rect(), m_selection.image());
}

void PaintArea::dropSelection()
{
    if (m_selection.kind() == Selection::NONE || m_dragSelection || m_markArea) {
        return;
    }
    const bool floating = isFloating();
    if (floating) {
        paintSelection(false);
        m_paintWidget->toolLayer()->fill(Qt::transparent);
    }
    m_selection.clear();
    updateSelection();
    if (floating) {
        commitChange();
    }
}

void PaintArea::clearArea(const QRect& rect)
{
    QImage* image = m_paintWidget->selectedImage();
    // White like paper on the background, but keep a transparent picture transparent
    bool white = m_paintWidget->selectedLayer() == 0;
    for (int y = rect.top(); white && y <= rect.bottom(); y++) {
        for (int x = rect.left(); white && x <= rect.right(); x++) {
            white = qAlpha(image->pixel(x, y)) == 255;
        }
    }
    QPainter painter(image);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.fillRect(rect, white ? Qt::white : Qt::transparent);
}

void PaintArea::liftSelection()
{
    const QRect area = m_selection.rect().toRect();
    const QImage part = m_paintWidget->selectedImage()->copy(area);
    clearArea(area);
    // Drags that already started go on with the image
    m_selection.liftArea(part);
    emitHistoryChanged();
}

void PaintArea::deleteSelection()
{
    if (m_dragSelection || m_markArea) {
        return;
    }
    switch (m_selection.kind()) {
    case Selection::NONE:
        return;
    case Selection::AREA:
        clearArea(m_selection.rect().toRect());
        break;
    case Selection::IMAGE:
    case Selection::SHAPE:
        m_paintWidget->toolLayer()->fill(Qt::transparent);
        break;
    }
    m_selection.clear();
    updateSelection();
    commitChange();
}

void PaintArea::cropToSelection()
{
    if (m_selection.kind() == Selection::NONE || m_dragSelection || m_markArea) {
        return;
    }
    const QRect area = m_selection.rect().toRect();
    dropSelection();
    m_paintWidget->crop(area);
    m_paintWidget->rezoom(m_zoom);
    commitChange();
}

void PaintArea::selectAll()
{
    dropSelection();
    if (m_collectMouseMove || m_dragSelection || m_markArea) {
        return;
    }
    m_selection.setArea(QRect(QPoint(0, 0), imageSize()));
    updateSelection();
}

QImage PaintArea::saveImage()
{
    dropSelection();
    return m_paintWidget->renderImage();
}

void PaintArea::setDefaultPen()
{
    static const int DEFAULT_PEN_WIDTH = 5;
    static const QColor DEFAULT_PEN_COLOR = QColor(Qt::black);
    m_pen.setCapStyle(Qt::RoundCap);
    m_pen.setJoinStyle(Qt::MiterJoin);
    m_pen.setColor(DEFAULT_PEN_COLOR);
    m_pen.setWidth(DEFAULT_PEN_WIDTH);
    updateCursorSize();
}


PaintEvent *PaintArea::fillPaintEvent(const QPoint& point, QImage * layer)
{
    auto event = new PaintEvent;
    event->antialiasingEnabled = m_antialiasingEnabled;
    event->brush = m_brush;
    event->currentPoint = point;
    event->pen = m_pen;
    event->previousPoint = m_prevPoint;
    event->selectedLayer = layer;
    event->toolLayer = m_paintWidget->toolLayer();
    event->modifiers = QApplication::keyboardModifiers();
    event->paintWidget = m_paintWidget;
    return event;
}

void PaintArea::commitChange()
{
    const PaintWidget::State state = m_paintWidget->state();
    if (state.samePicture(m_currentState)) {
        emitHistoryChanged();
        return; // e.g. a click with a tool that does not paint
    }
    const QSize size = m_currentState.layers.isEmpty() ? QSize(1, 1) : m_currentState.layers[0].imageSize();
    const int maxSteps = qBound(MIN_UNDO_STEPS, UNDO_MEMORY / qMax(1, size.width() * size.height() * 4), MAX_UNDO_STEPS);
    m_undoStates.append(m_currentState);
    while (m_undoStates.size() > maxSteps) {
        m_undoStates.removeFirst();
    }
    m_redoStates.clear();
    m_currentState = state;
    emitHistoryChanged();
    emit contentChanged();
}

void PaintArea::emitHistoryChanged()
{
    // A floating object can be undone too, it is not recorded yet
    emit historyChanged(!m_undoStates.isEmpty() || isFloating(), !m_redoStates.isEmpty() && !isFloating());
}

void PaintArea::resetHistory()
{
    m_undoStates.clear();
    m_redoStates.clear();
    m_currentState = m_paintWidget->state();
    emitHistoryChanged();
}

void PaintArea::restoreState(QVector<PaintWidget::State>& from, QVector<PaintWidget::State>& to)
{
    // Not in the middle of a stroke
    if (from.isEmpty() || m_collectMouseMove) {
        return;
    }
    to.append(m_currentState);
    m_currentState = from.takeLast();
    m_paintWidget->setState(m_currentState);
    m_paintWidget->rezoom(m_zoom); // setState() resizes to 100%
    emitHistoryChanged();
    emit contentChanged();
}

void PaintArea::undo()
{
    if (m_dragSelection || m_markArea) {
        return;
    }
    dropSelection(); // records a floating object, so that redo can bring it back
    restoreState(m_undoStates, m_redoStates);
}

void PaintArea::redo()
{
    dropSelection();
    restoreState(m_redoStates, m_undoStates);
}

void PaintArea::paintText(QPaintDevice* device, const QPoint& position, const QString& text, const QFont& font)
{
    QPainter painter(device);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setFont(font);
    painter.setPen(m_pen.color());
    painter.drawText(QRect(position, QSize(1, 1)), Qt::AlignLeft | Qt::AlignTop | Qt::TextDontClip, text);
}

void PaintArea::drawText(const QPoint& position, const QString& text, const QFont& font)
{
    previewText(position, QString(), font);
    if (text.trimmed().isEmpty()) {
        return;
    }
    // Some letters reach over the bounding rectangle, italic ones above all
    const int margin = font.pixelSize() / 4 + 2;
    const QRect bounds = QFontMetrics(font).boundingRect(QRect(0, 0, 1, 1), Qt::AlignLeft | Qt::AlignTop | Qt::TextDontClip, text)
                             .united(QRect(0, 0, 1, 1)).adjusted(-margin, -margin, margin, margin);
    QImage image(bounds.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    paintText(&image, -bounds.topLeft(), text, font);
    dropSelection();
    m_selection.setImage(image, bounds.translated(position));
    startFloating();
}

void PaintArea::previewText(const QPoint& position, const QString& text, const QFont& font)
{
    m_paintWidget->toolLayer()->fill(Qt::transparent);
    if (!text.isEmpty()) {
        paintText(m_paintWidget->toolLayer(), position, text, font);
    }
    m_paintWidget->update();
}

int PaintArea::zoom() const
{
    return m_zoom;
}

void PaintArea::setZoom(int zoom)
{
    m_zoom = zoom;
    m_paintWidget->rezoom(zoom);
}


QPoint PaintArea::adjustedPos(const QPoint & pos)
{
    auto factor = 100.0 / m_zoom;
    return pos * factor;
}


QBrush PaintArea::brush() const
{
    return m_brush;
}

void PaintArea::setBrushColor(const QColor& color)
{
    m_brush.setColor(color);
    updateSelection();
}

bool PaintArea::antialiasingEnabled() const
{
    return m_antialiasingEnabled;
}

void PaintArea::setAntialiasingEnabled(bool antialiasingEnabled)
{
    m_antialiasingEnabled = antialiasingEnabled;
    updateSelection();
}

const QVector<PaintTool*>* PaintArea::tools() const
{
    return &m_tools;
}

int PaintArea::selectedTool() const
{
    return m_selectedTool;
}

void PaintArea::setSelectedTool(int i)
{
    dropSelection();
    m_selectedTool = i;
    m_paintWidget->setCursor(Qt::CrossCursor);
    updateCursorSize();
}

void PaintArea::setShape(int shape)
{
    dropSelection(); // the last shape stays what it is
    m_shapeTool->setShape(shape);
}

bool PaintArea::pasteImage()
{
    auto clipboard = QApplication::clipboard();
    QImage image = clipboard->image();
    if (image.isNull()) {
        return false;
    }
    dropSelection();
    // An image that is too big gets a smaller frame, so that all of it is visible
    QSize size = image.size();
    if (size.width() > imageSize().width() || size.height() > imageSize().height()) {
        size = size.scaled(imageSize(), Qt::KeepAspectRatio).expandedTo(QSize(1, 1));
    }
    // Into the visible part of the picture
    const QPoint corner = adjustedPos(m_paintWidget->visibleRegion().boundingRect().topLeft());
    const QPoint limit(imageSize().width() - size.width(), imageSize().height() - size.height());
    const QPoint position(qBound(0, corner.x(), limit.x()), qBound(0, corner.y(), limit.y()));
    m_selection.setImage(image.convertToFormat(QImage::Format_ARGB32_Premultiplied), QRect(position, size));
    startFloating();
    return true;
}

void PaintArea::copyImage()
{
    QImage picture = getImage();
    if (m_selection.kind() == Selection::IMAGE) {
        picture = m_selection.image();
    } else if (m_selection.kind() != Selection::NONE && !m_selection.isLine()) {
        // With the outline of a shape
        const int border = m_selection.kind() == Selection::SHAPE ? m_pen.width() / 2 + 1 : 0;
        picture = picture.copy(m_selection.rect().toRect().adjusted(-border, -border, border, border).intersected(picture.rect()));
    }
    QApplication::clipboard()->setImage(picture);
}

QPen PaintArea::pen() const
{
    return m_pen;
}

void PaintArea::transform(int type)
{
    dropSelection();
    switch(type) {
    case FLIP_HORIZONTAL:
        m_paintWidget->flipHorizontal();
        break;
    case FLIP_VERTICAL:
        m_paintWidget->flipVertical();
        break;
    case ROTATE_LEFT:
    case ROTATE_RIGHT:
        m_paintWidget->rotate(type);
        m_paintWidget->rezoom(m_zoom); // rotate() resizes to 100%
        break;
    }
    m_paintWidget->repaint();

    // Trigger update after rotation/flip
    commitChange();
}

QImage PaintArea::getImage(){
    return m_paintWidget->renderImage();
}


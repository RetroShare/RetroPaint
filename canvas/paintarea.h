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

#ifndef PAINTAREA_H
#define PAINTAREA_H

#include <QScrollArea>
#include <QPen>
#include <QVector>
#include <QPixmap>
#include <QLabel>

#include "paintarea.h"
#include "paintwidget.h"
#include "brushtool.h"
#include "linetool.h"
#include "rectangletool.h"
#include "floodfilltool.h"
#include "erasertool.h"
#include "ellipsetool.h"
#include "arrowtool.h"
#include "spraytool.h"
#include "colorpickertool.h"
#include "texttool.h"
#include "shapetool.h"
#include "selecttool.h"
#include "selection.h"
#include "layer.h"

class PaintArea : public QScrollArea {
    Q_OBJECT
public slots:
    void setPenColor(const QColor& color);

    void setPenWidth(int);

    void mouseMove(const QPoint&, QImage*);

    void mousePress(const QPoint&, QImage*);

    void mouseRelease(const QPoint&, QImage*);

    void mouseHover(const QPoint&);

    void undo();

    void redo();

    // Selection: the marked area, or the shape, text or pasted image that can
    // still be moved. All of them do nothing without a selection.

    // Makes it a part of the picture and removes the frame
    void dropSelection();

    void deleteSelection();

    void cropToSelection();

    void selectAll();

signals:
    void selectionChanged(bool hasSelection);

    void contentChanged();

    void historyChanged(bool canUndo, bool canRedo);

    // The color picker tool was used
    void colorPicked(const QColor& color);

    // The text tool was used: show a dialog and call drawText()
    void textRequested(const QPoint& position);

private slots:
    // Call after every change of the picture: records it for undo
    void commitChange();

public:
    enum PaintLimits {
        MAX_PEN_WIDTH = 125,
        MAX_ZOOM = 400,
        MIN_PEN_WIDTH = 1,
        MAX_IMAGE_SIZE = 2000,
        MIN_IMAGE_SIZE = 1,
        DEFAULT_WIDTH = 400,
        DEFAULT_HEIGHT = 400
    };
    enum Transformations {
        ROTATE_LEFT = 270,
        ROTATE_RIGHT = 90,
        ROTATE_UPSIDE_DOWN = 180,
        FLIP_HORIZONTAL, FLIP_VERTICAL
    };
    explicit PaintArea(QWidget* parent = 0);

    ~PaintArea();

    QPen pen() const;

    void transform(int type);

    bool loadImage(const QString&);

    void setBlankLayer(int width = DEFAULT_WIDTH, int height = DEFAULT_HEIGHT, QColor fill = QColor(Qt::white));

    // The pasted image can be moved until dropSelection()
    bool pasteImage();

    // Copies the selection, or the whole picture
    void copyImage();

    QImage getImage();

    QImage saveImage();

    QSize imageSize() const;

    // Shape for the shape tool, see shapes.h
    void setShape(int shape);

    // Forgets all undo steps, e.g. after another file was opened
    void resetHistory();

    // Text with its top left corner at position, in the stroke color. It can be
    // moved until dropSelection().
    void drawText(const QPoint& position, const QString& text, const QFont& font);

    // Shows the text without changing the picture, an empty text removes it
    void previewText(const QPoint& position, const QString& text, const QFont& font);

    PaintWidget* paintWidget() const;

    QPixmap* toolLayer();

    void setSelectedTool(int i);

    int selectedTool() const;

    const QVector<PaintTool*>* tools() const;

    bool antialiasingEnabled() const;

    void setAntialiasingEnabled(bool antialiasingEnabled);

    QBrush brush() const;

    void setBrushColor(const QColor&);

    int zoom() const;

    void setZoom(int zoom);

private:
    void setDefaultPen();
    PaintEvent *fillPaintEvent(const QPoint &point, QImage*);
    QPoint adjustedPos(const QPoint&);
    void updateCursorSize();
    void emitHistoryChanged();
    // There is something that is not a part of the picture yet
    bool isFloating() const;
    // Shows the selection: its frame, and the floating object on the tool layer
    void updateSelection();
    void startFloating();
    // Takes the marked area out of the layer, to move it
    void liftSelection();
    void clearArea(const QRect& rect);
    void paintSelection(bool temporary);
    int selectionPartAt(const QPoint& pos) const;
    void mousePressEvent(QMouseEvent* event) override;
    void paintText(QPaintDevice* device, const QPoint& position, const QString& text, const QFont& font);
    void restoreState(QVector<PaintWidget::State>& from, QVector<PaintWidget::State>& to);
private:
    bool m_collectMouseMove;
    int m_selectedTool;
    bool m_antialiasingEnabled;
    ShapeTool* m_shapeTool = new ShapeTool();
    const QVector<PaintTool*> m_tools {
        new BrushTool(),
        new EraserTool(),
        new LineTool(),
        new EllipseTool(),
        new RectangleTool(),
        new FloodFillTool(),
        new ArrowTool(),
        m_shapeTool,
        new SprayTool(),
        new TextTool(),
        new ColorPickerTool(),
        new SelectTool()
    };

    Selection m_selection;
    bool m_dragSelection = false; // the mouse moves or resizes it
    bool m_markArea = false;      // the mouse marks a new area
    QPoint m_markStart;

    QVector<PaintWidget::State> m_undoStates;
    QVector<PaintWidget::State> m_redoStates;
    PaintWidget::State m_currentState; // after the last change

    int m_zoom;

    PaintWidget* m_paintWidget;

    QPoint m_prevPoint;

    QPen m_pen;

    QBrush m_brush;

    QImage image;
};

#endif // PAINTAREA_H

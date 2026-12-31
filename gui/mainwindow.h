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

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QDockWidget>
#include <QTimer>

#include "paintarea.h"
#include "optionsbar.h"
#include "layerslist.h"
#include "textdialog.h"

#include <gui/chat/ChatWidget.h>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent, ChatId chatId, ChatWidget *chatWidget);
    ~MainWindow();
    PaintArea* paintArea() const;

private slots:
    void on_haveUpdate();

    void on_actionClear_triggered();

    void on_actionOpen_file_triggered();

    void on_actionSave_file_triggered();

    void on_actionSelect_color_triggered();

    void on_actionNew_image_triggered();

    void on_actionPaste_triggered();

    void on_actionAbout_triggered();

    void on_actionCopy_triggered();

    void on_actionFlip_horizontal_triggered();

    void on_actionFlip_vertical_triggered();

    void on_actionRotate_left_triggered();

    void on_actionRotate_right_triggered();

    void on_actionLayers_triggered(bool checked);

    void on_actionSend_triggered();

private:
    QString m_fileName;
    LayersList* m_layersList;
    QString m_filePath;
    bool m_modified; // changed since the last save, open or new
    QDockWidget m_dock;
    //Ui::MainWindow* ui;
    OptionsBar* m_optionsBar;
    QLabel* m_dimensionsLabel; // width and height, in the status bar
    PaintArea* m_paintArea;
    TextDialog* m_textDialog;
    QPoint m_textPosition;
private:
    void closeEvent(QCloseEvent*) override;
    void setTools();
    void setShapeMenu();
    void setTextDialog();
    void setSelectionActions();
    void setStatusBar();
    void setOptionsBar();
    void setDock();
    void updateImageSize();
    // Both return false if nothing was written (failed or cancelled)
    bool saveImage();
    bool saveImageTo(const QString& path);
    // Offers to save a changed picture. Returns false if the caller must stop.
    bool confirmDiscard();
    uint32_t maxMessageSize();

    ChatId chatId;
    ChatWidget::ChatType chatType;
    ChatWidget *chatWidget;
    int MAX_LOBBY_MSG_SIZE;

    QTimer *timer;

    Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H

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
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QColorDialog>
#include <QFileDialog>
#include <QStandardPaths>
#include <QImageWriter>
#include <QMessageBox>
#include <QCloseEvent>
#include <QDockWidget>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>

#include "newimagedialog.h"
#include "paintarea.h"
#include "zoomslider.h"
#include "shapemenu.h"
#include "shapes.h"

#include <retroshare/rspeers.h>
#include <retroshare/rschats.h>
#include <retroshare/rsidentity.h>
#include <unistd.h>
#include <util/imageutil.h>
#include <util/HandleRichText.h>

static const QString FORMATS_FILTER = QStringLiteral("Images (*.png *.bmp *.jpg *.jpeg *.gif);;All files (*.*)");
static const QString PICTURES_PATH = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
// for a new file, the first one is the default
static const QString SAVE_FILTER = QStringLiteral("PNG (*.png);;JPEG (*.jpg *.jpeg);;BMP (*.bmp);;All files (*)");
static const QString DEFAULT_FILE_NAME = QStringLiteral("Unnamed");
static const int MESSAGE_TIMEOUT = 5000; // 5 sec

// Qt picks the image format from the file extension
static bool hasWritableSuffix(const QString& path)
{
    return QImageWriter::supportedImageFormats().contains(QFileInfo(path).suffix().toLower().toLatin1());
}


MainWindow::MainWindow(QWidget *parent, ChatId chatId, ChatWidget *chatWidget) :
	QMainWindow(parent), m_modified(false), chatId(chatId), chatType(ChatWidget::CHATTYPE_UNKNOWN), chatWidget(chatWidget),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    m_paintArea = ui->paintArea;
    m_fileName = DEFAULT_FILE_NAME;
    m_layersList = new LayersList;
    m_dock.setVisible(false);
    setStatusBar();
    setTools();
    setShapeMenu();
    setTextDialog();
    setSelectionActions();
    setOptionsBar();
    setDock();

	connect(m_paintArea, &PaintArea::contentChanged, this, &MainWindow::on_haveUpdate);

    chatType = chatWidget->chatType();

    if(chatType == ChatWidget::CHATTYPE_LOBBY)
    {
        ui->progressBar->setRange(0,100);
        ui->progressBar->setValue(0);

        ChatLobbyId id;
        id = chatId.toLobbyId();
        std::string nick, lobby;

        RsGxsId gxsid;
        RsIdentityDetails details;
        rsChats->getIdentityForChatLobby(id, gxsid);
        for(int i=0;i<3;++i)
            if(rsIdentity->getIdDetails(gxsid,details))
                break ;
            else
                usleep(1000*300) ;
        nick = details.mNickname;

        ChatLobbyInfo info;
        rsChats->getChatLobbyInfo(id, info);
        lobby = info.lobby_name;

        std::string label = nick + "@" + lobby;
        setWindowTitle(QString::fromStdString(label + " - RetroPaint"));
    }

    ui->lblWarning->setVisible(false);
    MAX_LOBBY_MSG_SIZE = maxMessageSize();
    updateImageSize();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_haveUpdate(){
    m_modified = true;
    updateImageSize();
}

void MainWindow::updateImageSize()
{
    const QSize size = m_paintArea->imageSize();
    m_dimensionsLabel->setText(tr("%1 \u00d7 %2 px").arg(size.width()).arg(size.height()));

    /*if(chatType == ChatWidget::CHATTYPE_PRIVATE)
    {
        updateImage();
    }*/
    if(chatType == ChatWidget::CHATTYPE_LOBBY)
    {
        QImage img = m_paintArea->getImage();
        QString html;
        QImage opt;
        ImageUtil::optimizeSizeHtml(html, img, opt, -1, MAX_LOBBY_MSG_SIZE);

        ui->progressBar->setValue((html.size()*100)/MAX_LOBBY_MSG_SIZE);

        if(html.size()>MAX_LOBBY_MSG_SIZE)
        {
            ui->progressBar->setValue(100);
        }
        ui->lblImageSize->setText(QString("Image size: %1 bytes, maximum: %2 bytes").arg(html.size()).arg(MAX_LOBBY_MSG_SIZE));
        ui->lblWarning->setVisible(opt.width() < img.width());
    }
}

uint32_t MainWindow::maxMessageSize()
{
    uint32_t maxMessageSize = 1;
    switch (chatWidget->chatType()) {
    case ChatWidget::CHATTYPE_UNKNOWN:
        break;
    case ChatWidget::CHATTYPE_PRIVATE:
        maxMessageSize = rsChats->getMaxMessageSecuritySize(RS_CHAT_TYPE_PRIVATE);
        break;
    case ChatWidget::CHATTYPE_LOBBY:
        maxMessageSize = rsChats->getMaxMessageSecuritySize(RS_CHAT_TYPE_LOBBY);
        break;
    case ChatWidget::CHATTYPE_DISTANT:
        maxMessageSize = rsChats->getMaxMessageSecuritySize(RS_CHAT_TYPE_DISTANT);
        break;
    }
    return maxMessageSize;
}

void MainWindow::on_actionClear_triggered()
{
    m_paintArea->setBlankLayer(400, 400, Qt::white);
    m_modified = false; // nothing left to save, and undo brings it back
}

void MainWindow::on_actionOpen_file_triggered()
{
    if (!confirmDiscard()) {
        return;
    }
    auto file = QFileDialog::getOpenFileName(this, QStringLiteral("Open image"), PICTURES_PATH, FORMATS_FILTER);
    if (file.isNull()) {
        return;
    }
    if (m_paintArea->loadImage(file)) {
        ui->statusBar->showMessage(QStringLiteral("Opened ") + file, MESSAGE_TIMEOUT);
        m_filePath = file;
        m_fileName = QFileInfo(file).fileName();
        m_paintArea->resetHistory();
        m_modified = false;
    }
    else {
        ui->statusBar->showMessage(QStringLiteral("Can't open ") + file, MESSAGE_TIMEOUT);
    }
}

void MainWindow::on_actionSave_file_triggered()
{
    saveImage();
}

void MainWindow::on_actionSelect_color_triggered()
{
    m_optionsBar->openStrokeColorDialog();
}

void MainWindow::setTools()
{
    // The tool buttons are actions in mainwindow.ui. Their property "paintTool"
    // is the icon name of the tool.
    auto group = new QActionGroup(this);
    auto tools = m_paintArea->tools();
    foreach (QAction* action, findChildren<QAction*>()) {
        const QString name = action->property("paintTool").toString();
        for (int i = 0; !name.isEmpty() && i < tools->size(); i++) {
            if (tools->at(i)->iconName() == name) {
                group->addAction(action);
                action->setChecked(i == m_paintArea->selectedTool());
                connect(action, &QAction::triggered, m_paintArea, [this, i]() { m_paintArea->setSelectedTool(i); });
            }
        }
    }

    connect(ui->actionUndo, &QAction::triggered, m_paintArea, &PaintArea::undo);
    connect(ui->actionRedo, &QAction::triggered, m_paintArea, &PaintArea::redo);
    connect(m_paintArea, &PaintArea::historyChanged, this, [this](bool canUndo, bool canRedo) {
        ui->actionUndo->setEnabled(canUndo);
        ui->actionRedo->setEnabled(canRedo);
    });
}

void MainWindow::setShapeMenu()
{
    auto menu = new ShapeMenu(this);
    ui->actionShapes->setMenu(menu);
    ui->actionShapes->setIcon(Shapes::icon(0));
    // A click opens the menu, choosing a shape selects the tool
    if (auto button = qobject_cast<QToolButton*>(ui->toolBar->widgetForAction(ui->actionShapes))) {
        button->setPopupMode(QToolButton::InstantPopup);
    }
    const auto selectShape = [this](int shape) {
        m_paintArea->setShape(shape);
        ui->actionShapes->setIcon(Shapes::icon(shape));
        ui->actionShapes->trigger();
    };
    connect(menu, &ShapeMenu::shapeSelected, this, selectShape);

    // Not on the tool bar, only for the shortcut keys
    connect(ui->actionRectangle, &QAction::triggered, this, [selectShape]() { selectShape(Shapes::RECTANGLE); });
    connect(ui->actionEllipse, &QAction::triggered, this, [selectShape]() { selectShape(Shapes::ELLIPSE); });
    menu->setShortcut(Shapes::RECTANGLE, ui->actionRectangle->shortcut().toString(QKeySequence::NativeText));
    menu->setShortcut(Shapes::ELLIPSE, ui->actionEllipse->shortcut().toString(QKeySequence::NativeText));
}

void MainWindow::setSelectionActions()
{
    connect(ui->actionDelete, &QAction::triggered, m_paintArea, &PaintArea::deleteSelection);
    connect(ui->actionCrop, &QAction::triggered, m_paintArea, &PaintArea::cropToSelection);
    connect(ui->actionDeselect, &QAction::triggered, m_paintArea, &PaintArea::dropSelection);
    connect(ui->actionCut, &QAction::triggered, this, [this]() {
        m_paintArea->copyImage();
        m_paintArea->deleteSelection();
    });
    connect(ui->actionSelect_all, &QAction::triggered, this, [this]() {
        ui->actionSelect->trigger();
        m_paintArea->selectAll();
    });
    connect(m_paintArea, &PaintArea::selectionChanged, this, [this](bool hasSelection) {
        ui->actionCut->setEnabled(hasSelection);
        ui->actionDelete->setEnabled(hasSelection);
        ui->actionCrop->setEnabled(hasSelection);
        ui->actionDeselect->setEnabled(hasSelection);
    });
}

void MainWindow::setTextDialog()
{
    m_textDialog = new TextDialog(this);
    connect(m_paintArea, &PaintArea::textRequested, this, [this](const QPoint& position) {
        m_textPosition = position;
        m_textDialog->clearText();
        m_textDialog->open();
    });
    connect(m_textDialog, &TextDialog::textChanged, this, [this]() {
        if (m_textDialog->isVisible()) {
            m_paintArea->previewText(m_textPosition, m_textDialog->text(), m_textDialog->textFont());
        }
    });
    connect(m_textDialog, &QDialog::finished, this, [this](int result) {
        m_paintArea->drawText(m_textPosition, result == QDialog::Accepted ? m_textDialog->text() : QString(), m_textDialog->textFont());
    });
}

void MainWindow::setStatusBar()
{
    auto icon = new QLabel(this);
    icon->setPixmap(QIcon(QStringLiteral(":/icons/resize.png")).pixmap(16, 16));
    m_dimensionsLabel = new QLabel(this);
    m_dimensionsLabel->setToolTip(tr("Width and height of the picture"));
    ui->statusBar->addWidget(icon);
    ui->statusBar->addWidget(m_dimensionsLabel);

    auto zoom = new ZoomSlider();
    connect(zoom->slider(), &QSlider::valueChanged, m_paintArea, &PaintArea::setZoom);
    ui->statusBar->addPermanentWidget(zoom);
}

void MainWindow::setOptionsBar()
{
    m_optionsBar = new OptionsBar(this);
    m_optionsBar->setPenWidth(m_paintArea->pen().width());
    m_optionsBar->setStrokeColor(m_paintArea->pen().color());
    m_optionsBar->setFillColor(m_paintArea->brush().color());
    m_optionsBar->setAntialiasing(m_paintArea->antialiasingEnabled());
    connect(m_optionsBar, &OptionsBar::penWidthChanged, m_paintArea, &PaintArea::setPenWidth);
    connect(m_optionsBar, &OptionsBar::strokeColorChanged, m_paintArea, &PaintArea::setPenColor);
    connect(m_optionsBar, &OptionsBar::fillColorChanged, m_paintArea, &PaintArea::setBrushColor);
    connect(m_optionsBar, &OptionsBar::antialiasingChanged, m_paintArea, &PaintArea::setAntialiasingEnabled);
    connect(m_paintArea, &PaintArea::colorPicked, m_optionsBar, &OptionsBar::setStrokeColor);
    ui->optionsToolBar->addWidget(m_optionsBar);
}

void MainWindow::setDock()
{
    // not static: every window needs its own label, the dock deletes it
    QLabel* title = new QLabel(QStringLiteral("Layers"));
    title->setAlignment(Qt::AlignHCenter);
    m_dock.setTitleBarWidget(title);
    m_dock.setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_dock.setWidget(m_layersList);
    m_layersList->setPaintWidget(m_paintArea->paintWidget());
    addDockWidget(Qt::RightDockWidgetArea, &m_dock);
}

bool MainWindow::saveImage()
{
    // An opened GIF, for example, can be read but not written: ask for a new name
    if (QFileInfo(m_filePath).isFile() && hasWritableSuffix(m_filePath)) {
        return saveImageTo(m_filePath);
    }

    QString filter;
    QString path = QFileDialog::getSaveFileName(this, tr("Save image"), PICTURES_PATH, SAVE_FILTER, &filter);
    if (path.isEmpty()) {
        return false;
    }
    if (!hasWritableSuffix(path)) {
        if (filter.startsWith(QLatin1String("JPEG"))) {
            path += QStringLiteral(".jpg");
        } else if (filter.startsWith(QLatin1String("BMP"))) {
            path += QStringLiteral(".bmp");
        } else {
            path += QStringLiteral(".png");
        }
        // The file dialog only asked about the name without the extension
        if (QFileInfo(path).exists()
                && QMessageBox::question(this, tr("Save image"), tr("%1 already exists. Replace it?").arg(QFileInfo(path).fileName()),
                                         QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            return false;
        }
    }
    return saveImageTo(path);
}

bool MainWindow::saveImageTo(const QString& path)
{
    const QString name = QFileInfo(path).fileName();
    if (!m_paintArea->saveImage().save(path)) {
        ui->statusBar->showMessage(tr("Can't save to %1").arg(name), MESSAGE_TIMEOUT);
        return false;
    }
    m_filePath = path;
    m_fileName = name;
    m_modified = false;
    ui->statusBar->showMessage(tr("Saved image to %1").arg(name), MESSAGE_TIMEOUT);
    return true;
}

bool MainWindow::confirmDiscard()
{
    if (!m_modified) {
        return true;
    }
    switch (QMessageBox::question(this, windowTitle(), tr("Save changes to %1?").arg(m_fileName),
                                  QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel)) {
    case QMessageBox::Yes:
        return saveImage(); // keep the picture if it was not saved
    case QMessageBox::No:
        return true;
    default:
        return false;
    }
}

void MainWindow::on_actionNew_image_triggered()
{
    if (!confirmDiscard()) {
        return;
    }
    auto dlg = new NewImageDialog(this);
    dlg->setWindowModality(Qt::WindowModal);
    if (dlg->exec()) {
        m_paintArea->setBlankLayer(dlg->width(), dlg->height(), dlg->color());
        m_fileName = DEFAULT_FILE_NAME;
        m_filePath.clear();
        m_paintArea->resetHistory();
        m_modified = false;
    }
}

void MainWindow::on_actionPaste_triggered()
{
    // With the select tool, the pasted image can be moved
    if (!QApplication::clipboard()->image().isNull()) {
        ui->actionSelect->trigger();
    }
    if (!m_paintArea->pasteImage()) {
        ui->statusBar->showMessage(QStringLiteral("Clipboard doesn't contain acceptable image"), MESSAGE_TIMEOUT);
    }
}


void MainWindow::on_actionAbout_triggered()
{
    static const QString copyright = QStringLiteral(
                "<p>RetroPaint is based on QtPaint, modified by the RetroShare Team as a RetroShare plugin.</p>"
                 "<p>Copyright 2017 <a href='https://github.com/SillyLossy/'>SillyLossy</a></p>"
                 "<p>RetroPaint is free software: you can redistribute it and/or modify "
                 "it under the terms of the Lesser GNU General Public License as published by "
                 "the Free Software Foundation, either version 3 of the License, or "
                 "(at your option) any later version.</p>"
                 "<p>RetroPaint is distributed in the hope that it will be useful, "
                 "but WITHOUT ANY WARRANTY; without even the implied warranty of "
                 "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the "
                 "Lesser GNU General Public License for more details</p>"
                 "<p>You should have received a copy of the Lesser GNU General Public License "
                 "along with RetroPaint. If not, see <a href='http://www.gnu.org/licenses/'>GNU.org</a>.</p>"
                 "<p>Uses icons from Oxygen theme by The Oxygen Team (LGPL v3): "
                 "<a href='https://github.com/KDE/oxygen-icons5'>their GitHub</a>.</p>");
    QMessageBox msgBox(this);
    QIcon icon;
    icon.addFile(QStringLiteral(":/icons/app.png"));
    msgBox.setWindowTitle(QStringLiteral("About"));
    msgBox.setIconPixmap(icon.pixmap(QSize(64, 64)));
    msgBox.setTextFormat(Qt::RichText);   //this is what makes the links clickable
    msgBox.setText(copyright);
    msgBox.exec();
}

void MainWindow::on_actionCopy_triggered()
{
    m_paintArea->copyImage();
}

void MainWindow::closeEvent(QCloseEvent* e)
{
    e->setAccepted(confirmDiscard());
}

PaintArea* MainWindow::paintArea() const
{
    return m_paintArea;
}

void MainWindow::on_actionFlip_horizontal_triggered()
{
    m_paintArea->transform(PaintArea::FLIP_HORIZONTAL);
}

void MainWindow::on_actionFlip_vertical_triggered()
{
    m_paintArea->transform(PaintArea::FLIP_VERTICAL);
}

void MainWindow::on_actionRotate_left_triggered()
{
    m_paintArea->transform(PaintArea::ROTATE_LEFT);
}

void MainWindow::on_actionRotate_right_triggered()
{
    m_paintArea->transform(PaintArea::ROTATE_RIGHT);
}

void MainWindow::on_actionLayers_triggered(bool checked)
{
    m_dock.setVisible(checked);
}

void MainWindow::on_actionSend_triggered()
{
    QImage img = m_paintArea->getImage();
    QString html;
    QImage opt;
    if(ImageUtil::optimizeSizeHtml(html, img, opt, -1, MAX_LOBBY_MSG_SIZE)){
        rsChats->sendChat(ChatId(chatId), html.toUtf8().constData());
    }
}

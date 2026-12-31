/*******************************************************************************
 * optionsbar.cpp                                                              *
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


#include "optionsbar.h"
#include "ui_optionsbar.h"
#include "paintarea.h"

#include <QAbstractItemView>
#include <QIntValidator>
#include <QLineEdit>
#include <QPainter>
#include <QStyledItemDelegate>

static const int PEN_WIDTHS[] = { 1, 2, 3, 5, 8, 10, 15, 20, 30, 40, 60, 80, 100, 125 };

namespace {

// Shows every size in the list as a line of that thickness
class PenWidthDelegate : public QStyledItemDelegate {
public:
    explicit PenWidthDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        return QSize(150, qMax(option.fontMetrics.height(), lineWidth(index)) + 6);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QStyledItemDelegate::paint(painter, option, index);
        const QPalette::ColorRole role = option.state & QStyle::State_Selected ? QPalette::HighlightedText : QPalette::Text;
        const int textWidth = option.fontMetrics.boundingRect(QStringLiteral("0000")).width() + 12;
        QRect line = option.rect.adjusted(textWidth, 0, -8, 0);
        line.setHeight(lineWidth(index));
        line.moveTop(option.rect.top() + (option.rect.height() - line.height()) / 2);
        painter->fillRect(line, option.palette.color(role));
    }

private:
    static int lineWidth(const QModelIndex& index)
    {
        // The biggest ones would make the list too long
        return qMin(index.data(Qt::DisplayRole).toInt(), 22);
    }
};

}

OptionsBar::OptionsBar(QWidget* parent) : QWidget(parent), ui(new Ui::OptionsBar)
{
    ui->setupUi(this);

    // Brush size
    for (int width : PEN_WIDTHS) {
        ui->penWidthComboBox->addItem(QString::number(width));
    }
    ui->penWidthComboBox->setItemDelegate(new PenWidthDelegate(this));
    ui->penWidthComboBox->view()->setMinimumWidth(170);
    ui->penWidthComboBox->setValidator(new QIntValidator(PaintArea::MIN_PEN_WIDTH, PaintArea::MAX_PEN_WIDTH, this));
    connect(ui->penWidthComboBox, &QComboBox::currentTextChanged, this, [this]() {
        if (ui->penWidthComboBox->lineEdit()->hasAcceptableInput()) {
            emit penWidthChanged(penWidth());
        }
    });
    // Give the keyboard back, otherwise the shortcuts of the tools do not work
    connect(ui->penWidthComboBox->lineEdit(), &QLineEdit::returnPressed, ui->penWidthComboBox, &QWidget::clearFocus);
    connect(ui->penWidthComboBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::activated), ui->penWidthComboBox, &QWidget::clearFocus);
    connect(ui->increaseButton, &QToolButton::clicked, this, &OptionsBar::increasePenWidth);
    connect(ui->decreaseButton, &QToolButton::clicked, this, &OptionsBar::decreasePenWidth);

    // Colors
    connect(ui->colorPalette, &ColorPalette::strokeColorPicked, this, &OptionsBar::setStrokeColor);
    connect(ui->colorPalette, &ColorPalette::fillColorPicked, this, &OptionsBar::setFillColor);
    connect(ui->strokeColorLabel->dialog(), &QColorDialog::colorSelected, this, &OptionsBar::setStrokeColor);
    connect(ui->fillColorLabel->dialog(), &QColorDialog::colorSelected, this, &OptionsBar::setFillColor);

    connect(ui->antialiasingCheckBox, &QCheckBox::toggled, this, &OptionsBar::antialiasingChanged);
}

OptionsBar::~OptionsBar()
{
    delete ui;
}

int OptionsBar::penWidth() const
{
    return qBound<int>(PaintArea::MIN_PEN_WIDTH, ui->penWidthComboBox->currentText().toInt(), PaintArea::MAX_PEN_WIDTH);
}

void OptionsBar::setPenWidth(int width)
{
    ui->penWidthComboBox->setEditText(QString::number(qBound<int>(PaintArea::MIN_PEN_WIDTH, width, PaintArea::MAX_PEN_WIDTH)));
}

void OptionsBar::increasePenWidth()
{
    const int width = penWidth();
    setPenWidth(width < 10 ? width + 1 : (width / 5 + 1) * 5);
}

void OptionsBar::decreasePenWidth()
{
    const int width = penWidth();
    setPenWidth(width <= 10 ? width - 1 : (width - 1) / 5 * 5);
}

void OptionsBar::setAntialiasing(bool enabled)
{
    ui->antialiasingCheckBox->setChecked(enabled);
}

void OptionsBar::setStrokeColor(const QColor& color)
{
    ui->strokeColorLabel->setColor(color);
    ui->colorPalette->addCustomColor(color); // ignores the default colors
    emit strokeColorChanged(color);
}

void OptionsBar::setFillColor(const QColor& color)
{
    ui->fillColorLabel->setColor(color);
    ui->colorPalette->addCustomColor(color);
    emit fillColorChanged(color);
}

void OptionsBar::openStrokeColorDialog()
{
    ui->strokeColorLabel->openColorSelectionDialog();
}

/*******************************************************************************
 * textdialog.cpp                                                              *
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


#include "textdialog.h"
#include "ui_textdialog.h"

TextDialog::TextDialog(QWidget* parent) : QDialog(parent), ui(new Ui::TextDialog)
{
    ui->setupUi(this);
    connect(ui->textEdit, &QPlainTextEdit::textChanged, this, &TextDialog::textChanged);
    connect(ui->fontComboBox, &QFontComboBox::currentFontChanged, this, &TextDialog::textChanged);
    connect(ui->sizeSpinBox, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, &TextDialog::textChanged);
    connect(ui->boldButton, &QToolButton::toggled, this, &TextDialog::textChanged);
    connect(ui->italicButton, &QToolButton::toggled, this, &TextDialog::textChanged);
}

TextDialog::~TextDialog()
{
    delete ui;
}

QString TextDialog::text() const
{
    return ui->textEdit->toPlainText();
}

QFont TextDialog::textFont() const
{
    QFont font = ui->fontComboBox->currentFont();
    font.setPixelSize(ui->sizeSpinBox->value()); // pixels of the picture
    font.setBold(ui->boldButton->isChecked());
    font.setItalic(ui->italicButton->isChecked());
    return font;
}

void TextDialog::clearText()
{
    ui->textEdit->clear();
    ui->textEdit->setFocus();
}

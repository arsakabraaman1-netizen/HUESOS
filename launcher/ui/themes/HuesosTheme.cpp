// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2024 Tayou <git@tayou.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2024-2024 Freesm Launcher Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */
#include "HuesosTheme.h"

#include <QObject>

QString HuesosTheme::id()
{
    return "huesos";
}

QString HuesosTheme::name()
{
    return QObject::tr("Classic");
}

QPalette HuesosTheme::colorScheme()
{
    QPalette p;
    p.setColor(QPalette::Window, QColor("#101216"));
    p.setColor(QPalette::WindowText, QColor("#F2F5FA"));
    p.setColor(QPalette::Base, QColor("#171B22"));
    p.setColor(QPalette::AlternateBase, QColor("#1D232D"));
    p.setColor(QPalette::ToolTipBase, QColor("#1D232D"));
    p.setColor(QPalette::ToolTipText, QColor("#F2F5FA"));
    p.setColor(QPalette::Text, QColor("#F2F5FA"));
    p.setColor(QPalette::Button, QColor("#1D232D"));
    p.setColor(QPalette::ButtonText, QColor("#F2F5FA"));
    p.setColor(QPalette::BrightText, QColor("#F2F5FA"));
    p.setColor(QPalette::Link, QColor("#48BFFF"));
    p.setColor(QPalette::Highlight, QColor("#48BFFF"));
    p.setColor(QPalette::HighlightedText, QColor("#101216"));
    p.setColor(QPalette::PlaceholderText, QColor("#929CAB"));
    return fadeInactive(p, fadeAmount(), fadeColor());
}

double HuesosTheme::fadeAmount()
{
    return 0.5;
}

QColor HuesosTheme::fadeColor()
{
    return QColor("#929CAB");
}

bool HuesosTheme::hasStyleSheet()
{
    return true;
}

QString HuesosTheme::appStyleSheet()
{
    return R"qss(
QMainWindow, QDialog { background: #101216; }
QToolBar { background: #171B22; border: 0; padding: 8px; spacing: 6px; }
QToolButton, QPushButton { background: #1D232D; border: 1px solid #2A3240; border-radius: 8px; padding: 7px 14px; }
QToolButton:hover, QPushButton:hover { border-color: #48BFFF; }
QToolButton:pressed, QPushButton:pressed { background: #171B22; }
QPushButton:default { background: #48BFFF; color: #101216; font-weight: 600; }
QPushButton:disabled, QToolButton:disabled { color: #5F6875; }
QLineEdit, QComboBox, QSpinBox, QPlainTextEdit, QTextEdit { background: #171B22; border: 1px solid #2A3240; border-radius: 6px; padding: 5px; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border-color: #48BFFF; }
QMenu { background: #1D232D; border: 1px solid #2A3240; }
QMenu::item:selected { background: #2A3240; }
InstanceView { background: #101216; }
QStatusBar { background: #171B22; color: #929CAB; }
QProgressBar { border: 0; border-radius: 4px; background: #1D232D; text-align: center; }
QProgressBar::chunk { background: #668CFF; border-radius: 4px; }
)qss";
}
QString HuesosTheme::tooltip()
{
    return "";
}

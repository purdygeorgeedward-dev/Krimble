// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble 2026-11-28: the "Black and White" theme's style sheet, the one-bit look of early 1990s desktop graphics apps
// (George's refs docs/krimble-refs/1000445497-99.png: "Make a theme that looks just like this. Call it black and white.").
// White panels, black text, thin black lines, selections in reverse (black with white text). Added after the common sheet so it wins.
#pragma once

#include <QString>

inline QString krimbleBlackWhiteStyleSheet()
{
    return QStringLiteral(R"KRIMBLE(
* { color: #000000; }
QMainWindow, QDialog, QDockWidget, QDockWidget > QWidget, QMenu, QMenuBar, QStatusBar, QToolBar, QTabWidget::pane { background: #ffffff; }
QMenuBar { border-bottom: 1px solid #000000; }
QMenuBar::item { background: transparent; color: #000000; }
QMenuBar::item:selected, QMenuBar::item:pressed { background: #000000; color: #ffffff; }
QMenu { border: 1px solid #000000; }
QMenu::item { background: transparent; color: #000000; }
QMenu::item:selected { background: #000000; color: #ffffff; }
QMenu::item:disabled { color: #808080; }
QMenu::separator { height: 1px; background: #808080; margin: 3px 0px; }
QDialog { border: 2px solid #000000; }
QStatusBar { border-top: 1px solid #000000; }
QDockWidget { border: 1px solid #000000; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QAbstractItemView, QTextEdit, QPlainTextEdit { background: #ffffff; color: #000000; border: 1px solid #000000; selection-background-color: #000000; selection-color: #ffffff; }
QAbstractItemView::item:selected { background: #000000; color: #ffffff; }
QComboBox QAbstractItemView { border: 1px solid #000000; }
QTabBar::tab { background: #ffffff; color: #000000; border: 1px solid #000000; }
QTabBar::tab:selected { background: #000000; color: #ffffff; }
QToolTip { background: #ffffff; color: #000000; border: 1px solid #000000; }
QCheckBox::indicator, QRadioButton::indicator { background: #ffffff; border: 1px solid #000000; }
QCheckBox::indicator:checked, QRadioButton::indicator:checked { background: #000000; }
QScrollBar:vertical { background: #ffffff; width: 18px; border: 1px solid #000000; }
QScrollBar:horizontal { background: #ffffff; height: 18px; border: 1px solid #000000; }
QScrollBar::handle { background: #ffffff; border: 1px solid #000000; }
QScrollBar::handle:vertical { min-height: 36px; }
QScrollBar::handle:horizontal { min-width: 36px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: #c0c0c0; }
)KRIMBLE");
}

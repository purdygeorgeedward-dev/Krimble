// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble 2026-11-28: the "Brimstone" theme's style sheet, the early-1990s desktop look (George's refs docs/krimble-refs/1000445500-02:
// "Can you make one like this?"; "Call the new theme Brimstone."). Gray panels, white menus and fields, navy selections with white text,
// thin black lines. Raised buttons are drawn by KrimbleButtonStyle and KoToolBoxButton. Added after the common sheet so it wins.
#pragma once

#include <QString>

inline QString krimbleBrimstoneStyleSheet()
{
    return QStringLiteral(R"KRIMBLE(
* { color: #000000; }
QMainWindow, QDialog, QDockWidget, QDockWidget > QWidget, QStatusBar, QToolBar, QTabWidget::pane { background: #c0c0c0; }
QMenuBar { background: #ffffff; border-bottom: 1px solid #000000; }
QMenuBar::item { background: transparent; color: #000000; }
QMenuBar::item:selected, QMenuBar::item:pressed { background: #000080; color: #ffffff; }
QMenu { background: #ffffff; border: 1px solid #000000; }
QMenu::item { background: transparent; color: #000000; }
QMenu::item:selected { background: #000080; color: #ffffff; }
QMenu::item:disabled { color: #808080; }
QMenu::separator { height: 1px; background: #000000; margin: 3px 0px; }
QDialog { border: 2px solid #000080; }
QStatusBar { border-top: 1px solid #000000; }
QDockWidget { border: 1px solid #000000; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QAbstractItemView, QTextEdit, QPlainTextEdit { background: #ffffff; color: #000000; border: 1px solid #000000; selection-background-color: #000080; selection-color: #ffffff; }
QAbstractItemView::item:selected { background: #000080; color: #ffffff; }
QTabBar::tab { background: #c0c0c0; color: #000000; border: 1px solid #000000; }
QTabBar::tab:selected { background: #ffffff; }
QToolTip { background: #ffffe1; color: #000000; border: 1px solid #000000; }
QCheckBox::indicator, QRadioButton::indicator { background: #ffffff; border: 1px solid #000000; }
QCheckBox::indicator:checked, QRadioButton::indicator:checked { background: #000000; }
QScrollBar:vertical { background: #c0c0c0; width: 18px; border: 1px solid #000000; }
QScrollBar:horizontal { background: #c0c0c0; height: 18px; border: 1px solid #000000; }
QScrollBar::handle { background: #c0c0c0; border: 1px solid #000000; border-top-color: #ffffff; border-left-color: #ffffff; }
QScrollBar::handle:vertical { min-height: 36px; }
QScrollBar::handle:horizontal { min-width: 36px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: #e0e0e0; }
)KRIMBLE");
}

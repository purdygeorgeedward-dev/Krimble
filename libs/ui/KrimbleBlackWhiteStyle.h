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
/* Krimble 2026-11-29: a pressed or switched-on button is black, so its words are white (the old Mac look) */
QPushButton:pressed, QPushButton:checked, QDialog QToolButton:pressed, QDialog QToolButton:checked { color: #ffffff; }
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
/* 2026-11-30 10:15 MST (.86, George: "On the black and white theme it needs an outer black line and white interior to match the
   proportions of the old Mac version. A frame."): white room between the toolbox's black outline and its tool grid. On the old Mac
   the outline is 1 line, the white room 2 lines and a tool cell about 21 lines; here a cell is about 36 units, so 4 units of white. */
KoToolBoxScrollArea { background: #ffffff; margin: 4px; }
/* 2026-12-01 (George, old Mac ref: "Black and white theme still has unfinished toolbar. It should look like this."): under the
   tool grid, the color wells and the two gadgets each sit in their own black-outlined box, as on the old Mac */
QFrame#krimbleWellsBox, QFrame#krimbleModesBox { background: #ffffff; border: 1px solid #000000; padding: 4px; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QAbstractItemView, QTextEdit, QPlainTextEdit { background: #ffffff; color: #000000; border: 1px solid #000000; selection-background-color: #000000; selection-color: #ffffff; }
QAbstractItemView::item:selected { background: #000000; color: #ffffff; }
QComboBox QAbstractItemView { border: 1px solid #000000; }
QTabBar::tab { background: #ffffff; color: #000000; border: 1px solid #000000; }
QTabBar::tab:selected { background: #000000; color: #ffffff; }
/* 2026-12-06 9:26 PM MST (.90 list 3 in every theme): the New dialog's page area stays white, as Chicago's QTabWidget pane (its selected tab is the inverted black one) */
QStackedWidget#m_widgetStack { background: #ffffff; }
QToolTip { background: #ffffff; color: #000000; border: 1px solid #000000; }
QCheckBox::indicator, QRadioButton::indicator { background: #ffffff; border: 1px solid #000000; }
QCheckBox::indicator:checked, QRadioButton::indicator:checked { background: #000000; }
/* Krimble 2026-11-29 (George, ref 1000445749.jpg, "All"): scroll bars are drawn by the app style (KrimbleButtonStyle.h),
   the old Mac scroll bar; the sheet rules are kept below the sheet, commented out. */
)KRIMBLE");
}
// Old Black and White scroll bar rules (Nov 28), taken out of the sheet 2026-11-29:
// QScrollBar:vertical { background: #ffffff; width: 18px; border: 1px solid #000000; }
// QScrollBar:horizontal { background: #ffffff; height: 18px; border: 1px solid #000000; }
// QScrollBar::handle { background: #ffffff; border: 1px solid #000000; }
// QScrollBar::handle:vertical { min-height: 36px; }
// QScrollBar::handle:horizontal { min-width: 36px; }
// QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; }
// QScrollBar::add-page, QScrollBar::sub-page { background: #c0c0c0; }

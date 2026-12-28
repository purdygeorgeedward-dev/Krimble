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
/* QMenuBar { background: #ffffff; border-bottom: 1px solid #000000; } */
/* 2026-12-05 5:16 PM MST (George: "Brimstone has a flat white menu bar. It looks odd." "by the time Ps was in common use people were in
   Windows 95, so there was a lot of gray with bevels."): the menu bar is Brimstone's gray with a bevel, white above and #808080 below */
QMenuBar { background: #c0c0c0; border-top: 1px solid transparent; border-bottom: 2px solid #808080; }
QMenuBar::item { background: transparent; color: #000000; }
QMenuBar::item:selected, QMenuBar::item:pressed { background: #000080; color: #ffffff; }
/* QMenu { background: #ffffff; border: 1px solid #000000; } */
/* 2026-12-05 5:17 PM MST (George: "Gray with bevels would be better for the Brimstone menu bar." "And gray menus I think."): menus are
   Brimstone's gray with a raised bevel, white top and left, black bottom and right, so a submenu over its menu shows its own edge */
QMenu { background: #c0c0c0; border-style: solid; border-width: 2px; border-top-color: #ffffff; border-left-color: #ffffff; border-bottom-color: #000000; border-right-color: #000000; }
QMenu::item { background: transparent; color: #000000; }
QMenu::item:selected { background: #000080; color: #ffffff; }
QMenu::item:disabled { color: #808080; }
/* QMenu::separator { height: 1px; background: #000000; margin: 3px 0px; } */
QMenu::separator { height: 0px; border-top: 1px solid #808080; border-bottom: 1px solid #ffffff; margin: 3px 2px; }   /* 2026-12-05 5:17 PM MST: a grooved line on the gray menu */
QDialog { border: 2px solid #000080; }
QStatusBar { border-top: 1px solid #000000; }
QDockWidget { border: 1px solid #000000; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QAbstractItemView, QTextEdit, QPlainTextEdit { background: #ffffff; color: #000000; border: 1px solid #000000; selection-background-color: #000080; selection-color: #ffffff; }
QAbstractItemView::item:selected { background: #000080; color: #ffffff; }
QTabBar::tab { background: #c0c0c0; color: #000000; border: 1px solid #000000; }
QTabBar::tab:selected { background: #ffffff; }
/* 2026-12-06 9:26 PM MST (.90 list 3 in every theme): the New dialog's page area has this theme's selected tab color */
QStackedWidget#m_widgetStack { background: #ffffff; }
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
/* 2026-12-05 5:15 PM MST (George, Brimstone vs the old v4 and v6 toolboxes: "Do the white parts in the icons and the other changes."
   "Try to match as much as you can, please."): the color squares and the Quick Mask and Screen Mode buttons each sit in a sunken box,
   as on the old toolboxes: dark gray top and left, white bottom and right, a black line inside */
QFrame#krimbleWellsBox, QFrame#krimbleModesBox { background: #c0c0c0; border-style: solid; border-width: 2px; border-top-color: #808080; border-left-color: #808080; border-bottom-color: #ffffff; border-right-color: #ffffff; padding: 3px; }
)KRIMBLE");
}

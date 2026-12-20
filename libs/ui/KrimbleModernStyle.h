// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble 2026-11-28: the "Modern" theme's style sheet, after the industry standard's optional modern interface
// (George's refs docs/krimble-refs/1000445505-15: "Modern theme. Match colors and button style."; "They're not going to get the drop on us.").
// Neutral dark grays (#1e1e1e, #262626, #323232), rounded panels and menus, dark rounded fields with a gray outline, a blue accent (#1473e6).
// Outlined pill buttons are drawn by KrimbleButtonStyle. Added after the common sheet so it wins.
#pragma once

#include <QString>

inline QString krimbleModernStyleSheet()
{
    return QStringLiteral(R"KRIMBLE(
* { color: #d6d6d6; }
QMainWindow, QStatusBar { background: #1e1e1e; }
/* QDialog, QDockWidget > QWidget, QToolBar, QTabWidget::pane { background: #323232; } */
/* 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct."): core #2C2C2C */
QDialog, QDockWidget > QWidget, QToolBar, QTabWidget::pane { background: #2c2c2c; }
/* QMenuBar { background: #262626; border: none; } */
/* QMenuBar::item:selected, QMenuBar::item:pressed { background: #3d3d3d; } */
/* Krimble 2026-11-29 (George, ref 1000445751.jpg: "Match the menu bar color for dark modern."): sampled #4d4d4d */
QMenuBar { background: #4d4d4d; border: none; }
QMenuBar::item { background: transparent; color: #d6d6d6; }
QMenuBar::item:selected, QMenuBar::item:pressed { background: #5e5e5e; }
QMenu { background: #000000; border: 1px solid #3f3f3f; border-radius: 8px; }
/* Dock-owned popup menus are intentionally left to Qt by KrimbleButtonStyle. */
QDockWidget > QMenu { background: #000000; color: #d6d6d6; border: 1px solid #3f3f3f; border-radius: 8px; }
QMenu::item { background: transparent; color: #d6d6d6; }
QMenu::item:selected { background: #1473e6; color: #ffffff; }
QMenu::item:disabled { color: #7a7a7a; }
QMenu::separator { height: 1px; background: #3f3f3f; margin: 4px 10px; }
QDialog { border: 1px solid #1a1a1a; }
QDockWidget { border: 1px solid #1a1a1a; }
/* Black input and picker surfaces are intentional in Dark Modern. Keep the
   gray dialog surfaces separate so the fields don't blend into the panel. */
QLineEdit, QAbstractSpinBox, QComboBox, QTextEdit, QPlainTextEdit {
    background-color: #000000;
    color: #f2f2f2;
    border: 1px solid #626262;
    border-radius: 4px;
    selection-background-color: #1473e6;
    selection-color: #ffffff;
}
QComboBox QLineEdit, QAbstractSpinBox QLineEdit { background-color: #000000; border: none; }
QLineEdit:focus, QAbstractSpinBox:focus, QComboBox:focus, QTextEdit:focus, QPlainTextEdit:focus { border-color: #1473e6; }
QLineEdit:disabled, QAbstractSpinBox:disabled, QComboBox:disabled, QTextEdit:disabled, QPlainTextEdit:disabled { color: #a0a0a0; }
QAbstractItemView, QComboBox QAbstractItemView {
    background-color: #000000;
    alternate-background-color: #0c0c0c;
    color: #f2f2f2;
    border: 1px solid #626262;
    selection-background-color: #1473e6;
    selection-color: #ffffff;
}
QAbstractItemView:disabled, QComboBox QAbstractItemView:disabled { color: #a0a0a0; }
QAbstractItemView::item:selected { background: #1473e6; color: #ffffff; }
QTabBar::tab { background: #262626; color: #b0b0b0; border-top-left-radius: 8px; border-top-right-radius: 8px; }
/* Krimble 2026-11-29 ("Make sure the text doesn't exceed the area"): room around the words so they stay inside their tab */
QTabBar::tab { padding: 4px 12px; }
/* QTabBar::tab:selected { background: #323232; color: #ffffff; font-weight: bold; } */
/* Krimble 2026-11-29 (George: "Make sure the text doesn't exceed the area if the places it appears."): no bold on the selected tab; Qt sizes tabs for normal text, so bold words ran past the tab into the next one */
QTabBar::tab:selected { background: #323232; color: #ffffff; }
/* 2026-12-06 9:26 PM MST (.90 list 3 in every theme): the New dialog's page area has this theme's selected tab color */
QStackedWidget#m_widgetStack { background: #323232; }
QToolTip { background: #2c2c2c; color: #d6d6d6; border: 1px solid #4b4b4b; border-radius: 4px; }
QCheckBox::indicator { border: 1px solid #a0a0a0; border-radius: 3px; background: #000000; }
QCheckBox::indicator:checked { background: #1473e6; border-color: #1473e6; }
/* 2026-12-01 (George: "Fix it so all scrollbars everywhere in the app look the same. Always"): this theme's own scroll bar rules are off, so the app style draws every scroll bar (thick, with grip ridges, colored from the theme) */
/* QScrollBar:vertical { background: #262626; width: 14px; border: none; } */
/* QScrollBar:horizontal { background: #262626; height: 14px; border: none; } */
/* QScrollBar::handle { background: #5a5a5a; border-radius: 5px; margin: 2px; } */
/* QScrollBar::handle:vertical { min-height: 36px; } */
/* QScrollBar::handle:horizontal { min-width: 36px; } */
/* QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; } */
/* QScrollBar::add-page, QScrollBar::sub-page { background: none; } */
)KRIMBLE");
}

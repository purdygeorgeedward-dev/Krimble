// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble 2026-11-28: the "Charcoal" theme's style sheet, after the industry standard's pre-Spectrum dark interface
// (George's refs docs/krimble-refs/1000445517-32: "Emulate this style perfectly. Tabs, everything."; demo: "Perfect.").
// Panels #535353, tab strips #424242 with the active tab in the panel color and bold, image area #282828, square corners,
// light menus with a light blue hover, fields #454545. Outlined pill buttons are drawn by KrimbleButtonStyle (as in Modern).
#pragma once

#include <QString>

inline QString krimbleCharcoalStyleSheet()
{
    return QStringLiteral(R"KRIMBLE(
/* Krimble 2026-11-30 12:40 MST (.86): the theme is now named Cat Grey. George's values picked from the regular Ps: "Large UI areas show as #535353, toolbox icons in #E7E7E7, #393939 inside the selected tool." */
* { color: #d6d6d6; }
QMainWindow, QStatusBar, QMenuBar, QToolBar { background: #535353; }
QDialog, QDockWidget > QWidget, QTabWidget::pane { background: #535353; }
QMenuBar { border: none; }
QMenuBar::item { background: transparent; color: #d6d6d6; }
QMenuBar::item:selected, QMenuBar::item:pressed { background: #666666; }
/* Krimble 2026-11-29 (George, ref 1000445750.jpg: "Charcoal will have a black bar with white text like the image. Try to match the greys."): the menu bar is black with white words */
QMenuBar { background: #000000; }
QMenuBar::item { color: #ffffff; }
QMenuBar::item:selected, QMenuBar::item:pressed { background: #333333; color: #ffffff; }
QMenu { background: #f0f0f0; border: 1px solid #c8c8c8; }
QMenu::item { background: transparent; color: #1a1a1a; }
/* QMenu::item:selected { background: #91c9f7; color: #000000; } */
/* 2026-11-30 12:50 MST (.86, George: "Use our blue selection color and white text for selection"): Krimble's blue #0b87dd (KrimbleCommonStyle.h) with white words */
QMenu::item:selected { background: #0b87dd; color: #ffffff; }
QMenu::item:disabled { color: #a0a0a0; }
QMenu::separator { height: 1px; background: #c8c8c8; margin: 3px 6px; }
QDialog { border: 1px solid #282828; }
QDockWidget { border: 1px solid #282828; }
QLineEdit, QSpinBox, QDoubleSpinBox, QTextEdit, QPlainTextEdit { background: #454545; color: #d6d6d6; border: 1px solid #3a3a3a; border-radius: 2px; selection-background-color: #0b87dd; selection-color: #ffffff; }   /* 12:50 MST: was #1471af */
QComboBox { background: #535353; color: #d6d6d6; border: 1px solid #3a3a3a; border-radius: 2px; }
/* QAbstractItemView { background: #535353; color: #d6d6d6; border: 1px solid #3a3a3a; selection-background-color: #696969; selection-color: #ffffff; } */
/* QAbstractItemView::item:selected { background: #696969; color: #ffffff; } */
/* 12:50 MST (George, as above): list selection in Krimble's blue with white words */
QAbstractItemView { background: #535353; color: #d6d6d6; border: 1px solid #3a3a3a; selection-background-color: #0b87dd; selection-color: #ffffff; }
QAbstractItemView::item:selected { background: #0b87dd; color: #ffffff; }
QTabBar::tab { background: #424242; color: #b4b4b4; border: none; border-radius: 0px; }
/* Krimble 2026-11-29 ("Make sure the text doesn't exceed the area"): room around the words so they stay inside their tab */
QTabBar::tab { padding: 4px 12px; }
/* QTabBar::tab:selected { background: #535353; color: #ffffff; font-weight: bold; } */
/* Krimble 2026-11-29 (George: "Make sure the text doesn't exceed the area if the places it appears."): no bold on the selected tab; Qt sizes tabs for normal text, so bold words ran past the tab into the next one */
/* QTabBar::tab:selected { background: #535353; color: #ffffff; } */
/* QTabBar::tab:selected { background: #535353; color: #e7e7e7; } */   /* 2026-11-30 12:40 MST: George's tab text #E7E7E7 */
QTabBar::tab:selected { background: #535353; color: #efefed; }   /* 12:45 MST: George's newer value, "#EFEFED Document title text" */
/* 2026-12-06 9:26 PM MST (.90 list 3 in every theme): the New dialog's page area has this theme's selected tab color */
QStackedWidget#m_widgetStack { background: #535353; }
QToolTip { background: #f0f0f0; color: #1a1a1a; border: 1px solid #c8c8c8; }
QCheckBox::indicator { border: 1px solid #a0a0a0; border-radius: 2px; background: #454545; }
QCheckBox::indicator:checked { background: #1471af; border-color: #1471af; }
/* 2026-12-01 (George: "Fix it so all scrollbars everywhere in the app look the same. Always"): this theme's own scroll bar rules are off, so the app style draws every scroll bar (thick, with grip ridges, colored from the theme) */
/* QScrollBar:vertical { background: #424242; width: 14px; border: none; } */
/* QScrollBar:horizontal { background: #424242; height: 14px; border: none; } */
/* QScrollBar::handle { background: #6e6e6e; border-radius: 3px; margin: 2px; } */
/* QScrollBar::handle:vertical { min-height: 36px; } */
/* QScrollBar::handle:horizontal { min-width: 36px; } */
/* QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; } */
/* QScrollBar::add-page, QScrollBar::sub-page { background: none; } */
)KRIMBLE");
}

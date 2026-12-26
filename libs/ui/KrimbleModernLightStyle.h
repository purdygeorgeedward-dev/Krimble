// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble 2026-11-29: the "Light Modern" theme's style sheet: Dark Modern's rules (KrimbleModernStyle.h) in the medium grays of
// (George, Nov 29 2026, ref 1000445754.jpg: "This is light modern." - medium grays: panels #4c4c4c, tab strip #3c3c3c, image area #242424, light text).
// Added after the common sheet so it wins. The first pass (near-white grays, 13:20) is kept below, commented out.
#pragma once

#include <QString>

inline QString krimbleModernLightStyleSheet()
{
    // 2026-12-07 5:45 PM MST ("Show me an actual light modern instead of a second dark modern." 1.0.91 list 20: "“Light Modern” theme
    // is super dark. It looks just like Dark Modern. Why? We have no good light themes."): Light Modern is light again, in the first
    // pass's own grays (near-white panels, dark words; kept below since Nov 29). The medium-gray sheet that replaced it is commented out
    // under "Medium-gray pass". The later fixes (tab padding, no bold selected tab, New dialog page color, scroll bars by the app style) stay.
    // 2026-12-25: George reports Light Modern is too light. Keep its light-theme dark text, blue selections and all existing control geometry; soften only the gray surfaces.
    return QStringLiteral(R"KRIMBLE(
* { color: #2c2c2c; }
QMainWindow, QStatusBar { background: #a8a8a8; }
QDialog, QDockWidget > QWidget, QToolBar, QTabWidget::pane { background: #c8c8c8; }
QMenuBar { background: #bdbdbd; border: none; }
QMenuBar::item { background: transparent; color: #2c2c2c; }
QMenuBar::item:selected, QMenuBar::item:pressed { background: #adadad; }
QMenu { background: #d5d5d5; border: 1px solid #999999; border-radius: 8px; }
QMenu::item { background: transparent; color: #2c2c2c; }
QMenu::item:selected { background: #1473e6; color: #ffffff; }
QMenu::item:disabled { color: #777777; }
QMenu::separator { height: 1px; background: #999999; margin: 4px 10px; }
QDialog { border: 1px solid #999999; }
QDockWidget { border: 1px solid #999999; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QTextEdit, QPlainTextEdit { background: #d5d5d5; color: #2c2c2c; border: 1px solid #858585; border-radius: 4px; selection-background-color: #1473e6; selection-color: #ffffff; }
QAbstractItemView { background: #d5d5d5; color: #2c2c2c; border: 1px solid #999999; selection-background-color: #1473e6; selection-color: #ffffff; }
QAbstractItemView::item:selected { background: #1473e6; color: #ffffff; }
QTabBar::tab { background: #bdbdbd; color: #484848; border-top-left-radius: 8px; border-top-right-radius: 8px; }
QTabBar::tab { padding: 4px 12px; }
QTabBar::tab:selected { background: #c8c8c8; color: #000000; }
QStackedWidget#m_widgetStack { background: #c8c8c8; }
QToolTip { background: #d5d5d5; color: #2c2c2c; border: 1px solid #858585; border-radius: 4px; }
QCheckBox::indicator { border: 1px solid #707070; border-radius: 3px; background: transparent; }
QCheckBox::indicator:checked { background: #1473e6; border-color: #1473e6; }
)KRIMBLE");
}
// First pass, 2026-11-29 13:20 (near-white; not what George meant):
// * { color: #2c2c2c; }
// QMainWindow, QStatusBar { background: #d4d4d4; }
// QDialog, QDockWidget > QWidget, QToolBar, QTabWidget::pane { background: #f5f5f5; }
// QMenuBar { background: #e8e8e8; border: none; }
// QMenuBar::item { background: transparent; color: #2c2c2c; }
// QMenuBar::item:selected, QMenuBar::item:pressed { background: #dadada; }
// QMenu { background: #ffffff; border: 1px solid #cfcfcf; border-radius: 8px; }
// QMenu::item { background: transparent; color: #2c2c2c; }
// QMenu::item:selected { background: #1473e6; color: #ffffff; }
// QMenu::item:disabled { color: #a0a0a0; }
// QMenu::separator { height: 1px; background: #cfcfcf; margin: 4px 10px; }
// QDialog { border: 1px solid #c4c4c4; }
// QDockWidget { border: 1px solid #c4c4c4; }
// QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QTextEdit, QPlainTextEdit { background: #ffffff; color: #2c2c2c; border: 1px solid #b1b1b1; border-radius: 4px; selection-background-color: #1473e6; selection-color: #ffffff; }
// QAbstractItemView { background: #ffffff; color: #2c2c2c; border: 1px solid #cfcfcf; selection-background-color: #1473e6; selection-color: #ffffff; }
// QAbstractItemView::item:selected { background: #1473e6; color: #ffffff; }
// QTabBar::tab { background: #e8e8e8; color: #6e6e6e; border-top-left-radius: 8px; border-top-right-radius: 8px; }
// QTabBar::tab:selected { background: #f5f5f5; color: #000000; font-weight: bold; }
// QToolTip { background: #ffffff; color: #2c2c2c; border: 1px solid #b1b1b1; border-radius: 4px; }
// QCheckBox::indicator { border: 1px solid #707070; border-radius: 3px; background: transparent; }
// QCheckBox::indicator:checked { background: #1473e6; border-color: #1473e6; }
// QScrollBar:vertical { background: #e8e8e8; width: 14px; border: none; }
// QScrollBar:horizontal { background: #e8e8e8; height: 14px; border: none; }
// QScrollBar::handle { background: #b5b5b5; border-radius: 5px; margin: 2px; }
// QScrollBar::handle:vertical { min-height: 36px; }
// QScrollBar::handle:horizontal { min-width: 36px; }
// QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; }
// QScrollBar::add-page, QScrollBar::sub-page { background: none; }
// Medium-gray pass, 2026-11-29 to 2026-12-07 (ref 1000445754.jpg; replaced 2026-12-07 5:45 PM MST, "Show me an actual light modern"):
//     return QStringLiteral(R"KRIMBLE(
// * { color: #d6d6d6; }
// QMainWindow, QStatusBar { background: #242424; }
// QDialog, QDockWidget > QWidget, QToolBar, QTabWidget::pane { background: #4c4c4c; }
// QMenuBar { background: #3c3c3c; border: none; }
// QMenuBar::item { background: transparent; color: #d6d6d6; }
// QMenuBar::item:selected, QMenuBar::item:pressed { background: #5a5a5a; }
// QMenu { background: #444444; border: 1px solid #5c5c5c; border-radius: 8px; }
// QMenu::item { background: transparent; color: #d6d6d6; }
// QMenu::item:selected { background: #1473e6; color: #ffffff; }
// QMenu::item:disabled { color: #7a7a7a; }
// QMenu::separator { height: 1px; background: #5c5c5c; margin: 4px 10px; }
// QDialog { border: 1px solid #333333; }
// QDockWidget { border: 1px solid #333333; }
// QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QTextEdit, QPlainTextEdit { background: #383838; color: #d6d6d6; border: 1px solid #666666; border-radius: 4px; selection-background-color: #1473e6; selection-color: #ffffff; }
// QAbstractItemView { background: #383838; color: #d6d6d6; border: 1px solid #5c5c5c; selection-background-color: #1473e6; selection-color: #ffffff; }
// QAbstractItemView::item:selected { background: #1473e6; color: #ffffff; }
// QTabBar::tab { background: #3c3c3c; color: #b0b0b0; border-top-left-radius: 8px; border-top-right-radius: 8px; }
// /* Krimble 2026-11-29 ("Make sure the text doesn't exceed the area"): room around the words so they stay inside their tab */
// QTabBar::tab { padding: 4px 12px; }
// /* QTabBar::tab:selected { background: #4c4c4c; color: #ffffff; font-weight: bold; } */
// /* Krimble 2026-11-29 (George: "Make sure the text doesn't exceed the area if the places it appears."): no bold on the selected tab; Qt sizes tabs for normal text, so bold words ran past the tab into the next one */
// QTabBar::tab:selected { background: #4c4c4c; color: #ffffff; }
// /* 2026-12-06 9:26 PM MST (.90 list 3 in every theme): the New dialog's page area has this theme's selected tab color */
// QStackedWidget#m_widgetStack { background: #4c4c4c; }
// QToolTip { background: #444444; color: #d6d6d6; border: 1px solid #666666; border-radius: 4px; }
// QCheckBox::indicator { border: 1px solid #a0a0a0; border-radius: 3px; background: transparent; }
// QCheckBox::indicator:checked { background: #1473e6; border-color: #1473e6; }
// /* 2026-12-01 (George: "Fix it so all scrollbars everywhere in the app look the same. Always"): this theme's own scroll bar rules are off, so the app style draws every scroll bar (thick, with grip ridges, colored from the theme) */
// /* QScrollBar:vertical { background: #3c3c3c; width: 14px; border: none; } */
// /* QScrollBar:horizontal { background: #3c3c3c; height: 14px; border: none; } */
// /* QScrollBar::handle { background: #727272; border-radius: 5px; margin: 2px; } */
// /* QScrollBar::handle:vertical { min-height: 36px; } */
// /* QScrollBar::handle:horizontal { min-width: 36px; } */
// /* QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; } */
// /* QScrollBar::add-page, QScrollBar::sub-page { background: none; } */
// )KRIMBLE");

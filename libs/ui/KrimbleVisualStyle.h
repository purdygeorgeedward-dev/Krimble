// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble Android visual refresh. Kept separate from layout and touch handling.
// Krimble 2026-11-06: George: "Do the gradient effects on the whole app." The ChatGPT sheet (kept as KrimbleVisualStyle_chatgpt_74828b7.h.txt) with every color and every
// gradient replaced by values SAMPLED from George's mockup pictures (the Picker, Mixer and QuickAdjust mockups), and the same effects added to the main window's menu bar,
// menus, tool bars, headers, progress bars and tool tips (the ChatGPT sheet only styled dialogs). The Claude sheet from before the revert is kept as
// KrimbleVisualStyle_before_revert_2026-11-06.h.txt.
// Krimble 2026-11-06 (4th): George: "blue selections should go to a deeper blue." Every selected-state gradient (tabs, checked buttons, list rows, menu items, check boxes)
// was #0585CE, #016CAC, #015C96, #01548C, #0165A5 (sampled from the Mixer mockup's selected tab); it is now #0B87DD, #0867B8, #0652AD, #05429D (the bottom is the
// mockup's OK button blue).
#pragma once

#include <QString>

inline QString krimbleVisualStyleSheet()
{
    return QStringLiteral(R"KRIMBLE(





QDialog, QMessageBox, QInputDialog, QColorDialog, QFileDialog {
    /* background: #2c3554; */
    /* 2026-12-08, 1.0.91 list 13 ("Toolbox is super dark for no reason. All dialogs and panels are suddenly dark." / "It's not that it looks awful. It just looks inconsistent."): panels and dialogs take the sheet's own menu bar and status bar color */
    background: #3e4b78;
    color: #ffffff;
    /* task 28: the window's own bevel (light #516094 top and left, black bottom and right) */
    border: 1px solid #000000;
    border-top: 1px solid #516094;
    border-left: 1px solid #516094;
}
QDialog QLabel, QDialog QGroupBox, QDialog QCheckBox,
QDialog QRadioButton, QDialog QTabWidget {
    color: #e9edf8;
}
QGroupBox {
    border: 1px solid #000000;
    border-radius: 0px;
    /* task 28: raised edge (light #465380 top and left) */
    border-top: 1px solid #465380;
    border-left: 1px solid #465380;
    margin-top: 12px;
    padding: 12px 6px 6px 6px;
    background: #232a42;
}
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
QPushButton, QDialog QToolButton {
    color: #f1f4fc;
    padding: 12px 24px;
}
QPushButton:disabled, QDialog QToolButton:disabled {
    color: #7a8199;
}
QTabBar::tab {
    color: #e3e8f6;
    padding: 4px 13px;    /* border: 1px solid #000000; */
    /* border-bottom: 1px solid #000000; */
    border-bottom: none;   /* RULE (George, Nov 29 2026): "Do not put a black line under the unselected tabs!!!!!! Write it as a rule set in stone." */
    border-top-left-radius: 6px;
    border-top-right-radius: 6px;
    /* task 28: raised edge (light #3b456b top and left) */
    /* border-top: 1px solid #3b456b; */
    /* border-left: 1px solid #3b456b; */
    border: none;   /* 2026-11-29 03:58 (George: "Looks bad. Remove bevels from unselected tabs."): no edges at all on unselected tabs */
    /* background: #1d2438; */
    /* background: palette(window); */   /* 2026-11-29 (build 83 list 5, 27; George: "Unselected tab is darker than background."): the window's own color */
    background: #373852;   /* 2026-11-29 03:59 "Make unselected a little brighter. They look gray." (was #303147); 00:17 (George: "Make the tabs darker, then make the background even darker.") */
    /* margin-right: 6px; */   /* 2026-11-29 00:18 (George: "More space between tabs.") */
    margin-right: 2px;   /* 2026-12-01 (George: "Shorten the space between tabs so we can see the tabs better" and "The tabs above have too much space between them.") */
}
/* QDialog { background: #242536; } */   /* 2026-11-29 00:17: the window behind the tabs, darker than the unselected tabs */
/* 2026-12-06 7:14 PM MST ("Brightness/contrast looks darker than any of the rest of the UI." / "No. That's crap. Undo that."): the darker dialog window is undone; dialogs use the QDialog background above again */
QTabBar::tab:selected {
    color: white;
    border: 1px solid #000000;
    border-top: 1px solid #5d6a9c;
    border-left: 1px solid #5d6a9c;
    border-top-left-radius: 6px;
    border-top-right-radius: 6px;
    background: #3b456b;
}
QLineEdit, QSpinBox, QDoubleSpinBox {
    color: #f0f3ff;
    selection-background-color: #0b87dd;
    border: 1px solid #000000;
    /* border-radius: 5px; */ border-radius: 0px;   /* 872nd: square corners, the sunken bevel meets cleanly ("That's better.") */
    /* task 28: sunken edge (light #3b456b bottom and right) */
    border-bottom: 1px solid #3b456b;
    border-right: 1px solid #3b456b;
    padding: 3px 5px;
    /* background: #141926; */
    /* background: palette(base); */   /* 2026-12-08, 1.0.91 list 13: fields were near black; the theme's own field color (View) */
    background: #141926;   /* 2026-12-08 12:03 PM MST: "No. The near black parts were fine. I didn't ask to change those." */
}
QComboBox {
    color: #f0f3ff;
    selection-background-color: #0b87dd;
    border: 1px solid #000000;
    /* border-radius: 4px; */ border-radius: 0px;   /* 872nd: square corners, the sunken bevel meets cleanly ("That's better.") */
    /* task 28: sunken edge (light #3b456b bottom and right) */
    border-bottom: 1px solid #3b456b;
    border-right: 1px solid #3b456b;
    padding: 3px 5px;
    /* background: #141926; */
    /* background: palette(base); */   /* 2026-12-08, 1.0.91 list 13: fields were near black; the theme's own field color (View) */
    background: #141926;   /* 2026-12-08 12:03 PM MST: "No. The near black parts were fine. I didn't ask to change those." */
}
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
    /* border: 1px solid #3bd5f7; (aqua, removed 2026-12-01 as on .85: "No Aqua!!!") */
    border: 1px solid #0b87dd;
}
QAbstractItemView::item:selected {
    color: white;
    background: #0b87dd;
    border: none;
    border-radius: 0px;
}
QSlider::groove:horizontal {
    height: 5px;
    border: 1px solid #000000;
    border-radius: 2px;
    background: #141926;
}
QSlider::sub-page:horizontal {
    height: 5px;
    border: none;
    border-radius: 2px;
    background: #0b87dd;
}
QSlider::handle:horizontal {
    width: 18px;
    height: 18px;
    margin: -7px 0;
    border: 1px solid #161c26;
    border-radius: 10px;
    background: qradialgradient(cx:0.5, cy:0.5, radius:0.55, fx:0.34, fy:0.26,
                                stop:0 #ffffff, stop:0.18 #dfe4ee, stop:0.5 #7f889c, stop:0.85 #3a4152, stop:1 #1f2436);
}
QCheckBox::indicator {
    width: 16px;
    height: 16px;
    border: 1px solid #000000;
    border-radius: 4px;
    background: #141926;
}
QCheckBox::indicator:checked {
    image: url(:/krimble-checkmark.svg);
    /* 2026-12-01 (George: "there is a checkbox which changes shape in this panel at the top, and there is one that looks better
       below it."): the checked border is 2px against the unchecked 1px, so ticking a box grew it 2px and the box beside a name
       (Snap to Assistants) no longer fit its row and was cut. The checked box is now 14px inside its 2px border, the same
       18px outside as the unchecked one, so a box never changes size */
    width: 14px;
    height: 14px;
    /* border: 2px solid #3bd5f7; (aqua, removed 2026-12-01 as on .85: "No Aqua!!!") */
    border: 2px solid #0b87dd;
    /* background: #1d7cb2; */
    background: #0b87dd;}
QMenuBar {
    color: #f1f4fc;
    background: #3e4b78;
}
QMenuBar::item {
    padding: 1px 9px;
    margin: 1px 1px;
    background: transparent;
    border: 1px solid transparent;
    border-radius: 0px;
}
QMenuBar::item:selected, QMenuBar::item:pressed {
    border: 1px solid #232a42;
    border-radius: 0px;
    background: #232a42;}
QMenu {
    color: #eef1fa;
    border: none;    background: #232a42;
}
QMenu::item:selected {
    /* border: none; */
    /* background: #1d7cb2; */
    background: #0b87dd;
}
QMenu::separator {
    height: 0px;
    margin: 4px 6px;
    border-top: 1px solid #000000;
    border-bottom: 1px solid rgba(255, 255, 255, 110);
}
QToolBar {
    border: none;
    background: #3e4b78;
}
QMainWindow, QDockWidget {
    /* background: #2c3554; */
    /* 2026-12-08, 1.0.91 list 13 ("Toolbox is super dark for no reason. All dialogs and panels are suddenly dark." / "It's not that it looks awful. It just looks inconsistent."): panels and dialogs take the sheet's own menu bar and status bar color */
    background: #3e4b78;
}
QAbstractItemView {
    /* background: #151a2b; */
    /* alternate-background-color: #1a2033; */
    /* 2026-12-08, 1.0.91 list 13: lists were near black; they take the theme's own field colors (the .colors file's View colors) */
    /* background: palette(base); */
    /* alternate-background-color: palette(alternate-base); */
    /* 2026-12-08 12:03 PM MST: "No. The near black parts were fine. I didn't ask to change those." */
    background: #151a2b;
    alternate-background-color: #1a2033;
    color: #ffffff;
}
/* QDockWidget > QWidget, QScrollArea, QScrollArea > QWidget > QWidget { */
/* Krimble 2026-11-29: that rule also caught every scroll bar inside a scroll area; only the viewport's content now */
QDockWidget > QWidget, QScrollArea, QScrollArea > QWidget#qt_scrollarea_viewport > QWidget {
    background: transparent;
}
QDockWidget > QMenu {
    color: #eef1fa;
    border: 1px solid #000000;
    background: #232a42;
}
QStatusBar {
    color: #ffffff;
    background: #3e4b78;
    /* max-height: 22px; */
}
QStatusBar QPushButton, QStatusBar QToolButton {
    border: none;
    background: transparent;
    padding: 0px 6px;
    margin: 0px;
    min-height: 0px;
}

QHeaderView::section {
    color: #e9edf8;
    border: 1px solid #000000;
    padding: 3px 6px;
    background: #3e4b78;
}
QProgressBar {
    color: white;
    border: 1px solid #000000;
    border-radius: 0px;
    background: #141926;
}
QProgressBar::chunk {
    border-radius: 0px;
    background: #0b87dd;
}
QToolTip {
    color: #eef1fa;
    /* border: 1px solid #3bd5f7; (aqua, removed 2026-12-01 as on .85: "No Aqua!!!") */
    border: 1px solid #0b87dd;
    background: #232a42;
}
QWidget#krimbleStudioCard {
    border: 1px solid #000000;
    border-radius: 0px;
    /* background: #2c3554; */
    background: #3e4b78;   /* 2026-12-08, 1.0.91 list 13 */
}
)KRIMBLE");
}

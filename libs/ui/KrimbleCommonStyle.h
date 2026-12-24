// SPDX-License-Identifier: GPL-2.0-or-later
// Krimble 2026-11-20 (756th): George: "Do the other steps next." (the cleanup plan's "one style sheet"). Rules for size and spacing that every Krimble theme shares live here, once,
// and are added after the theme's own sheet (thememanager.cpp), so a spacing fix can no longer reach one theme and miss another (as the 738th's menu room missed Krimble Painted).
// The theme sheets (KrimbleVisualStyle.h, KrimbleVisualStylePainted.h) keep only their colors and looks. Check a change with tools/preview/krimble_preview.py before a build.
#pragma once

#include <QString>

inline QString krimbleSliderHandleStyleSheet()
{
    return QStringLiteral(
        "QSlider::handle:horizontal { width: 14px; height: 14px; margin: -6px 0;"
        " border: none; background: transparent; border-image: url(:/krimble-control-knob-small.png) 0 0 0 0 stretch stretch; }");
}

// Preserve native arrow glyphs; the extra gutter is part of the stepper's
// layout rather than a new graphic or a change to the number's range.
inline QString krimbleNumericStepperStyleSheet()
{
    return QStringLiteral(
        "QSpinBox::up-button, QSpinBox::down-button, "
        "QDoubleSpinBox::up-button, QDoubleSpinBox::down-button "
        "{ width: 18px; margin-left: 6px; }");
}

inline QString krimbleCommonStyleSheet()
{
    return QStringLiteral(R"KRIMBLE(
QTabWidget::pane { background: #374165; border: none; }
QTabBar::tab:selected { background: #374165; border-bottom: 1px solid #374165; }
/* 2026-12-06 9:31 PM MST (.90 list 3: "Also make the window area match the selected tab."): the New dialog's page area under its tabs
   has the selected tab's color, as a QTabWidget's pane does above */
QStackedWidget#m_widgetStack { background: #374165; }   /* the New dialog's page stack (KisOpenPaneBase.ui) */
/* QMenuBar::item { padding: 1px 13px 4px 13px; } */
/* 2026-12-06 4:27 AM MST (.90; Dec 6 4:23 AM: "3. Fix." for the K in the File title): the K gets its full room back, 8 more,
   so the titles are 1 closer on each side (24 apart, was 26) and Select still fits. */
QMenuBar::item { padding: 1px 6px 4px 6px; }
QTabBar::scroller { width: 64px; }
QAbstractItemView::item:selected { color: #ffffff; border-radius: 0px; background: #0b87dd; }
/* Menu items: color and background only. A border or border-radius here gives the hovered item its own (smaller) size, and the menu squeezed when Fill opened its submenu. */
QMenu::item:selected { color: #ffffff; background: #0b87dd; }
QMenuBar::item { margin-bottom: 0px; }
NodeView::item { background: transparent; color: #f1f4fc; border: none; }
NodeView::item:selected { background: transparent; color: #ffffff; border: none; border-radius: 0px; }

QSlider:horizontal { min-height: 14px; }

/* Brightness/Contrast: paint only the center of the groove and fill. Leave
   their layout metrics alone so the shared knob and hit area don't shrink. */
QSlider#brightnessSlider::groove:horizontal, QSlider#contrastSlider::groove:horizontal {
    border-color: transparent;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 transparent,
        stop:0.28 transparent, stop:0.29 palette(mid), stop:0.71 palette(mid), stop:0.72 transparent, stop:1 transparent);
}
QSlider#brightnessSlider::sub-page:horizontal, QSlider#contrastSlider::sub-page:horizontal {
    border-color: transparent;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 transparent,
        stop:0.28 transparent, stop:0.29 palette(highlight), stop:0.71 palette(highlight), stop:0.72 transparent, stop:1 transparent);
}
/* 2026-11-30 10:15 MST (.86, George: "I'd like to see those pretty percentage sliders taller."): the percentage sliders in
   dialogs (export Options Quality and the like) are 34 units tall, the same as the Layers panel's opacity bar (LayerBox.cpp).
   Dialogs only, so the top toolbar's Size and Opacity sliders keep their height. */
/* QDialog KisSliderSpinBox, QDialog KisDoubleSliderSpinBox { min-height: 34px; } */
/* 2026-12-01 (George: "Those beautiful percentage sliders should all be thick, consistent. Like opacity in layers."): every one 34 high, as the Layers opacity bar (LayerBox.cpp) */
KisSliderSpinBox, KisDoubleSliderSpinBox { min-height: 34px; }
/* 2026-11-30 10:15 MST (.86, George: "Reduce buttons to bare minimum sizes and configurations and make it smaller."): the Configure
   Toolbars dialog's buttons (Defaults, OK, Cancel, Apply, Change Icon, the four arrows) get small padding instead of the
   usual 12 x 24, so the dialog fits a small screen. The arrows are 36 x 36 (kedittoolbar.cpp); 4 units leaves room for their icons. */
KisKEditToolBar QPushButton { padding: 4px 12px; }
KisKEditToolBar QToolButton { padding: 4px; }

QMainWindow > QTabBar { qproperty-drawBase: 0; }
/* 2026-12-01 (George: "make sure the selected tab is always wide enough to read ... Ideally it should be a side scrolling collection
   of tabs ... Hidden tab names are a bad thing."): panel and dialog tabs cut names short with "..." when a tab came up a pixel short
   (a tab's width is measured unselected; the selected tab has a 1px edge the unselected one lacks). Tab names are never cut now; when
   the row is too long for the bar, arrows at the end slide the tabs. The image tabs are not under QMainWindow or QTabWidget and keep theirs */
QMainWindow > QTabBar, QTabWidget > QTabBar { qproperty-elideMode: ElideNone; qproperty-usesScrollButtons: 1; }
QMainWindow > QTabBar::tab:selected { background: palette(window); border-bottom: 1px solid palette(window); }


/* Menus: about one blank line of room under the last item and 12 units at the right (738th, 745th: the last item was cut off and long names ran past the right side). */
QMenu {
    padding-bottom: 16px;
    padding-right: 12px;
}
)KRIMBLE") + krimbleSliderHandleStyleSheet()
#ifdef Q_OS_ANDROID
    + krimbleNumericStepperStyleSheet()
#endif
    ;
}

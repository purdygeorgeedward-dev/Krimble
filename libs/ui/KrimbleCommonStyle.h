// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>

inline QString krimbleCommonStyleSheet()
{
    return QStringLiteral(R"KRIMBLE(
QTabWidget::pane { background: #374165; border: none; }
QTabBar::tab:selected { background: #374165; border-bottom: 1px solid #374165; }
QMenuBar::item { padding: 1px 9px 4px 9px; }
QTabBar::scroller { width: 64px; }
QAbstractItemView::item:selected { color: #ffffff; border-radius: 0px; /* background: #0b87dd; */ background: #0b87dd; }
/* Menu items: color and background only. A border or border-radius here gives the hovered item its own (smaller) size, and the menu squeezed when Fill opened its submenu. */
QMenu::item:selected { color: #ffffff; /* background: #0b87dd; */ background: #0b87dd; }
QMenuBar::item:selected, QMenuBar::item:pressed { border-bottom: none; }
/* Krimble 2026-11-23 (874th): no strip of menu bar under an open title. The themes give each title a 1px margin, which left a band of bar color between the pressed title and its menu.
   George: "There is still a dividing line between the menu title and the menu. Remove that." Rule: menus touch their title areas with no dividing lines, ever. */
QMenuBar::item { margin-bottom: 0px; }
NodeView::item { background: transparent; color: #f1f4fc; border: none; }
NodeView::item:selected { background: transparent; color: #ffffff; border: none; border-radius: 0px; }

QSlider:horizontal { min-height: 18px; }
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
/* 2026-12-01: .85 keeps its round 16-unit ball bearing handle (Nov 24, fc795ff9); the two rules above came from .86. */
QSlider::handle:horizontal { width: 16px; height: 16px; margin: -5px 0 -4px 0; border: none; background: transparent; border-image: url(:/krimble-ball-bearing-small.png) 0 0 0 0 stretch stretch; }

QMainWindow > QTabBar { qproperty-drawBase: 0; }
/* 2026-12-01 (George: "make sure the selected tab is always wide enough to read ... Ideally it should be a side scrolling collection
   of tabs ... Hidden tab names are a bad thing."): panel and dialog tabs cut names short with "..." when a tab came up a pixel short
   (a tab's width is measured unselected; the selected tab has a 1px edge the unselected one lacks). Tab names are never cut now; when
   the row is too long for the bar, arrows at the end slide the tabs. The image tabs are not under QMainWindow or QTabWidget and keep theirs */
QMainWindow > QTabBar, QTabWidget > QTabBar { qproperty-elideMode: ElideNone; qproperty-usesScrollButtons: 1; }
QMainWindow > QTabBar::tab:selected { background: palette(window); border-bottom: 1px solid palette(window); }

QMenuBar::item:selected, QMenuBar::item:pressed { background: rgba(0, 0, 0, 120); border-top: 1px solid rgba(0, 0, 0, 210); border-left: 1px solid rgba(0, 0, 0, 210); border-right: 1px solid rgba(255, 255, 255, 70); border-radius: 0px; }

/* Menus: about one blank line of room under the last item and 12 units at the right (738th, 745th: the last item was cut off and long names ran past the right side). */
/* Krimble 2026-11-22: padding-bottom alone did nothing: Qt takes a menu's top and bottom room from padding-top (checked with the Preview Tool:
   padding-bottom 16px with padding-top 6px gave 6 at both ends). So both are set. "Menus still have very short bottoms." */
/* QMenu { padding-bottom: 16px; padding-right: 12px; } */
/* QMenu {
    padding-top: 10px;
    padding-bottom: 10px;
    padding-right: 12px;
} */
/* Krimble 2026-11-22: a visible edge on every menu, so a submenu no longer disappears into the menu under it ("Submenus still have no edges and disappear into menus.") */
/* QMenu { border: 1px solid #8a93b8; } */
/* Krimble 2026-11-23 (865th): menus back the way they were in build 74. George: "I never asked for a bunch of space inside the menus or white outlines around the menus. Remove those turds immediately." */
QMenu {
    padding-bottom: 16px;
    padding-right: 12px;
}
)KRIMBLE");
}

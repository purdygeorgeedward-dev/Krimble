#!/usr/bin/env python3
"""Source and state-model regression checks for open-only panel menu actions."""
from pathlib import Path

root = Path(__file__).resolve().parents[2]
read = lambda name: (root / name).read_text()
main = read("libs/ui/KisMainWindow.cpp")
quick = read("libs/ui/krimble/KrimbleMenuBarAndQuickAdjust.inc")
extra = read("libs/ui/krimble/KrimbleFileAndHelpExtras.inc")
menu = main.split("    Q_FOREACH (QString title, dockwidgetActions.keys()) {", 1)[1].split("    // Panels menu", 1)[0]
create = main.split("QDockWidget* KisMainWindow::createDockWidget(", 1)[1].split("void KisMainWindow::forceDockTabFonts()", 1)[0]
assert "dock && !krimblePanelIsOpen(dock)" in menu
assert "dock->show();" in menu
assert "entry->setChecked(krimblePanelIsOpen(dock));" in menu
assert "dock->toggleViewAction()->trigger" not in menu
assert "entry, &QAction::triggered, toggleAction, &QAction::trigger" not in menu
assert all(op not in menu for op in ("->raise(", "->activateWindow(", "->hide(", "->close(", "->setFocus("))
assert "dock->toggleViewAction()->isChecked() || !dock->isHidden()" in main
assert "QMap<QString, QPointer<QDockWidget>> dockWidgetsMap" in main
assert create.index("dockWidgetsMap.value(panelId).data()") < create.index("factory->createDockWidget()")
assert create.index("dockWidgetsCreating.contains(panelId)") < create.index("factory->createDockWidget()")
assert create.index("findChild<QDockWidget*>(panelId") < create.index("factory->createDockWidget()")
assert create.index("dockWidgetsMap.insert(panelId, QPointer<QDockWidget>(dockWidget))") < create.index("dockWidget->setParent(this)")
assert "if (i.value() && i.value()->widget())" in main
assert "if (panel) panels.append(panel.data());" in main
for name in ("krimbleHelpWindow", "krimblePrivacyWindow", "krimbleLogWindow"):
    assert f'findChild<QDialog*>(QStringLiteral("{name}"), Qt::FindDirectChildrenOnly)) return;' in main
    assert f'setObjectName(QStringLiteral("{name}"));' in main
assert 'findChild<QDialog*>(QStringLiteral("krimbleQuickAdjustWindow"), Qt::FindDirectChildrenOnly)) return;' in quick
assert 'setObjectName(QStringLiteral("krimbleQuickAdjustWindow"));' in quick
assert "static QHash<const KisImage *, QPointer<QDialog>> openDialogs;" in extra
assert "if (openDialogs.value(key)) return;" in extra
assert "openDialogs.insert(key, QPointer<QDialog>(dialog));" in extra

# Independent model: existing inactive tabs have their native check mark set.
cases = 0
for state in ("closed", "shown", "tabbed", "floating", "destroyed"):
    for taps in (1, 2, 3, 20):
        live = state != "destroyed"
        hidden = state in ("closed", "tabbed", "destroyed")
        checked = state in ("shown", "tabbed", "floating")
        created = shown = 0
        for _ in range(taps):
            if not live:
                live, hidden, checked = True, True, False
                created += 1
            if not (checked or not hidden):
                hidden, checked = False, True
                shown += 1
        assert live and (checked or not hidden)
        assert created == (1 if state == "destroyed" else 0)
        assert shown == (1 if state in ("closed", "destroyed") else 0)
        cases += 1
print(f"Panel open-only: source assertions and {cases} state cases passed.")

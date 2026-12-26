"""Source and arithmetic regression checks; not a Qt/Android device test."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

def read(path):
    return (ROOT / path).read_text(encoding="utf-8")

helper = read("libs/widgets/KrimbleGripLines.h")
assert "constexpr int lines = 6" in helper
assert "painter.scale(1.0 / dpr, 1.0 / dpr)" in helper
assert "QRect(left, top + i * gap, right - left, thick)" in helper

window = read("libs/ui/krimble/KrimbleWindowTitleBar.h")
assert "krimblePaintSixGripLines(painter" in window
assert "m_sixLines" not in window and "for (int offset : {-4, 0, 4})" not in window

dock = read("libs/widgets/KoDockWidgetTitleBar.cpp")
assert "krimblePaintSixGripLines(p," in dock
assert "qMin(label.width(), textWidth) + margin" in dock
assert "button->geometry().left() - margin" in dock
assert "KrimbleBW::paintStripes" in dock

utility = read("libs/ui/widgets/kis_utility_title_bar.cpp")
assert "item->spacerItem()" in utility and "krimblePaintSixGripLines(painter" in utility

mdi = read("libs/ui/krimble/KrimbleGlowAndDocking.inc")
assert "krimblePaintSixGripLines(*painter" in mdi
assert "const int clearButtons = chicago ? qRound(70.0 / dpr) : 6" in mdi

bevel = read("libs/ui/krimble/KrimbleBevelsAndTabs.inc")
assert "const QBrush windowBrush" in bevel and "windowBrush.gradient()" in bevel
assert ".brush(QPalette::Window).gradient()" not in bevel
assert "const qreal highlightT = bevelledPanel ? qMin(4.0" in bevel
assert "const qreal ts = (krimbleToolBoxTarget && !recessed)" in bevel
assert "topIsTabbed ? QColor(Qt::transparent) : topTone" in bevel
assert "if (!hideLeftHighlight)" in bevel

# Match the C++ integer geometry. Six non-overlapping physical strokes
# must fit every viable height, with reduced pitch on small screens.
for h in range(11, 301):
    thick = min(3, max(1, h // 12))
    gap = min(9, (h - thick) // 5)
    top = (h - (5 * gap + thick)) // 2
    rows = [(top + i * gap, top + i * gap + thick) for i in range(6)]
    assert rows[0][0] >= 0 and rows[-1][1] <= h, (h, rows)
    assert all(b < c for (_, b), (c, _) in zip(rows, rows[1:])), (h, rows)

print("Grip and bevel source checks plus 290 physical-height cases passed.")

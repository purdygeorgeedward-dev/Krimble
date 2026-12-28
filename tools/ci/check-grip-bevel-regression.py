"""Source and arithmetic regression checks; not a Qt/Android device test."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

def read(path):
    return (ROOT / path).read_text(encoding="utf-8")

helper = read("libs/widgets/KrimbleGripLines.h")
assert "constexpr int lines = 5" in helper
assert "painter.scale(1.0 / dpr, 1.0 / dpr)" in helper
assert "QRect(left, top + i * gap, right - left, thick)" in helper

window = read("libs/ui/krimble/KrimbleWindowTitleBar.h")
assert "krimblePaintPanelGripLines(painter" in window
assert "m_sixLines" not in window and "for (int offset : {-4, 0, 4})" not in window

dock = read("libs/widgets/KoDockWidgetTitleBar.cpp")
assert "krimblePaintPanelGripLines(p," in dock
assert "qMin(label.width(), textWidth) + margin" in dock
assert "button->geometry().left() - margin" in dock
assert "KrimbleBW::paintStripes" in dock

utility = read("libs/ui/widgets/kis_utility_title_bar.cpp")
assert "item->spacerItem()" in utility and "krimblePaintPanelGripLines(painter" in utility

mdi = read("libs/ui/krimble/KrimbleGlowAndDocking.inc")
assert "krimblePaintPanelGripLines" not in mdi
assert "Image document title bars are too small for grip lines" in mdi

bevel = read("libs/ui/krimble/KrimbleBevelsAndTabs.inc")
assert "const QBrush windowBrush" in bevel and "windowBrush.gradient()" in bevel
assert ".brush(QPalette::Window).gradient()" not in bevel
assert "(bevelledPanel ? qMin(4.0" in bevel
assert "const qreal ts = subtleToolbox ? qMin(4.0" in bevel
assert "topIsTabbed ? QColor(Qt::transparent) : topTone" in bevel
assert "if (!hideLeftHighlight || subtleToolbox)" in bevel
assert "if (!menuBarTarget)" in bevel
assert "const qreal highlightT = subtleToolbox ? qMin(4.0" in bevel
assert "constexpr int lines = 5" in read("libs/ui/toolbox/KoToolBoxDocker.cpp")

# Match the C++ integer geometry. Five non-overlapping physical strokes
# must fit every viable height, with reduced pitch on small screens.
for h in range(9, 301):
    thick = min(3, max(1, h // 12))
    gap = min(9, (h - thick) // 4)
    top = (h - (4 * gap + thick)) // 2
    rows = [(top + i * gap, top + i * gap + thick) for i in range(5)]
    assert rows[0][0] >= 0 and rows[-1][1] <= h, (h, rows)
    assert all(b < c for (_, b), (c, _) in zip(rows, rows[1:])), (h, rows)

# Toolbox grip retains exactly five strokes on normal heights, with a 1 px
# downward bias where room permits, without crossing the title divider.
toolbox=read("libs/ui/toolbox/KoToolBoxDocker.cpp")
assert "constexpr int lines = 5" in toolbox
assert "(usable - span) / 2 + 1" in toolbox
assert "p.restore(); return;" in toolbox
count=0
for px in range(1,9):
    for usable in range(9,301):
        thick=min(px,max(1,(usable-4)//5))
        margin=min(6*px,max(0,(usable-5*thick-4)//2))
        room=usable-2*margin
        step=min(max(2*px,round(2.5*px)),(room-thick)//4)
        assert step>thick, (px,usable,step,thick)
        span=4*step+thick
        first=min(usable-span,(usable-span)//2+1)
        rows=[(first+i*step,first+i*step+thick) for i in range(5)]
        assert rows[0][0]>=0 and rows[-1][1]<=usable
        assert all(b<c for (_,b),(c,_) in zip(rows,rows[1:]))
        count+=1
print(f"Grip and bevel source checks; 292 panel and {count} toolbox modeled height cases passed.")

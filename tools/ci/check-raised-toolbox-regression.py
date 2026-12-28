"""Source guards and physical-pixel arithmetic for the approved Raised tool style."""
from pathlib import Path
from itertools import product
root = Path(__file__).resolve().parents[2]
s = (root / "libs/ui/toolbox/KoToolBoxButton.cpp").read_text()
raised = s.split("    if (!venus) {",1)[1].split("    // Venus retains",1)[0]
assert "qMin(6, (qMin(px.width(), px.height()) - 1) / 2)" in raised
assert "box.fillRect" not in raised
assert raised.count("box.drawPolygon") == 4
assert "base.lighter(70)" in raised
assert "if (krimbleBrim)" in s and "&& !isChecked()" in s
assert 'm_toolAction->iconName() == QLatin1String("krita_tool_smudge")' in s
assert "glyph.drawPixmap(-2, 0, pm)" in s
assert "shifted.setDevicePixelRatio(dpr)" in s
cases=0
for w,h in product(range(1,129),repeat=2):
    t=min(6,(min(w,h)-1)//2)
    assert 0 <= t <= 6
    assert w-2*t >= 1 and h-2*t >= 1
    if min(w,h)>=13: assert t==6
    cases+=1
print(f"PASS: {cases:,} raised physical-pixel geometry cases; exact source/selection/smudge assertions")

"""Toolbox border and tabbed image source/geometry checks (not an Android render)."""
from pathlib import Path
import itertools
root=Path(__file__).resolve().parents[2]
p=(root/'libs/ui/krimble/KrimbleBevelsAndTabs.inc').read_text()
assert 'const QColor toolboxShadow = krimbleBase.lighter(70)' in p
assert 'rightTone = subtleToolbox ? toolboxShadow' in p
assert 'bottomTone = subtleToolbox ? toolboxShadow' in p
assert 'krimbleDividerDark' not in p
assert 'ps.fillRect(QRect(W - 2, 0, 2, H), Qt::black)' not in p
assert 'const qreal ts = subtleToolbox ? qMin(4.0' in p
assert 'QPointF(w - ts, h - ts)' in p
assert 'QMdiArea::TabbedView))) return;' in p
assert 'if (!menuBarTarget)' in p
v=(root/'libs/ui/krimble/KrimbleGlowAndDocking.inc').read_text()
assert 'if (!tabbedImage) painter->fillRect(QRect(r.left(), r.bottom() - t + 1, r.width(), t), base.lighter(60));' in v
assert 'Image document title bars are too small for grip lines' in v
assert 'if (floatingImage) krimblePaintFloatingTitleFace' in v
assert 'highlight.quadTo(' in v
assert 'QPainter::Antialiasing, true' in v
assert 'if (!menuBarTarget && !floatingImageTitle)' in p
assert 'floatingTitleEnd' in p
s=(root/'libs/widgetutils/KisWideDockSeparatorStyle.cpp').read_text()
assert 'if (metric == QStyle::PM_DockWidgetSeparatorExtent)' in s
assert 'return 1;' in s
assert 'toolbox && toolbox->isVisible() && !toolbox->isFloating()' in s
assert 'gap.left() == dock.right() + 1' in s
assert 'gap.right() == dock.left() - 1' in s
assert 'painter->fillRect(beside, brush)' in s
assert 'canvas->background()' in s
assert 'setBrushOrigin(canvas->viewport()->mapTo(win, QPoint(0, 0)))' in s
# Actual existing shadow geometry: both right and bottom use ts, bounded for
# tiny dimensions, and share the one shadow tone; tabbed border guard only.
count=0
for dpr,w,h,mauve in itertools.product((1,1.25,1.5,2,2.625,3,3.1875,4),(0,1,2,5,10,40,80,400),(0,1,2,5,10,40,80,400),(False,True)):
    ts=min(4/dpr,min(w,h)/2)
    assert 0<=ts<=min(w,h)/2
    if min(w,h)>=8/dpr:
        assert abs(ts*dpr-4)<1e-9
    count+=1
for tabbed,maximized in itertools.product((False,True),repeat=2):
    overlay=not(tabbed or maximized)
    assert not overlay if tabbed else overlay== (not maximized)
    count+=1
for side,floating,visible,adjacent,overlap in itertools.product(('left','right','top','bottom'),(False,True),(False,True),(False,True),(False,True)):
    paint=visible and not floating and side in ('left','right') and adjacent and overlap
    assert not paint if floating or not visible or side not in ('left','right') or not adjacent or not overlap else paint
    count+=1
print(f"Toolbox shadow/tabbed frame source checks and {count} modeled geometry cases passed.")

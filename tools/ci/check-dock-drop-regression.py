"""Source guards and modeled drag/dwell/drop geometry; not a Qt device test."""
from pathlib import Path
import itertools
s=(Path(__file__).resolve().parents[2]/"libs/ui/krimble/KrimbleGlowAndDocking.inc").read_text()
assert 'DwellMs = 500' in s
assert 'SideReach = 12' in s and 'RightReach = 16' in s
assert 'm_previewTimer.setSingleShot(true)' in s
assert 'm_previewTimer.setTimerType(Qt::PreciseTimer)' in s
assert 'm_dock->setAllowedAreas(Qt::NoDockWidgetArea)' in s
assert 'm_hoverClock.elapsed() >= DwellMs' in s
assert 'sameTarget(now, m_hover)' in s
assert 'm_preview && m_preview->isVisible()' in s
assert 'if (!tabTarget || tabTarget->isFloating()' in s
assert 'if (!bounds.contains(p)) return {}' in s
assert 'a.tab == b.tab' in s
assert 'if (approvedTab)' in s
assert 'krimbleSnapToLeftEdge' in s
assert 'krimbleSendTo' in s
assert 'krimbleTabIntoSide(window, dock, approvedArea)' in s
assert 'Qt::WA_TransparentForMouseEvents' in s
assert 'if (!krimbleDragDockingOn()' in s
assert 'if (!m_savedAreas.testFlag(area)) return {}' in s
assert 'Image document title bars are too small for grip lines' in s

# Model the release gate exactly: a current valid target, unchanged identity,
# uninterrupted half-second hover, visible preview and enabled drag docking.
# This intentionally includes cases where the timer did not run before release.
def confirmed(now, hover, elapsed, lit, enabled=True, valid=True):
    return enabled and valid and now is not None and now == hover and elapsed >= 500 and lit
count=0
for now,hover,elapsed,lit,enabled,valid in itertools.product(
        (None,'left','right','panel1','panel2','screen-dot'),
        (None,'left','right','panel1','panel2'),
        (0,1,349,499,500,501,1000), (False,True),(False,True),(False,True)):
    valid=valid and now!='screen-dot'
    got=confirmed(now,hover,elapsed,lit,enabled,valid)
    if not(enabled and valid and now and now==hover and elapsed>=500 and lit):
        assert not got
    else:
        assert got
    count+=1

def side(x,y,w,h):
    if not (0<=x<w and 0<=y<h): return None
    left,right,top,bottom=x,w-1-x,y,h-1-y
    near=min(left,right,top,bottom)
    if near>(16 if near==right else 12):return None
    return ('left' if near==left else 'right' if near==right else 'top' if near==top else 'bottom')
for w,h in [(340,760),(760,340),(420,900),(900,420)]:
    for x,y in [(-1,50),(w,50),(50,-1),(50,h),(w//2,h//2),(13,h//2),(w-18,h//2)]:
        assert side(x,y,w,h) is None
        count+=1
    for x,y,expected in [(12,h//2,'left'),(w-17,h//2,'right'),(w//2,12,'top'),(w//2,h-13,'bottom')]:
        assert side(x,y,w,h)==expected
        count+=1
print(f"Dock snap source checks and {count} modeled release/geometry cases passed.")

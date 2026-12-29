#!/usr/bin/env python3
"""Verify the production opening path keeps floating and tabbed sizing separate."""
from pathlib import Path

root = Path(__file__).resolve().parents[2]
source = (root / "libs/ui/KisMainWindow.cpp").read_text()
opening = source.split("void KisMainWindow::showView(", 1)[1].split("void KisMainWindow::slotPreferences(", 1)[0]
assert "const bool newFloatingWindow = !subwin && !tabbed;" in opening
assert "const bool shouldMaximize = tabbed &&" in opening
assert "if (newFloatingWindow) {\n            imageView->show();\n            subwin->showNormal();" in opening
assert "else if (tabbed && d->mdiArea->subWindowList().size() == 1)" in opening
assert "if (newFloatingWindow && floatingArea)" in opening
assert opening.index("setActiveView(imageView);") < opening.index("krimbleFitNewFloatingImage(")
assert "previousDontMaximize" in opening
assert "floatingArea->setOption(QMdiArea::DontMaximizeSubWindowOnActivation, previousDontMaximize)" in opening
helper = source.split("static void krimbleFitNewFloatingImage(", 1)[1].split("void KisMainWindow::showView(", 1)[0]
assert "area->viewMode() != QMdiArea::SubWindowView" in helper
assert "converter->effectivePhysicalZoom()" in helper
assert "imageToWidgetTransform().mapRect(" in helper
assert "canvasWidget->size().isEmpty()" in helper
assert "converter->zoomMarginSize()" in helper
assert "area->viewport()->rect()" in helper
assert "subwin->setGeometry(QRect(position, size));" in helper
assert "KrimbleFloatingImageGeometry::openingSize" in helper
print("16 floating-image production-path assertions passed")

#!/usr/bin/env python3
"""List the Designer forms and flag fixed-width buttons for source review."""
from collections import Counter
from pathlib import Path
import json
import subprocess
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
KINDS = {"QPushButton", "QToolButton", "QDialogButtonBox", "QCommandLinkButton",
         "QRadioButton", "QCheckBox"}
files = subprocess.check_output(["git", "ls-files", "-z", "*.ui"], cwd=ROOT)
counts = Counter()
forms = []
capped = []
for path in filter(None, files.decode().split("\0")):
    ui = ET.parse(ROOT / path)
    buttons = []
    for widget in ui.iter("widget"):
        kind = widget.get("class")
        if kind not in KINDS:
            continue
        counts[kind] += 1
        label = widget.findtext("property[@name='text']/string", "")
        style = widget.findtext("property[@name='toolButtonStyle']/enum", "")
        max_width = int(widget.findtext("property[@name='maximumSize']/size/width", "16777215"))
        control = {"object": widget.get("name"), "class": kind, "label": label}
        buttons.append(control)
        if max_width < 1000 and label and style != "Qt::ToolButtonIconOnly" and any(c.isalpha() for c in label):
            capped.append({"file": path, "maximum_width": max_width, **control})
    if buttons:
        forms.append({"file": path, "buttons": buttons})
print(json.dumps({"counts": counts, "forms": forms, "hard_width_caps": capped}, indent=2))

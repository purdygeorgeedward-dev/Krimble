#!/usr/bin/env python3
"""Makes krita/data/aboutdata/krimble-help.md (the help inside the app) from tools/help/help-start.md, tools/help/menu-reference.md and KRIMBLE_SCRIPT.md.
Run it after changing any source:   python3 tools/help/make_help.py
The Krimble Script part is taken from KRIMBLE_SCRIPT.md, so that the two cannot differ."""
import os, re, sys
from xml.etree import ElementTree as ET
root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
def read(p): return open(os.path.join(root, p), encoding='utf-8').read()
script = read('KRIMBLE_SCRIPT.md')
# no "for the developers" part in the help
script = script.split('\n## For the developers')[0].rstrip('\n') + '\n'
lines = script.split('\n')
out = []
for l in lines:
    # a table is hard to read on a phone: each row of the table of commands becomes one line, "- command: what it does"
    m = re.match(r'^\|\s*(.+?)\s*\|\s*(.+?)\s*\|\s*$', l)
    if m:
        if m.group(1) in ('Command',) or set(m.group(1)) <= set('-: '):
            continue                 # the head of the table and the line under it
        out.append('- ' + m.group(1) + ': ' + m.group(2))
        continue
    if l.startswith('# '):          # "# Krimble Script" becomes a part of the help
        out.append('## ' + l[2:])
    elif l.startswith('## '):       # its parts become sub-parts
        out.append('### ' + l[3:])
    else:
        out.append(l)
start = read('tools/help/help-start.md').rstrip()
intro, tutorials = start.split('\n## Moving around', 1)
text = (intro.rstrip() + '\n\n' + read('tools/help/menu-reference.md').strip()
        + '\n\n## Moving around' + tutorials + '\n\n'
        + '\n'.join(out).rstrip() + '\n')
# a link to a repo file means nothing inside the app
text = text.replace('See [KRIMBLE_SCRIPT.md](KRIMBLE_SCRIPT.md)', 'See Krimble Script')
dest = os.path.join(root, 'krita', 'data', 'aboutdata', 'krimble-help.md')
if sys.argv[1:] == ['--check']:
    if read('krita/data/aboutdata/krimble-help.md') != text:
        sys.exit('The bundled manual is stale. Run python3 tools/help/make_help.py.')
    gui = ET.parse(os.path.join(root, 'krita/krita5.xmlgui')).getroot()
    for element in gui.iter():
        element.tag = element.tag.rsplit('}', 1)[-1]
    menu_headings = []
    action_menus = {'settings_dockers_menu': 'Panels', 'window': 'Window'}
    for element in gui.find('MenuBar'):
        if element.tag == 'Menu':
            menu_headings.append(element.findtext('text').strip().replace('&', '') + ' menu')
        elif element.tag == 'Action' and element.get('name') in action_menus:
            menu_headings.append(action_menus[element.get('name')] + ' menu')
    headings = re.findall(r'^## (.+)$', text, flags=re.MULTILINE)
    if headings[:len(menu_headings)] != menu_headings:
        sys.exit('The handbook menu chapters do not match the main menu bar order.')
    if len(set(headings)) != len(headings):
        sys.exit('Repeated chapter headings make Go to ambiguous.')
    resource_dir = os.path.dirname(dest)
    resources = ET.parse(os.path.join(resource_dir, 'aboutdata.qrc'))
    illustrations = {entry.get('alias'): entry.text for entry in resources.iter('file')
                     if entry.get('alias', '').startswith('krimble-help/')}
    links = re.findall(r'!\[[^\]]+\]\(qrc:/([^)]*)\)', text)
    if len(links) != len(set(links)) or set(links) != set(illustrations):
        sys.exit('Every bundled help illustration must be linked exactly once.')
    missing = [path for path in illustrations.values()
               if not os.path.isfile(os.path.join(resource_dir, path))]
    if missing:
        sys.exit('Missing help illustrations: ' + ', '.join(missing))
    print(f'Checked {len(menu_headings)} main menus, {len(headings)} unique chapters, '
          f'and {len(links)} bundled illustrations.')
elif not sys.argv[1:]:
    with open(dest, 'w', encoding='utf-8') as file:
        file.write(text)
    print('wrote', os.path.relpath(dest, root), len(text.encode('utf-8')), 'bytes,', text.count('\n## '), 'parts')
else:
    sys.exit('Usage: make_help.py [--check]')

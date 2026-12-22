#!/usr/bin/env python3
"""The README's two pictures, drawn by tools/progress.py from the routines it graded.

  docs/progress.svg      one bar for the game code, each part of it, and the support code
  docs/progress-map.svg  one box for each routine, sized by its code bytes

Blue is M2, light blue M1 alone, amber written and not yet byte exact, grey not written. Copies
are counted once and library code is left out, as in the official count.
"""
import glob
import html
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INK, SUB, TRACK, BOLD = '#24292f', '#57606a', '#e6e9ed', ' font-weight="600"'
M2, M1, WRITTEN, TODO = 'M2', 'M1', 'written', 'to do'
COLOUR = {M2: '#1f6feb', M1: '#8cb4f5', WRITTEN: '#e3b341', TODO: '#d0d7de'}
LEGEND = {M2: 'M2 (counts in M1 too)', M1: 'M1, not yet M2', WRITTEN: 'written, not yet byte exact', TODO: 'to do'}
SUPPORT = 'Support code'
# the parts of the game, by source file: the first pattern that fits
PARTS = [
    ('Flash player', r'system/Swg|sequence/SwgOverlay'),
    ('Movies and system', r'system/|rrbios/'),
    ('Rally-X', r'sequence/RallyX'),
    ('Race sequences', r'sequence/(Info|Race|Sequence)'),
    ('Menus and saves', r'sequence/'),
    ('Sound and radio', r'sound/'),
    ('Cameras', r'race/Cam'),
    ('Race display', r'race/(Race2D|DispName|Decoration2D|RcoViewer|SpeedUnit)'),
    ('Cars', r'race/(Car(?!Effects|WheelEffects)|Ridge|Comcar|Net|PlayerInput|CheckRanking|StartingGrid|Slot|ReplayControl)'),
    ('Race effects', r'race/(Car|Race|Skid|Fireworks|SunFlare|Exhaust|Leaves|LeafLoop|CurveTable)'),
    ('Course and events', r'race/'),
]
TAG = re.compile(r'@(implements|draft)\s+0x([0-9a-fA-F]+)\s+us[ \t]*(\S*)')


def tags():
    """{addr: (part, name, file)} from the sources' tags"""
    out = {}
    for path in sorted(glob.glob(os.path.join(ROOT, 'src', '**', '*.c*'), recursive=True)):
        rel = os.path.relpath(path, os.path.join(ROOT, 'src'))
        if rel.startswith('control/'):
            continue
        part = next((name for name, pat in PARTS if re.match(pat, rel)), 'Other')
        for _, addr, name in TAG.findall(open(path, encoding='latin-1').read()):
            out.setdefault(int(addr, 16), (part, name, 'src/' + rel))
    return out


def boxes(rows):
    """[(part, name, place, bytes, status)] of the routines, copies once, from progress.py's rows"""
    known, by_body = tags(), {}
    for r in rows:
        if r['body'] is not None and r['addr'] in known:
            by_body.setdefault(r['body'], known[r['addr']])
    out = []
    for r in rows:
        if r['body'] is None or r['copy']:
            continue
        part, name, path = known.get(r['addr']) or by_body.get(r['body']) or ('Other', '', '')
        st = r['st'] if r['st'] in (M1, M2) else WRITTEN if path else TODO
        out.append((part if r['cls'] == 'game' else SUPPORT, name or 'no name yet',
                    ('0x%06x %s' % (r['addr'], path)).strip(), r['size'], st))
    return out


def share(n, d):
    """a percentage that says 100% only when nothing is left"""
    return '100%' if n == d else '%.1f%%' % min(99.9, 100 * n / d)


def head(w, h):
    return ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d" '
            'font-family="-apple-system,Segoe UI,Helvetica,Arial,sans-serif">' % (w, h, w, h),
            '<rect width="%d" height="%d" fill="#ffffff"/>' % (w, h)]


def text(x, y, size, s, fill=INK, more=''):
    return '<text x="%g" y="%g" font-size="%d" fill="%s"%s>%s</text>' % (x, y, size, fill, more, html.escape(s))


def total(bs, *status):
    return sum(b[3] for b in bs if not status or b[4] in status)


def bars(title, note, rows):
    """rows: [(name, boxes, is a total: in bold, gap after)]"""
    W, L, H = 760, 190, 16
    w = W - L - 130
    y, out = 70, []
    for name, bs, bold, gap in rows:
        code = total(bs)
        out.append(text(L - 8, y + 12, 12, name, INK, ' text-anchor="end"' + (BOLD if bold else '')))
        out.append('<rect x="%d" y="%d" width="%d" height="%d" rx="3" fill="%s"/>' % (L, y, w, H, TRACK))
        for n, k in ((total(bs, M1, M2), M1), (total(bs, M2), M2)):
            if n:
                out.append('<rect x="%d" y="%d" width="%.1f" height="%d" rx="3" fill="%s"/>' % (L, y, w * n / code, H, COLOUR[k]))
        out.append(text(L + w + 8, y + 12, 11, '%s of %s KB' % (share(total(bs, M1, M2), code), format(code / 1024, ',.1f')), SUB))
        y += 22 + gap
    return '\n'.join(head(W, y + 8) + [text(16, 28, 17, title, INK, BOLD), text(16, 48, 12, note, SUB)] + out + ['</svg>']) + '\n'


def squarify(items, x, y, w, h):
    """[(weight, thing)], largest first -> (x, y, w, h, thing), filling the rectangle with near squares"""
    if not items or w <= 0 or h <= 0:
        return
    scale = w * h / sum(i[0] for i in items)
    i = 0
    while i < len(items):
        side = min(w, h)
        row, area, worst = [], 0.0, None
        for weight, thing in items[i:]:
            a = weight * scale
            thick = (area + a) / side
            now = max(max(b * scale / thick ** 2, thick ** 2 / (b * scale)) for b, _ in row + [(weight, thing)])
            if worst is not None and now > worst:
                break
            row.append((weight, thing))
            area, worst = area + a, now
        i += len(row)
        thick, off = area / side, 0.0
        for weight, thing in row:
            length = weight * scale / thick
            yield (x + off, y, length, thick, thing) if w < h else (x, y + off, thick, length, thing)
            off += length
        if w < h:
            y, h = y + thick, h - thick
        else:
            x, w = x + thick, w - thick


def treemap(title, bs):
    W, H, T, PAD = 1200, 760, 52, 1.5
    out = head(W, H + T) + [text(8, 22, 16, title, INK, BOLD)]
    x = 8
    for k in (M2, M1, WRITTEN, TODO):
        out.append('<rect x="%d" y="32" width="12" height="12" fill="%s"/>' % (x, COLOUR[k]))
        out.append(text(x + 16, 42, 12, LEGEND[k], SUB))
        x += 30 + 7 * len(LEGEND[k])
    parts = {}
    for b in bs:
        parts.setdefault(b[0], []).append(b)
    big_first = sorted(((total(g), (part, g)) for part, g in parts.items()), key=lambda i: (-i[0], i[1][0]))
    for gx, gy, gw, gh, (part, g) in squarify(big_first, 0, T, W, H):
        label = 14 if gw > 60 and gh > 24 else 0
        out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="#f6f8fa" stroke="#ffffff"/>' % (gx, gy, gw, gh))
        if label:
            out.append(text(round(gx + 3, 1), round(gy + 11, 1), 10, part))
        items = sorted(((b[3], b) for b in g), key=lambda i: (-i[0], i[1][2]))
        for bx, by, bw, bh, (_, name, place, size, status) in squarify(
                items, gx + PAD, gy + PAD + label, gw - 2 * PAD, gh - 2 * PAD - label):
            out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s"><title>%s</title></rect>' % (
                bx, by, max(bw - .5, .3), max(bh - .5, .3), COLOUR[status],
                html.escape('%s  %s  %s B  %s  [%s]' % (name, place, format(size, ','), status, part))))
    return '\n'.join(out + ['</svg>']) + '\n'


def draw(rows):
    bs = boxes(rows)
    game, support = [b for b in bs if b[0] != SUPPORT], [b for b in bs if b[0] == SUPPORT]
    title = 'Ridge Racer: M1 %s, M2 %s' % (share(total(game, M1, M2), total(game)), share(total(game, M2), total(game)))
    names = sorted({b[0] for b in game}, key=lambda n: -total([b for b in game if b[0] == n]))
    table = [('Game code', game, True, 6)]
    table += [(n, [b for b in game if b[0] == n], False, 6 * (n == names[-1])) for n in names]
    table.append((SUPPORT, support, True, 0))
    note = '%s B of game code, every copy counted once. Dark: M2. Light: M1 only. Grey: not yet byte exact. Support code is tracked apart.' % format(total(game), ',')
    for name, s in (('progress.svg', bars(title, note, table)),
                    ('progress-map.svg', treemap(title + ', every routine, sized by its code bytes', bs))):
        with open(os.path.join(ROOT, 'docs', name), 'w', encoding='utf-8') as f:
            f.write(s)

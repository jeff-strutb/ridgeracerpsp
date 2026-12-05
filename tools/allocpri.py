#!/usr/bin/env python3
"""pri.py DUMPDIR FUNC  -- allocator priorities from the lreg/greg dumps.
Local (block-local) pseudos: QTY_CMP_PRI = int(floor_log2(refs)*freq*size / (death-birth) * 10)
Global pseudos: allocno_compare = int((floor_log2(refs)*freq)/live_length*10*size)
freq = sum over each reference of max(1, bbfreq*1000//10000)  (REG_FREQ_FROM_BB)"""
import sys, re, glob, math
d, fn = sys.argv[1], sys.argv[2]
def sect(path):
    t = open(path).read()
    parts = re.split(r'(?m)^;; Function ', t)
    for p in parts[1:]:
        nm = p.split("(")[0].split()[-1]
        if nm == fn or fn in p.split("\n")[0]: return p
    sys.exit('no function')
L = sect(glob.glob(d + '/*.23.lreg')[0]); G = sect(glob.glob(d + '/*.24.greg')[0])
fl = lambda n: n.bit_length() - 1
bbf = {int(m.group(1)): int(m.group(2)) for m in re.finditer(r'Basic block (\d+):.*?freq (\d+)', L)}
info = {}
for m in re.finditer(r'Register (\d+) used (\d+) times across (\d+) insns(?: in block (\d+))?', L):
    r = int(m.group(1)); info[r] = dict(refs=int(m.group(2)), len=int(m.group(3)), blk=m.group(4))
# insns
cnt = {}; freq = {}; first = {}; last = {}
pos = 0; blkpos = {}
for m in re.finditer(r'(?ms)^\((insn|jump_insn|call_insn):\w+ (\d+) \d+ \d+ (\d+) \S+ (.*?)\n(?=\n|;;)', L):
    kind, uid, bb, body = m.group(1), int(m.group(2)), int(m.group(3)), m.group(4)
    mm = re.search(r'\} \(|\) -?\d+ \{', body)
    pat = body
    cm = re.search(r'\) (-?\d+) (\{\w+\} )?\(', body)
    pat = body[:cm.start()] if cm else body
    pos += 1
    for r in re.findall(r'\(reg[^ ()]*:\w+ (\d+)\)', pat):
        r = int(r)
        if r < 100: continue
        cnt[r] = cnt.get(r, 0) + 1
        f = max(1, bbf.get(bb, 0) * 1000 // 10000)
        freq[r] = freq.get(r, 0) + f
        first.setdefault(r, pos); last[r] = pos
loc = {int(a): int(b) for a, b in re.findall(r';; Register (\d+) in (\d+)\.', L)}
order = re.search(r'regs to allocate: ([\d ]+)', G)
order = [int(x) for x in order.group(1).split()] if order else []
disp = {int(a): b for a, b in re.findall(r';; (\d+) in (\d+)', G[G.find('Register dispositions'):])} if 'Register dispositions' in G else {}
rows = []
for r, i in sorted(info.items()):
    n = i['refs']; f = freq.get(r, 0)
    size = 1
    if i['blk'] is not None:
        span = 2 * (last.get(r, 0) - first.get(r, 0)) or 1
        pri = int(fl(n) * f * size / span * 10)
        kind = 'L b' + i['blk']
        rows.append((r, kind, n, cnt.get(r, 0), f, i['len'], span, pri, loc.get(r)))
    else:
        pri = int((fl(n) * f) / (i['len'] or -1) * 10 * size)
        rows.append((r, 'G', n, cnt.get(r, 0), f, i['len'], '', pri, disp.get(r)))
print('reg kind refs(dump/mine) freq len span pri hard')
for r in rows:
    if r[1] == 'G' or '-a' in sys.argv or 1:
        print(*r)
print('global order:', order)

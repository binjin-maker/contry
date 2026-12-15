# Rewrites GUN_ORDER in src/combat.c from the weapon table: sidearms, long guns, shotguns last in each, cheapest first, bounty guns after the ones for sale.
import re, sys
p = sys.argv[1] if len(sys.argv) > 1 else 'src/combat.c'
s = open(p).read()
rows = []
for m in re.finditer(r'    \[(WP_\w+)\] = \{(.*?)\},\n', s):
    f = [x.strip() for x in re.findall(r'\s*("[^"]*"|[^,]+)', m.group(2))]
    assert len(f) == 19, (m.group(1), len(f))
    if f[2] in ('WC_PISTOL', 'WC_RIFLE', 'WC_SHOTGUN'): rows.append((m.group(1), f))
def key(r):
    wid, f = r
    return (wid != 'WP_RUSTY', int(f[9]), f[2] == 'WC_SHOTGUN', int(f[11]) if int(f[11]) else 99999, int(f[10]) * int(f[5]))
order = [wid for wid, f in sorted(rows, key=key)]
a = s.index('const short GUN_ORDER[] = {'); b = s.index('};', a) + 2
s = s[:a] + 'const short GUN_ORDER[] = {' + ', '.join(order) + '};' + s[b:]
open(p, 'w').write(s)
print(len(order), 'guns ordered')

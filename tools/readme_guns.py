# Prints the README gun table from src/combat.c
import re
s = open('src/combat.c').read()
rows = {}
for m in re.finditer(r'    \[(WP_\w+)\] = \{(.*?)\},\n', s):
    f = [x.strip() for x in re.findall(r'\s*("[^"]*"|[^,]+)', m.group(2))]
    rows[m.group(1)] = f
order = re.search(r'const short GUN_ORDER\[\] = \{([^}]*)\}', s).group(1).replace(' ', '').split(',')
T = [('ST_G', 'Dry Gulch'), ('ST_C', 'Copperhead'), ('ST_L', 'San Lazaro'), ('ST_P', 'Perdition'), ('ST_F', 'Fort Caldwell')]
WHO = {'WP_WEASEL': 'Weasel Pete', 'WP_TORMENTA': 'Dynamite Dolores', 'WP_HOWLER': 'Mad Dog Mahoney', 'WP_GOODWORD': 'the Preacher', 'WP_SWEEPER': 'Iron Ike', 'WP_GEMELAS': 'Rosa', 'WP_COLONEL': 'Colonel Crane', 'WP_GOLDEN': 'Sheriff Holt, before the last chapter'}
print('| Gun | Carried | Shots | Where |\n| --- | --- | --- | --- |')
for w in order:
    f = rows[w]
    kind = ('hip' if f[9] == '0' else 'back') + (', shotgun' if f[2] == 'WC_SHOTGUN' else '')
    if w == 'WP_RUSTY': where = 'You start with it'
    elif 'WF_UNIQUE' in f[17]: where = 'Taken off ' + WHO[w] if w != 'WP_GOLDEN' else 'From ' + WHO[w]
    else: where = ', '.join(n for k, n in T if k in f[18].split(' | ')) + f' (${f[11]})'
    note = f[1].strip('"')
    print(f'| **{f[0].strip(chr(34))}** - {note} | {kind} | {f[4]} | {where} |')

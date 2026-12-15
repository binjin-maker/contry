"""Copy the finished tracks into the game and write the track list the game compiles in.
usage: install_music.py <built dir> <game dir>
"""
import sys, os, json, shutil, glob

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sheet

src, game = sys.argv[1], sys.argv[2]
rep = json.load(open(os.path.join(src, 'report.json')))
dst = os.path.join(game, 'res', 'music')
os.makedirs(dst, exist_ok=True)
for f in glob.glob(os.path.join(dst, '*.ogg')):
    os.remove(f)
lines = ['// the soundtrack: X(id, file, volume trim, seamless loop, title, artist, licence)']
tot = 0
for tid, _, title, credit, o in sheet.T:
    r = rep[tid]
    shutil.copy(os.path.join(src, tid + '.ogg'), os.path.join(dst, tid + '.ogg'))
    tot += r['bytes']
    short = {'Maple Leaf Rag (Scott Joplin, 1899)': 'Maple Leaf Rag', 'The Entertainer (Scott Joplin, 1902)': 'The Entertainer'}.get(title, title)
    artist = {'U.S. Air Force Heritage of America Band': 'USAF Heritage of America Band'}.get(credit[0], credit[0])
    lic = {'Public domain': 'PD'}.get(credit[1], credit[1])
    lines.append(f'X({tid.upper()}, {tid}, {r["trim"]:.2f}f, {1 if r["loop"] else 0}, "{short}", "{artist}", "{lic}")')
open(os.path.join(game, 'src', 'music_list.h'), 'w').write('\n'.join(lines) + '\n')
json.dump([dict(id=t[0], title=t[2], artist=t[3][0], license=t[3][1], url=t[3][2], seconds=rep[t[0]]['dur'], source_seconds=rep[t[0]]['src_dur'], loop=rep[t[0]]['loop']) for t in sheet.T], open(os.path.join(src, 'credits.json'), 'w'), indent=1)
print(len(sheet.T), 'tracks installed,', round(tot / 1e6, 2), 'MB')

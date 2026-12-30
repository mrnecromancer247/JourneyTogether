"""goto.py <copy> <to copy> [distance]: walk one test copy to another; tries the stick directions and keeps the one that brings it closer."""
import math, re, subprocess, sys
me, to = int(sys.argv[1]), int(sys.argv[2]); want = float(sys.argv[3]) if len(sys.argv) > 3 else 2.5
def dist():
    o = subprocess.run([sys.executable, 'check4.py', '0.05'], capture_output=True, text=True).stdout
    p = {int(m[1]): eval(m[2]) for m in re.finditer(r'copy (\d) at (\[.*?\])', o)}; return math.dist(p[me], p[to])
def walk(d, s): subprocess.run([sys.executable, 'pad.py', str(me), 'NONE', '%.2f' % s, '%d' % d[0], '%d' % d[1]])
dirs = [(0, -1), (1, 0), (-1, 0), (0, 1)]; d = dist(); print('start %.1f m' % d); i = 0; walk(dirs[0], .3)
for _ in range(16):
    if d <= want: break
    walk(dirs[i], min(1.2, max(.25, (d-want)/7))); n = dist(); 
    if n > d-.2: i = (i+1) % 4
    d = n
print('now %.1f m' % d)

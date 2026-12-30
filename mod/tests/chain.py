"""chain.py <level> <element> [up|down] [depth]: what starts a level element, or what it starts in turn."""
import gzip, re, sys
D = '../../test/Data/Scripts/Level_%s/' % sys.argv[1]; rd = lambda f: gzip.decompress(open(D+f, 'rb').read()).decode('latin1').replace('\r', '')
b = rd('__TriggerInstances.lua.gz'); c = rd('__ClumpInstances.lua.gz')
O = {m[1]: m[0] for m in re.finditer(r'\{ ObjectName = "(\w+)".*?\n  \}', b, re.S)}
CL = {m[1]: re.findall(r'"([0-9a-f]{32})"', m[2]) for m in re.finditer(r'ObjectName = "(\w+)"(.*?)(?=ObjectName|\Z)', c, re.S)}
nm = lambda h: re.search(r'GardenerName = "([^"]*)"', O[h])[1].split('|')[-1]
R = {h: [(k, y) for k, x in re.findall(r'(\w+) = Names\["(\w+)"\]', v) for y in ([x] if x in O else CL.get(x, [])) if y in O] for h, v in O.items()}
def show(h): return nm(h)+' '+' '.join(x for x in re.findall(r'(\w+ = [\w.+-]+)', re.sub(r'Names\["\w+"\]', '', O[h][O[h].find('Vars'):])) if not x.endswith(('false', '= 0', '= Names')))[:170].replace(' = ', '=')
def go(h, d, seen):
    if d > depth or h in seen: return
    seen.add(h)
    for k, y in ([(k, y) for k, y in R[h]] if down else [(k, u) for u in O for k, y in R[u] if y == h]): print('  '*d+('-> ' if down else '<- ')+k+': '+show(y)); go(y, d+1, seen)
down = 'down' in sys.argv; depth = int(sys.argv[-1]) if sys.argv[-1].isdigit() else 3
for h in O:
    if nm(h) == sys.argv[2]: print(show(h)); go(h, 1, set())

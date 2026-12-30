"""fire.py <copies> <level> <element>...: start level elements by name in the given test copies (same as the level doing it)."""
import gzip, re, subprocess, sys
b = gzip.decompress(open('../../test/Data/Scripts/Level_%s/__TriggerInstances.lua.gz' % sys.argv[2], 'rb').read()).decode('latin1')
N = {m[2].split('|')[-1]: m[1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"', b)}
for c in sys.argv[1].split(','):
    code = ' '.join('do local t=Names["%s"] out("FIRE","%s",type(t)) local ok,e=pcall(function() t:Start() end) if not ok then out("FIRE failed",tostring(e)) end end' % (N[e], e) for e in sys.argv[3:])
    subprocess.run(['sh', 'lua.sh', c, code])

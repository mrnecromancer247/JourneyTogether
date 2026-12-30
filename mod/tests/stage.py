"""stage.py <level> <creature>: which level element moves the creature now (number at +0x1250), in every copy."""
import gzip,re,sys; from procmem import *; from els import ptrs; import subprocess,time
lv,name=sys.argv[1:3]; rd=lambda f: gzip.decompress(open('../../test/Data/Scripts/Level_%s/%s.lua.gz'%(lv,f),'rb').read()).decode('latin1')
i=[m[1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"',rd('__DynamicNodeInstances')) if m[2].split('|')[-1].split(':')[-1]==name][0]
t=rd('__TriggerInstances'); E={m[1]:m[2].split('|')[-1]+' ('+m[3]+')' for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"\s*, Type = "(Crea_\w+)"(.*?)(?=ObjectName|\Z)',t,re.S) if i in m[4]}
for n in (1,2,3,4):
    a=ptrs(n,[i]+list(E)); c=C(n); now=struct.unpack('<I',c.rd(a[i]+0x1250,4))[0]
    print('copy',n,[round(x) for x in c.f(a[i]+0x110,3)],'moved by',now,[(v) for k,v in E.items() if k in a and struct.unpack('<I',c.rd(a[k]+0x10,4))[0]==now] or 'nobody')

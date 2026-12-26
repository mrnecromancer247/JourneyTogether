"""texobj.py <copy>: fields of the robe texture objects (element 4 of the cloth barn)."""
import sys,io,contextlib
with contextlib.redirect_stdout(io.StringIO()): exec(open('robe.py').read())
Q=lambda a:struct.unpack('<Q',rd(a,8) or b'\0'*8)[0]
psapi=ctypes.WinDLL('psapi'); mods=(ctypes.c_void_p*1024)(); need=ctypes.c_ulong(); H=ctypes.c_void_p(h)
h2=k.OpenProcess(0x410,False,int(open('D:/DEV/JourneyTogether/runtime/pid'+c).read())); H=ctypes.c_void_p(h2)
psapi.EnumProcessModules(H,mods,ctypes.sizeof(mods),ctypes.byref(need)); M=[]
class MI(ctypes.Structure): _fields_=[('b',ctypes.c_void_p),('s',ctypes.c_ulong),('e',ctypes.c_void_p)]
for i in range(need.value//8):
    mi=MI(); psapi.GetModuleInformation(H,ctypes.c_void_p(mods[i]),ctypes.byref(mi),ctypes.sizeof(mi)); nm=ctypes.create_unicode_buffer(260); psapi.GetModuleBaseNameW(H,ctypes.c_void_p(mods[i]),nm,260); M.append((mi.b,mi.s,nm.value))
def mod(a):
    for b,s,n in M:
        if b<=a<b+s: return '%s+%x'%(n,a-b)
for el in (2,4):
    for off,nm in ((0x666d70,'atlas'),(0x666d98,'glow'),(0x666dc0,'mask')):
        hd=Q(cb+off+el*0x630); res=Q(hd+0x10); o=Q(res+0xc8); print('== el',el,nm,'handle',hex(hd),'obj',hex(o))
        for j in range(0,0x120,8):
            v=Q(o+j); m=mod(Q(v)) if v>0x10000 and rd(v,8) else None
            print('  +%x %x'%(j,v),mod(v) or '',('-> vt '+m) if m else '')
        if el==4 or nm!='atlas': break
hd=Q(cb+0x6698c0); det=Q(Q(hd+0x10)+0xc8)
def dump(tag,a,n):
    print('##',tag,hex(a))
    for j in range(0,n,8):
        v=Q(a+j); m=mod(Q(v)) if v>0x10000 and rd(v,8) else None
        r=rd(a+j,8); print('  +%x %x'%(j,v),mod(v) or '',('-> vt '+m) if m else '',struct.unpack('<2I',r))
for nm,el,off in (('atlas',4,0x666d70),('glow',4,0x666d98),('mask',4,0x666dc0)):
    o=Q(Q(Q(cb+off+el*0x630)+0x10)+0xc8); dump(nm+' +70',Q(o+0x70),0x80)
dump('detail obj',det,0x120); dump('detail +70',Q(det+0x70),0x80)

"""ach.py [copies]: what the achievements look at, in every running test copy: poses, companions with seconds together, how many different people were ever met, achievements kept until the end; and those given (journeyN.log, "[multi] achievement")."""
import sys; sys.path.insert(0,'.')
from procmem import *
sys.stdout.reconfigure(encoding='utf8')
for n in map(int,(sys.argv[1] if len(sys.argv)>1 else '1,2,3,4').split(',')):
    try: c=C(n)
    except OSError: continue
    t=c.q(c.g+0x180)+0x11f60; u=lambda a:struct.unpack('<I',c.rd(a,4))[0]; k=u(t+0x600); d=c.q(c.g+0x170); q=u(c.b+0x3cb79d0)
    def pose(d):
        for a,b in ((0x64a8,0x64cd),(0x64d0,0x64f5)):
            if c.rd(d+0xa390+b,1)[0]: return c.rd(c.q(d+0xa390+a)+0x28,12).split(b'\0')[0].decode('latin1')
    print('copy',n,'pose',pose(c.barn+0xb0),'pair',c.rd(c.barn+0xa2,3).hex(),'| met',[(c.rd(t+0x40+i*0x3c,24).split(b'\0')[0].decode('utf8','replace'),round(c.f(t+0x74+i*0x3c)[0])) for i in range(min(k,16))],'ever',u(t+0xa0c),'| levels',[round(c.f(d+0x60+i*0x158)[0]) for i in range(8)],'| kept',list(struct.unpack('<%dI'%q,c.rd(c.b+0x3cb7950,4*q))) if 0<q<25 else [])
    if n==1: print('  sitting: metres %g seconds %g number %d'%(c.f(c.b+0x3763b4c)[0],c.f(c.b+0x3763b50)[0],u(c.b+0x3763b54)))
    print('  given:',[int(l.split('achievement ')[1].split()[0]) for l in open(R+'journey%d.log'%n,encoding='utf8',errors='replace') if '[multi] achievement' in l])

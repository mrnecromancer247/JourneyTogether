"""Virtual gamepad for test copies: pad.py <copy[,copy]> <A|B|START|UP|DOWN|NONE...> [seconds] [lx ly [rx ry]]   (stick -1..1)"""
import mmap, struct, sys, time
BTN = dict(NONE=0, UP=1, DOWN=2, LEFT=4, RIGHT=8, START=0x10, BACK=0x20, LS=0x40, RS=0x80, LB=0x100, RB=0x200, A=0x1000, B=0x2000, X=0x4000, Y=0x8000)
copies = [int(c) for c in sys.argv[1].split(',')]
b = 0
for n in sys.argv[2].split('+'): b |= BTN[n.upper()]
sec = float(sys.argv[3]) if len(sys.argv) > 3 else 0.15
lx, ly = (float(v) for v in sys.argv[4:6]) if len(sys.argv) > 5 else (0, 0)
rx, ry = (float(v) for v in sys.argv[6:8]) if len(sys.argv) > 7 else (0, 0)
m = mmap.mmap(-1, 48, tagname='Local\\JourneyTogether.pad')
for c in copies: m[(c-1)*12:c*12] = struct.pack('<HBBhhhh', b, 0, 0, int(lx*32767), int(ly*32767), int(rx*32767), int(ry*32767))
time.sleep(sec)
for c in copies: m[(c-1)*12:c*12] = bytes(12)

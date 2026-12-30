# check.py <empty folder>: the launcher against a made-up game folder, Steam folder and GitHub. Touches nothing real. Needs build/test.exe and package.sh done.
import sys; sys.stdout.reconfigure(encoding='utf8')
import os,shutil,subprocess,hashlib,json,threading,http.server,zipfile,time,glob
H=os.path.dirname(os.path.abspath(__file__)); R=os.path.abspath(sys.argv[1]); G=R+'/game'; O=G+'/JourneyTogether'; bad=0
if os.path.exists(R): assert os.path.exists(R+'/made_by_check'),'not my folder'; shutil.rmtree(R)
os.makedirs(R+'/www'); open(R+'/made_by_check','w').close(); D=H+'/../dist/JourneyTogether'
rd=lambda f:open(f,'rb').read()
def wr(f,b): os.makedirs(os.path.dirname(f),exist_ok=True); open(f,'wb').write(b)
def ok(n,c):
    global bad; bad+=not c; print('PASS' if c else 'FAIL',n,flush=True)
orig=rd(H+'/../Journey/libScePad.dll'); mod=rd(D+'/JourneyTogether/libScePad.dll')
open(R+'/j.cs','w').write('''using System;using System.Runtime.InteropServices;using System.Threading;using System.Diagnostics;class J{[DllImport("kernel32")]static extern IntPtr LoadLibrary(string s);
static void Main(){new Thread(()=>{Thread.Sleep(3500);Process.GetCurrentProcess().Kill();}).Start();LoadLibrary(AppDomain.CurrentDomain.BaseDirectory+"libScePad.dll");Thread.Sleep(9000);}}''')
subprocess.run(['C:/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/Roslyn/csc.exe','-nologo','-target:winexe','-platform:x64','-out:'+R+'/Journey.exe',R+'/j.cs'],check=True)
def fresh():
    shutil.rmtree(G,ignore_errors=True); shutil.copytree(D,G); shutil.copy(H+'/build/test.exe',G+'/JourneyTogether.exe'); shutil.copy(R+'/Journey.exe',G); wr(G+'/libScePad.dll',orig)
api={'tag_name':'v0.0.1','assets':[]}; status=200
class S(http.server.SimpleHTTPRequestHandler):
    def __init__(s,*a): super().__init__(*a,directory=R+'/www')
    def log_message(s,*a): pass
    def do_GET(s):
        if s.path!='/api': return super().do_GET()
        b=json.dumps(api).encode(); s.send_response(status); s.send_header('Content-Length',str(len(b))); s.end_headers(); s.wfile.write(b)
srv=http.server.ThreadingHTTPServer(('127.0.0.1',0),S); U='http://127.0.0.1:%d/'%srv.server_port; threading.Thread(target=srv.serve_forever,daemon=True).start()
cloud=R+'/steam/userdata/1/638230/remote/SAVE.BIN'; wr(cloud,b'save one')
seen=''
def run(do='',shot='shot.png',t=40,**k):
    e=dict(os.environ,JTL_STEAM=R.replace('/','\\')+'\\steam',JTL_LOCAL=R+'/local',JTL_API=U+'api',JTL_FILES=U,JTL_RUN=(G+'/Journey.exe').replace('/','\\'),JTL_DO=do,JTL_SHOT=R+'/'+shot,**k); e.pop('JT_INSTANCE',None)
    f=R+'/'+shot+'.txt'; os.path.exists(f) and os.remove(f); subprocess.Popen([G+'/JourneyTogether.exe'],env=e); end=time.time()+t
    while not os.path.exists(f) and time.time()<end: time.sleep(.2)
    time.sleep(.6); s=open(f,encoding='utf8').read() if os.path.exists(f) else 'NO ANSWER'; global seen; seen+=s; print('    ',s.replace('\n',' / ')); return s
def offer(v,exe=None,sha=None,drop=None):
    z=R+'/www/JourneyTogether.zip'
    with zipfile.ZipFile(z,'w') as q:
        for n,b in {'JourneyTogether.exe':rd(H+'/build/test.exe'),'JourneyTogether/libScePad.dll':mod+b'new','JourneyTogether/README.txt':b'r','JourneyTogether/version.txt':v.encode(),'JourneyTogether/saves/SAVE.BIN':b'EVIL','../out.txt':b'EVIL'}.items():
            if n!=drop: q.writestr(n,b)
    api.update(tag_name='v'+v,assets=[{'name':'JourneyTogether.zip','browser_download_url':U+'JourneyTogether.zip','digest':'sha256:'+(sha or hashlib.sha256(rd(z)).hexdigest())}])
log=lambda:open(O+'/logs/JourneyTogether.log',encoding='utf8',errors='replace').read()
backs=lambda:sorted(glob.glob(O+'/saves/backup/*'))

fresh(); s=run(); ok('opens, latest version, save copied',len(backs())==1 and rd(backs()[0]+'/cloud_1.BIN')==b'save one' and 'go True' in s and rd(G+'/libScePad.dll')==orig)
subprocess.run([G+'/Journey.exe']); ok('started from Steam with nothing installed: silent','the game starts' not in log())
s=run('launch'); ok('launch: mod in, original kept, mod woke',rd(G+'/libScePad.dll')==mod and rd(G+'/libScePad_orig.dll')==orig and log().count('the game starts')==1 and not os.path.exists(O+'/start') and len(backs())==1)
subprocess.run([G+'/Journey.exe']); ok('started from Steam, mod installed: sleeps',log().count('the game starts')==1)
subprocess.run([G+'/Journey.exe','+connect_lobby','1']); ok('started by an invite: wakes, log goes on',log().count('the game starts')==2)
wr(cloud,b'save two'); wr(G+'/libScePad.dll',orig); run('launch'); ok('Steam restored its file: put in again; new save copied, old copy kept',rd(G+'/libScePad.dll')==mod and rd(G+'/libScePad_orig.dll')==orig and len(backs())==2 and rd(backs()[0]+'/cloud_1.BIN')==b'save one')
wr(O+'/saves/SAVE.BIN',b'mine'); offer('9.9.9',sha='0'*64); s=run('update'); ok('damaged download refused','version' and open(O+'/version.txt').read().strip()!='9.9.9' and rd(O+'/libScePad.dll')==mod)
offer('9.9.9',drop='JourneyTogether/version.txt'); run('update'); ok('incomplete archive refused',rd(O+'/libScePad.dll')==mod and os.path.exists(G+'/JourneyTogether.exe'))
offer('9.9.9'); s=run(shot='new_en.png'); ok('new version offered','9.9.9' in s)
s=run('update',shot='upd.png'); time.sleep(1); ok('updated, restarted; saves and logs untouched, nothing outside',open(O+'/version.txt').read()=='9.9.9' and rd(O+'/libScePad.dll')==mod+b'new' and rd(O+'/saves/SAVE.BIN')==b'mine' and not os.path.exists(R+'/out.txt') and not glob.glob(G+'/**/*.old',recursive=True) and not os.path.exists(O+'/update'))
run('launch'); ok('launch after the update puts the new mod in',rd(G+'/libScePad.dll')==mod+b'new' and rd(G+'/libScePad_orig.dll')==orig)
run('remove'); ok('mod removed, saves stay',rd(G+'/libScePad.dll')==orig and not os.path.exists(G+'/libScePad_orig.dll') and rd(O+'/saves/SAVE.BIN')==b'mine')
shutil.rmtree(O+'/saves/backup'); wr(O+'/saves/backup',b'x'); run('launch'); ok('copy impossible: the game starts all the same',rd(G+'/libScePad.dll')==mod+b'new'); os.remove(O+'/saves/backup'); run('remove')
os.remove(O+'/libScePad.dll'); s=run('launch',shot='nomod.png'); ok('mod file eaten by an antivirus: said, game not started',rd(G+'/libScePad.dll')==orig and 'antivirus' in s)
status=404; s=run(); ok('nothing published yet','latest' in s); status=500; s=run(shot='offline.png'); ok('no connection: can still play','could not' in s.lower() and 'go True' in s)
os.remove(G+'/Journey.exe'); s=run(shot='nogame.png'); ok('not in the game folder: said','go False' in s)
status=200; shutil.copy(R+'/Journey.exe',G)
for have,new,want in ('0.8.3-beta','0.8.2-beta',0),('0.8.3-beta','0.8.3-beta',0),('0.8.3-beta','0.8.3',1),('0.8.3-beta','0.8.10-beta',1),('0.8.3-beta','1.0.0',1),('1.0.0','0.8.3-beta',0),('1.0.0','1.0.1',1):
    wr(O+'/version.txt',have.encode()); offer(new); s=run(); ok('%s, published %s: %s'%(have,new,'offered' if want else 'quiet'),('is out' in s)==bool(want))
fresh(); s=run(shot='final.png'); f=open(G+'/libScePad.dll','rb'); threading.Timer(3,f.close).start(); s=run('launch'); ok('file held for a moment: waited for it',rd(G+'/libScePad.dll')==mod and rd(G+'/libScePad_orig.dll')==orig)
f=open(G+'/libScePad.dll','rb'); wr(O+'/libScePad.dll',mod+b'x'); s=run('launch'); f.close(); ok('file held for good: said in English, nothing broken','could not be changed' in s and rd(G+'/libScePad.dll')==mod and rd(G+'/libScePad_orig.dll')==orig)
ok('English only, own save named',not any('\u0400'<=c<='\u04ff' for c in seen+log()) and 'its own save' in seen)
print('ALL GOOD' if not bad else '%d FAILED'%bad); srv.shutdown()

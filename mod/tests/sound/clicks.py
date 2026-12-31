"""clicks.py <wav>...: breaks in a recording of procrec: clicks, gaps, share of high tones. The click at 0.03 s is the start of the recording itself."""
import sys,numpy as np
for f in sys.argv[1:]:
    d=np.frombuffer(open(f,'rb').read()[44:],'<f4').reshape(-1,2).astype(float); pk=abs(d).max(); 
    if pk==0: print(f,'SILENT'); continue
    m=d/pk; x=m.mean(1); r=np.sqrt((x**2).mean())
    # click: third difference far above its neighbourhood (5 ms median)
    e=abs(np.diff(m,3,axis=0)).max(1); n=240; k=len(e)//n; b=e[:k*n].reshape(k,n); pkb=b.max(1); med=np.median(b,1); base=np.array([np.median(pkb[max(0,i-10):i+11]) for i in range(k)])
    c=(pkb>8*base+1e-4)&(pkb>.01); at=np.flatnonzero(c); at=at[np.r_[True,np.diff(at)>2]] if len(at) else at
    z=(abs(m)<1e-7).all(1); w=np.diff(np.r_[0,z.astype(int),0]); a=np.flatnonzero(w==1); q=np.flatnonzero(w==-1); g=[(round(i/48000,2),round((j-i)/48,1)) for i,j in zip(a,q) if j-i>48]
    sp=abs(np.fft.rfft(x*np.hanning(len(x))))**2; fr=np.fft.rfftfreq(len(x),1/48000); hi=sp[fr>8000].sum()/sp.sum()
    print(f.split('/')[-1],'%.0f s rms/peak %.3f | clicks %d (%.1f/s) at %s | zero gaps %d %s | above 8 kHz %.4f'%(len(x)/48000,r,len(at),len(at)/(len(x)/48000),[round(i*.005,2) for i in at[:8]],len(g),g[:5],hi))

# The recorded strokes for the plugin: res/tones/strokes.ogg and bank.bin
# Source: a guitar in C standard, recorded for this plugin (not in the repository), through a clean amp without effects. DIR/4Bridge, DIR/1 Neck: one file a string,
#         frets 0 2 4 6 8 10 12 15 19, each softly, then hard, left to ring; DIR/6 Mutes: the same frets, one stroke each; DIR/7 Slides: 5-7, 7-5, 5-9, 9-5, 5-12, 12-5 on every string;
#         DIR/8 Sounds: strokes over dead strings, the pick's edge along a wound string
# python3 tools/sound/bank.py DIR
import soundfile as sf,numpy as np,os,struct,subprocess,sys
from scipy.signal import butter,sosfiltfilt,stft,istft
from scipy.ndimage import gaussian_filter1d
from scipy.interpolate import CubicSpline
SR=48000; R=sys.argv[1]; ST={'tiefes C':(0,36),'F':(1,41),'Bb':(2,46),'Eb':(3,51),'G':(4,55),'hohes C':(5,60)}; KIND={'4Bridge':0,'1 Neck':1,'6 Mutes':2}; FR=(0,2,4,6,8,10,12,15,19)
HARD,SOFT=6.0,4.2      # seconds of a note that are kept; after that the string goes on in the plugin
def load(f): x,s=sf.read(R+'/'+f); assert s==SR; return x.mean(1) if x.ndim>1 else x
db=lambda v:20*np.log10(np.maximum(v,1e-9)); rms=lambda y:np.sqrt((y**2).mean()+1e-20); hz=lambda n:440*2**((n-69)/12); hp=lambda y,f:sosfiltfilt(butter(2,f,'hp',fs=SR,output='sos'),y)
def pitch(y,lo,hi):
    y=y-y.mean(); n=len(y); N=1<<int(np.ceil(np.log2(2*n))); w=np.hanning(n); A=np.fft.irfft(abs(np.fft.rfft(y*w,N))**2)[:n//2]; W=np.fft.irfft(abs(np.fft.rfft(w,N))**2)[:n//2]; A=A/np.maximum(W,1e-9); A/=A[0]+1e-20; a,b=int(SR/hi),min(int(SR/lo),len(A)-2); k=a+int(np.argmax(A[a:b])); d=.5*(A[k-1]-A[k+1])/(A[k-1]-2*A[k]+A[k+1]+1e-12); return 69+12*np.log2(SR/(k+d)/440),A[k]
# ---- where the strokes are, and which is which: he played them in a known order
def begins(m,gap,lo):
    b=480; e=db(np.sqrt((m[:len(m)//b*b].reshape(-1,b)**2).mean(1))); on=[]
    for i in range(5,len(e)-5):
        if e[i]>lo and e[i]-e[max(0,i-12):i-1].min()>14:
            if not on or i-on[-1]>gap*100: on.append(i)
            elif i-on[-1]>40 and e[on[-1]:on[-1]+12].max()-e[on[-1]+30:on[-1]+40].mean()>18 and gap>2: on[-1]=i      # what was there before was only a knock: it did not ring. The stroke comes after it
    return [(i*b,float(e[i:i+12].max())) for i in on]
def like(y,o):      # how well each fret explains the partials
    N=1<<18; S=abs(np.fft.rfft(y*np.hanning(len(y)),N)); out=[]
    for f in FR:
        q=hz(o+f); s=0.
        for h in range(1,9): k=q*h*np.sqrt(1+1e-4*h*h); s+=np.log(S[int(k*.975*N/SR):int(k*1.025*N/SR)+1].max()+1e-6)-np.log(S[int(q*(h-.62)*N/SR):int(q*(h-.38)*N/SR)+1].max()+1e-6)
        out.append(s/8)
    return np.array(out)
def strokes(d,name):
    m=load(f'{d}/{name}.wav'); s,o=ST[name]; short=KIND[d]==2; on=begins(m,.9 if short else 3.,-42); per=1 if short else 2; want=[i for i in range(len(FR)) for _ in range(per)]; t0,L=(.05,.35) if short else (.15,1.2)
    S=np.array([like(m[a+int(t0*SR):a+int((t0+L)*SR)],o) for a,_ in on]); n,k=len(on),len(want); D=np.full((n+1,k+1),-1e9); D[:,0]=0; T={}      # a false start costs less than a wrong fret
    for i in range(1,n+1):
        for j in range(1,k+1): a,b=D[i-1,j]-(.0 if on[i-1][1]<-32 else .6),D[i-1,j-1]+S[i-1][want[j-1]]; D[i,j]=max(a,b); T[i,j]=b>=a
    i,j,q=n,k,[]
    while i and j:
        if T[i,j]: q.append((want[j-1],on[i-1][0],on[i-1][1],on[i][0] if i<n else len(m))); j-=1
        i-=1
    out=[]
    for f in range(len(FR)):
        t=sorted([v for v in q if v[0]==f],key=lambda v:v[2]); assert len(t)==per,(d,name,FR[f],len(t)); out+=[(v[1],v[3],o+FR[f],v[2],0 if short else int(r==0)) for r,v in enumerate(t)]
    return m,s,out
# ---- its own hiss and hum taken out; how they sound is heard between the notes
NF,HOP=4096,512
def silence(files):
    Z=[]
    for f in files: m=load(f); e=np.array([rms(m[i:i+NF]) for i in range(0,len(m)-NF,HOP*2)]); q=np.sort(e)[int(len(e)*.012)]; Z+=[abs(np.fft.rfft(m[i*HOP*2:i*HOP*2+NF]*np.hanning(NF)))**2 for i in np.where(e<=q)[0]]
    return gaussian_filter1d(np.mean(Z,0),2)/(np.hanning(NF).sum()**2)      # as stft scales it
HISS={d:silence([f'{d}/{n}.wav' for n in ST]) for d in KIND}
SB=(2.14e-4,1.45e-4,.87e-4,2.93e-4,.84e-4,.28e-4)      # how stiff each open string is, measured: partial h lies at h*f0*sqrt(1+B*h*h); half an octave up, and B is twice as large (1/length^2)
def clean(y,note,on,short,NP,B):
    f,t,Y=stft(y,SR,nperseg=NF,noverlap=NF-HOP); P=abs(Y)**2; r2=(f/hz(note))**2; fr=np.sqrt((np.sqrt(1+4*B*r2)-1)/(2*B)); away=(abs(fr-np.round(fr))>.28)&(f>2200)&(f<6000); late=(t*SR>on+SR*(.25 if short else .6)); lev=np.ones(P.shape[1])
    if hz(note)*.25>14: q=np.median(P[away]/NP[away][:,None],0)/.69; q=gaussian_filter1d(q,3); lo=np.median(q[late]) if late.sum()>5 else 1.; lev=np.where(late,np.clip(q,0,3),min(lo,3)); lev=gaussian_filter1d(lev,2)
    post=P/np.maximum(NP[:,None]*lev[None],1e-22); G=np.zeros_like(P); fl=10**(-38/20)
    for rev in (0,1):
        prev=np.ones(len(f)); idx=range(P.shape[1]-1,-1,-1) if rev else range(P.shape[1])
        for i in idx: pri=.965*prev+.035*np.maximum(post[:,i]-1,0); g=np.maximum(pri/(2.2+pri),fl); G[:,i]=np.maximum(G[:,i],g); prev=np.minimum(g**2*post[:,i],1e6)
    # late in a note only its partials sound: what lies between them goes
    tooth=np.exp(-(np.maximum(abs(fr-np.round(fr))*hz(note)-(9+.0022*f),0)/9)**2); w=np.clip((t*SR-on-SR*(.12 if short else .30))/(SR*.35),0,1)[None]; G*=1-(1-np.maximum(tooth,.03)[:,None])*w*np.clip((40-fr)/10,0,1)[:,None]*(hz(note)>60)
    _,o=istft(Y*G,SR,nperseg=NF,noverlap=NF-HOP); o=np.pad(o,(0,max(0,len(y)-len(o))))[:len(y)]; k=np.zeros(len(y)); a,b=max(0,on-120),on+int(.014*SR); k[a:b]=1; k[b:b+600]=np.linspace(1,0,len(k[b:b+600])); k[max(0,a-60):a]=np.linspace(0,1,a-max(0,a-60)); return o*(1-k)+y*k
# ---- the way back through the plugin's own clean amp (dsp/board.h, Amp): what comes out at INIT is the guitar as it was recorded
def bq(t,f,q,g=0):
    A=10**(g/40); w=2*np.pi*f/SR; c,s=np.cos(w),np.sin(w); al=s/(2*q)
    if t=='l': b,a=[(1-c)/2,1-c,(1-c)/2],[1+al,-2*c,1-al]
    elif t=='h': b,a=[(1+c)/2,-(1+c),(1+c)/2],[1+al,-2*c,1-al]
    elif t=='b': b,a=[1+al*A,-2*c,1-al*A],[1+al/A,-2*c,1-al/A]
    else: r=2*np.sqrt(A)*al; b,a=[A*((A+1)+(A-1)*c+r),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-r)],[(A+1)-(A-1)*c+r,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-r]
    return b,a
AMP=[('h',38,.7),('h',40,.8),('b',117.2,.8,-7.57),('b',448.2,.7,-7.38),('b',1307,.8,-8.6),('l',5000,.61),('l',6250,.6),('hs',7500,.7,-5)]
def undo(x):
    n=1<<int(np.ceil(np.log2(len(x)+16384))); z=np.exp(-2j*np.pi*np.fft.rfftfreq(n)); f=np.fft.rfftfreq(n,1/SR); H=np.ones(len(z),complex)
    for q in AMP: b,a=bq(*q); H*=(b[0]+b[1]*z+b[2]*z*z)/(a[0]+a[1]*z+a[2]*z*z)
    m=np.abs(H); want=np.clip(1/np.maximum(m,1e-6),10**(-14/20),10**(17/20)); want=np.where(f<50,want[np.searchsorted(f,50)]*(f/50)**1.5,want); want*=1/np.sqrt(1+(f/9000)**10)      # and as a filter that rings nothing forward: minimum phase
    full=np.concatenate([want,want[-2:0:-1]]); c=np.fft.ifft(np.log(np.maximum(full,1e-7))).real; w=np.zeros(n); w[0]=1; w[1:n//2]=2; w[n//2]=1; M=np.exp(np.fft.fft(c*w))[:len(z)]; return np.fft.irfft(np.fft.rfft(x,n)*M,n)[:len(x)]
rows=[]
def lift(y,t0=.25):      # where the finger leaves the string (samples), or None: from there it drops far more quickly than a string dies, and it does not come back as a beat does
    e=np.array([db(rms(y[i:i+2400])) for i in range(0,len(y)-2400,1200)])
    for j in range(int(t0/.025),len(e)-4):
        if e[j+4]<e[j]-5 and e[j+4:j+12].max()<e[j]-4.5: return max(0,j*1200-480)
    return None
for d,kind in KIND.items():
    for name in ST:
        m,s,o=strokes(d,name); o_=ST[name][1]
        for a,z,note,lv,soft in o:
            short=kind==2; L=int((2.6 if short else SOFT if soft else HARD)*SR); pre=int(.12*SR); y=m[max(0,a-pre):min(z-int(.10*SR),a+L+2400)]; p=min(a,pre); h=np.abs(hp(y,200)); en=np.array([h[i:i+240].max() for i in range(0,p+int(.55*SR),240)]); i0=max(0,(p-2400)//240); j=i0+int(np.argmax(en[i0:]>.42*en[i0:].max())); q=max(0,j*240-int(.012*SR)); on=q+int(np.argmax(h[q:]>.14*en[i0:].max())); y=clean(y,note,on,short,HISS[d],SB[s]*2**((note-o_)/6)); y=hp(y,34); y=undo(y); y=y[max(0,on-int(.0035*SR)):][:L]
            e=np.array([rms(y[i:i+480]) for i in range(0,len(y)-480,480)]); top=e[:20].max(); q=np.where(e<top*10**(-(56 if short else 46)/20))[0]; q=q[q>20]; y=y[:q[0]*480] if len(q) else y; k=int(min(.09*SR,len(y)//3)) if short else int(.05*SR)      # to where the hand has stopped it, or it is as good as gone
            if not short and (c:=lift(y,.6)) is not None: print('   the hand stopped it:',d,s,note,'soft' if soft else 'hard','%.2f of %.2f s'%(c/SR,len(y)/SR)); y=y[:c]
            n,c=pitch(y[int((.06 if short else .3)*SR):int((.30 if short else 1.4)*SR)],hz(note)*.96,hz(note)*1.04); y[:96]*=np.linspace(0,1,96)**2; y[-k:]*=np.linspace(1,0,k)**2; rows.append(dict(kind=kind,str=s,note=note,soft=soft,rr=0,y=y,cent=(n-note)*100 if c>.9 else 0.,sure=c,lv=rms(y[:int(.15*SR)])))
    print(d,sum(r['kind']==kind for r in rows),'strokes, mean',round(np.mean([len(r['y'])/SR for r in rows if r['kind']==kind]),2),'s; cents',np.percentile([r['cent'] for r in rows if r['kind']==kind],[0,50,100]).round(1),'unsure',sum(r['sure']<.9 for r in rows if r['kind']==kind))
# ---- dead strings: whole strokes over all six, down (kind 3) and up (4), and the pick's edge along a string (5)
snd=load('8 Sounds/Unbenannt 1.wav'); N8=silence(['8 Sounds/Unbenannt 1.wav'])
def scrape(y,NP=None,floor=.02):      # its hiss out, nothing else
    NP=N8 if NP is None else NP; f,t,Y=stft(y,SR,nperseg=1024,noverlap=768); n=np.interp(f,np.arange(len(NP))*SR/NF,NP)*NF/1024; P=abs(Y)**2; G=np.maximum(1-1.6*n[:,None]/np.maximum(gaussian_filter1d(gaussian_filter1d(P,1.2,axis=0),1.2,axis=1),1e-22),floor); _,o=istft(Y*G,SR,nperseg=1024,noverlap=768); return np.pad(o,(0,max(0,len(y)-len(o))))[:len(y)]
quiet=scrape(snd); shots=[]; h=np.abs(hp(snd,300)); hits=[]; i=int(1.5*SR)
while i<int(12.6*SR):
    if h[i:i+48].max()>.02: a=i-int(.02*SR); e=h[a:a+int(.1*SR)]; hits.append(a+int(np.argmax(e>.08*e.max()))); i+=int(.14*SR)
    else: i+=48
def way(a):      # which end of the strings the pick meets first: low before high is down
    y=snd[a-96:a+int(.030*SR)]; lo=np.abs(sosfiltfilt(butter(2,(80,260),'bp',fs=SR,output='sos'),snd[a-2400:a+4800]))[2400:2400+1440]; hi=np.abs(sosfiltfilt(butter(2,(1500,5000),'bp',fs=SR,output='sos'),snd[a-2400:a+4800]))[2400:2400+1440]; t=np.arange(1440); return (t*hi).sum()/hi.sum()-(t*lo).sum()/lo.sum()
W=np.array([way(a) for a in hits]); mid=np.median(W); cnt={3:0,4:0}
for a,w in zip(hits,W):
    kind=3 if w>=mid else 4; L=int(.34*SR); nx=[b for b in hits if b>a]; L=min(L,(nx[0]-a-int(.015*SR)) if nx else L); pre=int(.004*SR); y=quiet[a-pre:a+L].copy(); k=int(min(.13*SR,L*.6)); y[-k:]*=np.linspace(1,0,k)**1.5; y=undo(hp(np.pad(y,(2000,0)),45))[2000:]; y[:96]*=np.linspace(0,1,96)**2; y[-48:]*=np.linspace(1,0,48); shots.append(dict(kind=kind,str=0,note=0,soft=0,rr=cnt[kind],y=y,cent=0.,lv=rms(y[:int(.09*SR)]))); cnt[kind]+=1
for rr,(a,L) in enumerate(((13.33,.36),(13.98,.40),(14.75,.42),(15.42,.42),(16.12,.38))): y=quiet[int(a*SR):int((a+L)*SR)].copy(); k=int(.05*SR); y=undo(hp(np.pad(y,(2000,0)),45))[2000:]; y[:k]*=np.linspace(0,1,k)**2; y[-k:]*=np.linspace(1,0,k); shots.append(dict(kind=5,str=0,note=0,soft=0,rr=rr,y=y,cent=0.,lv=rms(y)))
print('dead strings: down, up',cnt)
# ---- slides: the finger as it was recorded, from the note before to the note after (kind 6 up, 7 down), both ways as they were played
def frets(m,o,a,z,t0,t1):      # when the finger passes each fret from a to z: the path through "which fret's period fits best" that only goes one way
    T=np.arange(int(t0*SR),int(t1*SR),48); S=[]; way_=1 if z>a else -1
    for k in range(a,z+way_,way_):
        best=None
        for dc in (-.05,.05,.15,.25,.35,.5):
            P=SR/hz(o+k+dc); L=int(round(P)); w=int(1.5*P); r=[]
            for t in T: i=t-(w+L)//2; u,b=m[i:i+w],m[i+L:i+L+w]; r.append((u*b).sum()/np.sqrt((u*u).sum()*(b*b).sum()+1e-15))
            best=np.array(r) if best is None else np.maximum(best,r)
        S.append(best)
    S=np.array(S); D=S[:,0].copy(); D[1:]=-1e9; B=[]
    for j in range(1,len(T)): up=np.r_[-1e9,D[:-1]]; b=up>D; D=np.where(b,up,D)+S[:,j]; B.append(b)
    i=len(S)-1; st=[]
    for j in range(len(T)-1,0,-1):
        if B[j-1][i]: st.append(int(T[j])); i-=1
    return st[::-1]
def join(a,b,P,x):      # a, then b, over x samples, b moved by up to a period to where the waves meet; also: how much of b was left out
    x=min(x,len(a)//2,len(b)//2); q=a[-x:]; L=[(q*b[i:i+x]).sum()/np.sqrt((b[i:i+x]**2).sum()+1e-12) for i in range(0,max(1,min(int(P)+1,len(b)-x)))]; i=int(np.argmax(L)); f=np.linspace(0,1,x); f=f*f*(3-2*f); return np.concatenate([a[:-x],q*(1-f)+b[i:i+x]*f,b[i+x:]]),i
LEAD=int(.026*SR); seen=0
def bent(y,by): n=int(len(y)/2**(by/12)); return CubicSpline(np.arange(len(y)),y)(np.arange(n)*2**(by/12)) if abs(by)>.01 else y      # so many semitones higher
def after(a,b,P,step):      # b begins with the finger landing: that stays whole; a ends where the waves meet, and the step in loudness is the one that was played
    x=int(.0025*SR); q=[(a[len(a)-i-x:len(a)-i]*b[:x]).sum()/np.sqrt((a[len(a)-i-x:len(a)-i]**2).sum()+1e-12) for i in range(min(int(P)+1,len(a)-x-1))]; i=int(np.argmax(q)); a=a[:len(a)-i]; b=b*step*rms(a[-480:])/rms(b[96:576]); f=np.linspace(0,1,x); f=f*f*(3-2*f); return np.concatenate([a[:-x],a[-x:]*(1-f)+b[:x]*f,b[x:]]),len(a)-x
def falls(y,t0,t1):      # dB a second
    e=np.array([rms(y[i:i+2400]) for i in range(int(t0*SR),min(len(y),int(t1*SR))-2400,2400)]); return -np.polyfit(np.arange(len(e))*.05,db(e),1)[0] if len(e)>5 else None
DIES={(r['str'],r['note']):falls(r['y'],.35,2.2) for r in rows if r['kind']==0 and not r['soft']}      # a string that was slid along dies more quickly under the finger; here it rings on as if it had been struck
if '-v' in sys.argv: [print('dies away, dB/s:',n,[round(DIES[s,o+f],1) if DIES.get((s,o+f)) else '-' for f in FR]) for n,(s,o) in ST.items()]
def goes_on(y,s,note):      # his finger left the string there: from there on the same string rings, as it was struck at this fret or beside it, from the moment on where it sounds most alike
    u=y[-int(.30*SR):]; p,c=pitch(u,hz(note)*.96,hz(note)*1.04); x=int(.10*SR); w=np.hanning(x)
    def tint(v): F=abs(np.fft.rfft(v*w,1<<14)); f=np.fft.rfftfreq(1<<14,1/SR); return np.array([np.sqrt((F[(f>hz(note)*(h-.4))&(f<hz(note)*(h+.4))]**2).sum()) for h in range(1,11)])
    want=tint(y[-x:]); want/=np.sqrt((want**2).sum()); best=(-1,)
    for r in rows:
        if r['kind']!=0 or r['str']!=s or abs(r['note']-note)>3: continue
        b=bent(r['y'],(p if c>.9 else note)-r['note']-r['cent']/100)
        for i in range(int(.15*SR),len(b)-int(1.7*SR),int(.04*SR)): q=tint(b[i:i+x]); l=float((q*want).sum()/np.sqrt((q**2).sum()))-.004*abs(r['note']-note); best=(l,i,b,r['note']) if l>best[0] else best
    l,i,b,n=best; t=b[i:i+int(1.7*SR)]*(rms(y[-x:])/rms(b[i:i+x])); z,_=join(y,t,SR/hz(note),x); print('   the finger left it: string',s,'note',note,'after %.2f s, goes on from %.2f s of'%(len(y)/SR,i/SR),n,'alike %.3f'%l); return z[:int(1.5*SR)]
HS=silence([f'7 Slides/{n}.wav' for n in ST])
def straight(y,at,note):      # a finger that lands hard pulls the note sharp for a moment, then it sinks: a third of that stays
    q=[]
    for t in (.06,.14,.24,.36,.5,.68,.88,1.1,1.3):
        i=at+int(t*SR); u=y[i-int(.05*SR):i+int(.10*SR)]
        if len(u)==int(.05*SR)+int(.10*SR): p,c=pitch(u,hz(note)*.96,hz(note)*1.04); q+=[(t+.025,p-note)] if c>.92 and abs(p-note)<.6 else []
    if len(q)<4: return y.copy()
    t,p=np.array(q).T; p=np.convolve(np.pad(p,1,'edge'),[.25,.5,.25],'valid'); n=len(y)-at; dev=np.interp(np.arange(n)/SR,t,p-p[-2:].mean())*.67; dev*=np.clip(np.arange(n)/(.02*SR),0,1); pos=np.cumsum(2**(-dev/12))-1; pos=pos[pos<n-2]; return np.concatenate([y[:at],CubicSpline(np.arange(n),y[at:])(pos)])
for name,(s,o) in ST.items():
    raw=load(f'7 Slides/{name}.wav'); on=[a for a,_ in begins(raw,1.5,-40)]; seq=[(5,7),(7,5),(5,9),(9,5),(5,12),(12,5)]
    if name=='Eb': seq=[(5,7),(7,5)]+seq      # these two he played twice
    assert len(on)==len(seq),(name,len(on)); m=undo(hp(scrape(raw,HS),36))
    for q,(a,z) in enumerate(seq):
        end=(on[q+1] if q+1<len(on) else len(raw)); lv=np.array([rms(raw[i:i+480]) for i in range(on[q],end-480,480)]); stop=on[q]+480*(np.where(lv>lv.max()*10**(-30/20))[0][-1]-8); P5=SR/hz(o+max(a,z)); st=frets(raw,o,a,z,on[q]/SR+.35,min(on[q]/SR+2.2,stop/SR-.3)); n=abs(z-a); up=int(z>a); assert len(st)==n; per=[SR/hz(o+a+(1 if up else -1)*i) for i in range(n+1)]; land=st[-1]-int(.0012*SR)*(1-up); last=m[land:min(stop,land+int(1.5*SR))].copy(); off=lift(m[land:min(end,land+int(1.8*SR))]); off=None if off is None or off>=len(last) else off; last=last if off is None else last[:off]; own=falls(last,.12,1.5); fit=np.interp(z,FR,[DIES.get((s,o+f)) or 6. for f in FR]); more=np.clip((own or fit)-fit,0,12); t_=np.maximum(np.arange(len(last))/SR-.06,0); last*=10**(np.minimum(more*t_,13)/20); last=last if len(last)>=int(1.5*SR) else goes_on(last,s,o+z)
        for speed,most in ((0,1e9),(1,.040),(2,.015)):
            y=m[st[0]-int(.075*SR):st[0]]; marks=[]      # as it was played; the time on each fret as long as this speed lets it
            for i in range(n):
                marks.append(len(y)); p=m[st[i]:st[i+1] if i<n-2 else land] if i<n-1 else last
                if i<n-1:
                    want=max(int(most*SR) if most<1e8 else 10**9,int(2.1*per[i+1]))
                    if len(p)>want*1.15 and len(p)>3*per[i+1]: h=want//2; p,_=join(p[:h+int(.35*per[i+1])],p[len(p)-(want-h)-int(1.0*per[i+1]):],per[i+1],int(.8*per[i+1]))
                y=np.concatenate([y,p])
            y=straight(y,marks[-1],o+z); k=int(.05*SR); y[-k:]*=np.linspace(1,0,k)**2; note=o+z; t,c=pitch(y[marks[-1]+int(.45*SR):][:int(.7*SR)],hz(note)*.96,hz(note)*1.04); rows.append(dict(kind=6 if up else 7,str=s,note=note,soft=0,rr=speed,y=y,cent=(t-note)*100 if c>.9 else 0.,lv=1.,g=1.,marks=marks,take=seen)); seen+=1
            if speed==0 and '-v' in sys.argv: print(name,a,z,'ms',[round((v-st[0])/48) for v in st],'cent',round(rows[-1]['cent'],1),'rest',round(len(last)/SR,2))
# loudness: as it was played, single strokes pulled together; soft ones brought up to the hard ones (how hard is the key's business)
ref=np.exp(np.mean([np.log(r['lv']) for r in rows if r['kind']<2 and not r['soft']])); sf_=np.exp(np.mean([np.log(r['lv']) for r in rows if r['kind']<2 and r['soft']]))
for r in rows:
    if r['kind']>5: continue
    c=(sf_ if r['soft'] else ref); mean=np.exp(np.mean([np.log(q['lv']) for q in rows if q['kind']==r['kind'] and q['soft']==r['soft']])); r['g']=.25/c*(mean/r['lv'])**.92
for r in shots: r['g']=(.36 if r['kind']<5 else .10)/r['lv']      # one hand, one force: how hard is the key's business
rows+=shots
def let(y):      # the pick rests on the string for up to 17 ms before it lets go; then the note would come late, and every one by another time: it begins 4.5 ms before
    e=np.convolve(np.diff(y[:4800])**2,np.ones(96)/96,'valid'); k=int(np.argmax(e>.1*e[:3000].max())); return max(0,k-int(.0045*SR)+48) if k>.0055*SR else 0
pcm=[np.zeros(64,'f4')]; at=64; out=[]
for r in rows:
    y=r['y']*r['g']
    if r['kind']<3: q=let(y); y=y[q:].copy(); n=min(q,72); y[:n]*=.5-.5*np.cos(np.pi*np.arange(n)/72)
    p=abs(y).max()
    if r['kind']<6: out.append((r['note'],r['str'],r['soft']|r['kind']<<1,r['rr'],at,len(y),0,0,r['cent'],p/.92))
    else:      # one recording serves for every way that ends where it ends: it is entered shortly before the fret where that way begins
        M=r['marks']; D=[LEAD if i==0 else min(LEAD,M[i]-M[i-1]-48) for i in range(len(M))]; [out.append((r['note'],r['str'],r['kind']<<1,r['rr'],at+M[i]-D[i],len(y)-M[i]+D[i],M[-1]-M[i]+D[i],len(M)-i,r['cent'],p/.92)) for i in range(len(M))]
    pcm+=[(y/p*.92).astype('f4'),np.zeros(128,'f4')]; at+=len(y)+128
for r in rows:      # a stroke that does not ring is a knock that was taken for one
    if r['kind']<2: q=r['y']; assert len(q)>1.5*SR and db(rms(q[int(.03*SR):int(.13*SR)]))-db(rms(q[int(.30*SR):int(.40*SR)]))<10,('does not ring',r['kind'],r['str'],r['note'],r['soft'])
os.makedirs('res/tones',exist_ok=True); a=np.concatenate(pcm+[np.zeros(4096,'f4')]); a.tofile('/tmp/s.f32')
subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar','48000','-ac','1','-i','/tmp/s.f32','-c:a','libvorbis','-q:a','6','-map_metadata','-1','-fflags','+bitexact','-flags:a','+bitexact','res/tones/strokes.ogg'],check=True)
with open('res/tones/bank.bin','wb') as h:
    h.write(struct.pack('<4sii',b'MOL1',len(out),len(a))); [h.write(struct.pack('<iiiiiiiiff',*o)) for o in out]
print('   dead strings, ms:',[round(len(r['y'])/48) for r in shots])
[print('   loud:',r['kind'],r['str'],r['note'],r['soft'],round(o[9],2)) for r,o in zip([q for q in rows if q['kind']<6],out) if o[9]>1.6]
print(len(out),'strokes',{k:sum(r['kind']==k for r in rows) for k in range(8)},round(len(a)/SR),'s',os.path.getsize('res/tones/strokes.ogg')//1000,'kB; cents',np.percentile([o[8] for o in out],[0,50,100]).round(1),'peaks',np.percentile([o[9] for o in out],[0,50,100]).round(2),'mutes ms',np.percentile([len(r['y'])/48 for r in rows if r['kind']==2],[0,50,100]).round())

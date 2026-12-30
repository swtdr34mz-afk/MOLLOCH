"""The plugin's pictures from the renders of scene.py: assets.py DIR ../../res/gui [SCALE]      (DIR: dark.exr lit.exr mask.exr gtr.exr sel0..4.exr smoke.npy); also writes src/Places.h
panel.jpg: at rest, with everything that is written on it; lit.jpg: the same with everything alight; ground.png: where the bare wall is (in front of it the smoke drifts); smoke.jpg: its 96 pictures, 12 x 8;
smokelight.png: the light it stands in; sel0..4.png: the pickup switch. What turns or changes (figures, names of the patterns, display) is drawn by the plugin."""
import sys,os,math,re,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
D,OUT=sys.argv[1],sys.argv[2]; K=float(sys.argv[3]) if len(sys.argv)>3 else 2.; H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); import maps as Q; F=H_+'/fonts/'; W,H=round(1500*K),round(960*K); S=3 if K<1.5 else 2; k=S*K; os.makedirs(OUT,exist_ok=True)
load=lambda n:OpenEXR.File(f'{D}/{n}.exr').channels()['RGBA'].pixels.astype('f4')
src=open(H_+'/scene.py').read(); g_=lambda n:eval(re.search(r'\b'+n+r'=(\([^)]*\)|\[[^\]]*\]|-?[\d.]+)',src)[1]); KX=[100+146*i for i in range(8)]; KY=g_('KY'); STRIP=g_('STRIP'); GKN=g_('GKN'); MINI=g_('MINI'); FIELD,FX0,SZ,PZ,SKIRT,FZ,TZ=[g_(n) for n in('FIELD','FX0','SZ','PZ','SKIRT','FZ','TZ')]; LAMPY=(744,773,802,831,860); CAPH=.010+.86*.424+.028
T,DIST=math.radians(13),34.; ct,s_=math.cos(T),math.sin(T)
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
g0=U(750,(496-130)*.8,0.); G_=lambda x,y,z=0.:P(g0[0]-.8*((750/.8+100)/100)+.008*x,g0[1]+.8*4.96-.008*y,.8*z)      # the guitar's own points -> the panel
SANS='Barlow-SemiBold'; font=lambda s,n=SANS:ImageFont.truetype(F+n+'.ttf',max(4,int(round(s*k)))); new=lambda:Image.new('L',(W*S,H*S),0); down=lambda im:cv2.resize(np.asarray(im),(W,H),interpolation=cv2.INTER_AREA).astype('f4')/255
def put(im,x,y,t,s,sp=0,anchor='m',w=None):
    if not t: return 0
    d=ImageDraw.Draw(im); f=font(s); a=[d.textlength(q,font=f)+sp*k for q in t]; a[-1]-=sp*k; tot=sum(a)
    if w and tot>w*k: return put(im,x,y,t,s*w*k/tot,sp*w*k/tot,anchor)
    X=x*k-(tot/2 if anchor=='m' else tot if anchor=='r' else 0); b=f.getbbox('H'); oy=(b[1]+b[3])/2
    for q,v in zip(t,a): d.text((X,y*k-oy),q,font=f,fill=255); X+=v
    return tot/k
Gs=lambda a,s:cv2.GaussianBlur(a,(0,0),s) if s<12 else cv2.resize(cv2.GaussianBlur(cv2.resize(a,(max(1,a.shape[1]//4),max(1,a.shape[0]//4)),interpolation=cv2.INTER_AREA),(0,0),s/4),(a.shape[1],a.shape[0]),interpolation=cv2.INTER_LINEAR)
sh=lambda m,dy,dx:cv2.warpAffine(m,np.float32([[1,0,dx],[0,1,dy]]),(m.shape[1],m.shape[0]))
fib=Q.field((H,W),5*K,5*K,3,3).astype('f4'); wear=Q.field((H,W),2.2*K*3,2.2*K*3,8,3).astype('f4'); yy,xx=np.mgrid[0:H,0:W].astype('f4'); grain=cv2.GaussianBlur(np.random.default_rng(2).normal(size=(H,W)).astype('f4'),(0,0),.55*K)[...,None]; grain*=.0085/grain.std()
aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2); ux,uy=(xx+.5)/W-.5,(yy+.5)/H-.5; vig=1-.46*Q.st(.40,.95,np.sqrt(ux**2*1.1+uy**2*1.05)*1.35)[...,None]
def bloom(z): hot=Q.st(.80,.955,(z[...,:1]-z[...,2:])/np.maximum(z[...,:1],1e-4)); m=cv2.resize(np.minimum(np.maximum(z-.80,0),5.)*(hot*np.array([1.,.72,.5],'f4')+(1-hot)*.45),(max(1,int(W/(4*K))),max(1,int(H/(4*K)))),interpolation=cv2.INTER_AREA); b=sum(w*cv2.GaussianBlur(m,(0,0),q) for q,w in ((1.4,.16),(5,.14),(16,.12),(42,.08))); return cv2.resize(b.astype('f4'),(W,H),interpolation=cv2.INTER_CUBIC)
GT=None
def grade(z,G=None):      # the film: black and white, but embers and the guitar keep their colours; G = where the guitar is
    l=(z@np.array([.30,.59,.11],'f4'))[...,None]; e=((z[...,:1]-z[...,2:])/np.maximum(z[...,:1],1e-4)); keep=.42+.58*Q.st(.80,.955,e)+.38*Q.st(.0,.05,(z[...,1:2]-z[...,:1])/np.maximum(l,1e-4)); g=l*np.array([.985,1.,1.012],'f4'); G=GT if G is None and GT is not None and GT.shape[:2]==z.shape[:2] else G; WD=None if G is None else G*Q.st(.16,.34,(z[...,:1]-z[...,1:2])/np.maximum(z[...,1:2],1e-4))*(1-Q.st(.80,.955,e)); keep=keep if G is None else np.maximum(keep,G*(.72+.28*Q.st(.05,.45,l)+.02*WD)); o=g+(z-g)*keep
    if G is None: return o
    cr=G*Q.st(.004,.030,(z[...,:1]-z[...,1:2])/np.maximum(l,1e-4)); o=o*(1+cr*np.array([.028,-.006,-.020],'f4')); o[...,2:]+=WD*.17*np.maximum(o[...,1:2]-o[...,2:],0); o*=1+.42*WD*np.array([1.,1.07,1.],'f4'); return o      # the photo's cream and honey
show=lambda z,bl,v,G=None:aces(1.04*np.maximum((grade(z,G)+bl)*v,0)**1.10)
save=lambda im,n,q=91:Image.fromarray((np.clip(im,0,1)*255+.5).astype('u1')).save(OUT+'/'+n,**(dict(quality=q,subsampling=0) if n.endswith('jpg') else {}))
CREAM=np.array([.80,.765,.66],'f4')
# ---------------------------------------------------------------- what is written
print_,keyp,cap=new(),new(),new(); GROUPS=(('HAND',0,2,0),('GROOVE',3,4,0),('TREMOLO',5,7,0),('AMP',0,3,1),('DELAY',4,5,1),('HALL',6,7,1)); NAMES=('FRET','NOISE','VIBRATO','HUMAN','SWING','RATE','DEPTH','WAVE','DRIVE','BASS','MIDDLE','TREBLE','REPEATS','LEVEL','DECAY','LEVEL'); TIT=(662,805)
for t,a,b,row in GROUPS:
    x0,x1=KX[a]-50,KX[b]+50; m=(x0+x1)/2; w=put(print_,m,TIT[row],t,13.5,3.4)/2+13; d=ImageDraw.Draw(print_)
    if t=='TREMOLO': put(print_,x0+18,TIT[row],'SYNC',11.5,1.2,'l'); put(print_,x1-18,TIT[row],'MONO',11.5,1.2,'r'); x0+=62; x1-=66
    if t=='DELAY': x1-=40
    if t=='AMP': x0+=8      # (beside it stands TONE)
    [d.rectangle([p*k,(TIT[row]-.5)*k,q*k,(TIT[row]+.5)*k],fill=135) for p,q in ((x0,m-w),(m+w,x1)) if q-p>4]
for i,t in enumerate(NAMES): x,y=U(KX[i%8],KY[i//8],PZ); a,b=P(x,y,PZ+CAPH); put(cap,a,b,t,12.6,.35,'m',47)
for (x,y),t in zip(GKN,('VOLUME','TONE','MUTE')): a,b=G_(x,y,.096+.386); put(cap,a,b,t,10.6,.3,'m',33)
LOW=('OPEN','MUTE','NECK','BRIDGE','DEAD','SLIDE','RING','STOP','DOWN','UP','KNOCK','SCRATCH'); KEYS=('C0','C#0','D0','D#0','E0','F0','F#0','G0','G#0','A0','A#0','B0')
for i in range(12): x,_=U(FX0+FIELD*(i+.5),sum(STRIP)/2,SZ); y=U(0,sum(STRIP)/2,SZ)[1]; a,b=P(x,y,SZ+.02); put(keyp,a,b-6.0,LOW[i],15.5,1.1,'m',92); put(keyp,a,b+10.6,KEYS[i],11,.7)
for y,t in zip(LAMPY,('DOUBLE','SOLO','MPE','SPREAD','LOW KEYS')): put(print_,1281,y,t,15.,1.2,'l')
FAD=eval(re.search(r'\bFAD=(\([^)]*\))',src)[1]); put(print_,FAD[0]+.5,FAD[1]-19,'TONE',11.5,.9); HOLD=(1386,860); put(print_,HOLD[0]+19,HOLD[1],'HOLD',15.,1.2,'l')
tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA').split()[3]; w=int(190*k); tag=tag.resize((w,int(tag.height*w/tag.width)),Image.LANCZOS); print_.paste(tag,(int(1346*k-w/2),int(908*k-tag.height/2)))
print_,keyp,cap=down(print_),down(keyp),down(cap)
GT=np.clip(load('gtr')[...,3:],0,1) if os.path.exists(D+'/gtr.exr') else None; INK=np.zeros((H,W,3),'f4')+np.array([.0115,.0100,.0080],'f4'); iy,ix=np.mgrid[0:H,0:W]; INK[(np.abs(ix/K-296)<34)&(np.abs(iy/K-383)<14)]=(.190,.112,.022)      # VOLUME is written in gold
def write(z,lit):
    lum=Gs(z.max(-1),14*K); L=(.34+.9*lum/(lum+.20))[...,None]; e=np.clip(sh(print_,-1.0*K,-.8*K)-print_,0,1)[...,None]; z=z*(1-.6*e); m=(print_*np.clip(1-.62*np.clip(wear-1.05,0,1)+.05*fib,0,1))[...,None]; z=z*(1-m)+m*CREAM*(1+.08*fib[...,None])*L*.80      # printed, rubbed off here and there
    m=cap[...,None]; z=z*(1-.96*m)+m*np.minimum(np.where(INK[...,:1]>.1,z*np.array([.22,.13,.028],'f4'),z*np.array([.10,.085,.07],'f4')),INK*np.where(INK[...,:1]>.1,1.,1.8)); e=np.clip(sh(cap,.9*K,.7*K)-cap,0,1)[...,None]; z=z*(1+.22*e); e=np.clip(sh(cap,-.6*K,-.5*K)-cap,0,1)[...,None]; z=z*(1-.20*e)      # engraved, filled with black
    m=(keyp*np.clip(1-.45*np.clip(wear-1.2,0,1),0,1))[...,None]; ink=np.array([.030,.0045,.0008],'f4') if lit else CREAM*.62*(1+.06*fib[...,None]); return z*(1-.96*m)+ink*.96*m
# ---------------------------------------------------------------- the smoke in its light: the blind cuts it into sheets, the eyes warm it
SX0,SY0,SW,SH=440,0,1060,582; smoke=np.load(D+'/smoke.npy') if os.path.exists(D+'/smoke.npy') else np.zeros((96,291,530),'f4'); GO=Q.gobo(24,False); EY=((1080.,109.),(1287.,109.))
def light(yy,xx):
    X,Y=(xx-750)/100+.55,(480-yy)/100+.75; g=cv2.remap(cv2.GaussianBlur(GO,(0,0),2.2),((X-Q.RX[0])*24).astype('f4'),((Q.RY[1]-Y)*24).astype('f4'),cv2.INTER_LINEAR); n=sum(np.exp(-(np.hypot(xx-a,yy-b)/115)**1.4) for a,b in EY); f=1-.65*Q.st(430,582,yy); return ((.05+.85*g)[...,None]*np.array([.95,.99,1.])+(.75*n)[...,None]*np.array([1.,.20,.030]))*f[...,None]
def behind(i=0):
    z=np.zeros((H,W,3),'f4'); a,b=slice(round(SY0*K),round((SY0+SH)*K)),slice(round(SX0*K),W); d=cv2.resize(smoke[i],(b.stop-b.start,a.stop-a.start),interpolation=cv2.INTER_CUBIC); z[a,b]=np.clip(d,0,1.2)[...,None]*light(yy[a,b]/K,xx[a,b]/K); return z*.34
def onemore(z):      # HOLD came later than the scene: its lamp is the one of LOW KEYS once more, on the same leather
    r=15; a=[slice(round((v-r)*K),round((v+r)*K)) for v in (860,1262,HOLD[1],HOLD[0])]; y,x=np.mgrid[-1:1:(a[0].stop-a[0].start)*1j,-1:1:(a[1].stop-a[1].start)*1j]; m=(1-Q.st(.62,.98,np.hypot(x,y)))[...,None].astype('f4'); z=z.copy(); z[a[2],a[3]]=z[a[2],a[3]]*(1-m)+z[a[0],a[1]]*m; return z
FDX,FDY,FDW,FDH=0,806,70,136      # the fader came later as well, rendered on its own: scene.py DIR 200 192 dark|lit|cap|caplit 0 806 70 136 _f, with the same light
def fader(z,n):
    a=load(n+'_f')[...,:3]; h,w=a.shape[:2]; y,x=round(FDY*K),round(FDX*K); Y,X=np.mgrid[0:h,0:w]; m=np.clip(np.minimum(np.minimum(Y,h-1-Y)/(5*K),(46.5*K-X)/(2*K)),0,1)[...,None]; m=m*m*(3-2*m); z=z.copy(); z[y:y+h,x:x+w]=z[y:y+h,x:x+w]*(1-m)+a*m; return z
def picture(n,lit): z=write(fader(onemore(load(n)[...,:3]),n),lit); return z,bloom(z)
if __name__=='__main__':
    z,bl=picture('dark',False); g=np.clip(1-load('mask')[...,3:],0,1); bare=show(z,bl,vig)+grain; save(bare,'panel.jpg'); save(g[:round(SH*K),:,0],'ground.png')
    l,b2=picture('lit',True); save(show(l,b2,vig)+grain,'lit.jpg')
    b=(slice(round(FDY*K),round((FDY+FDH)*K)),slice(round(FDX*K),round((FDX+FDW)*K)))      # the cap of the fader: left at rest, right with the embers under it; its own shadow is drawn by the plugin
    cp=[]
    for n_ in ('cap','caplit'): q=load(n_+'_f'); al=q[...,3:]; c=show(q[...,:3]/np.maximum(al,1e-3),0*q[...,:3],vig[b])+grain[b]; cp.append(np.dstack([np.clip(c,0,1),al]))
    i=np.argwhere(cp[0][...,3]>.004); (y0,x0),(y1,x1)=i.min(0)-1,i.max(0)+2; save(np.concatenate([c[y0:y1,x0:x1] for c in cp],1),'fader.png'); FC=(FDX+x0/K,FDY+y0/K,(x1-x0)/K,(y1-y0)/K); n=len(smoke); at=np.zeros((8*291,12*530),'f4')
    for i in range(n): at[(i//12)*291:(i//12)*291+291,(i%12)*530:(i%12)*530+530]=smoke[i]
    save(np.clip(at/1.1,0,1)**.75,'smoke.jpg',80); yy_,xx_=np.mgrid[0:146,0:265].astype('f4'); Y,X=yy_*4+2,xx_*4+2+SX0; c=grade(light(Y,X).astype('f4'))*(1-.46*Q.st(.40,.95,np.sqrt((X/1500-.5)**2*1.1+(Y/960-.5)**2*1.05)*1.35)[...,None]); save(np.clip(c,0,1)**.5,'smokelight.png')      # (already graded and darker towards the edges, the plugin only lays it over the wall)
    SEL=(302,442,92,84); b=tuple(slice(round(u*K),round((u+v)*K)) for u,v in ((SEL[1],SEL[3]),(SEL[0],SEL[2])))
    for i in range(5):
        q=load('sel%d'%i)[...,:3]; q=q[:b[0].stop-b[0].start,:b[1].stop-b[1].start]; c=show(q,bl[b],vig[b],None if GT is None else GT[b])+grain[b]; h,w=c.shape[:2]; y,x=np.mgrid[0:h,0:w]; e=np.minimum(np.minimum(x,w-1-x),np.minimum(y,h-1-y))/(7*K); save(np.dstack([c,np.clip(e,0,1)]),'sel%d.png'%i)
    # ------------------------------------------------------------ where things are, for the plugin
    f2=lambda v:'%.1ff'%v; row=lambda L:'{ '+', '.join('{ %s, %s }'%(f2(a),f2(b)) for a,b in L)+' }'; fields=[P(U(FX0+FIELD*(i+.5),sum(STRIP)/2,SZ)[0],U(0,sum(STRIP)/2,SZ)[1],SZ) for i in range(12)]
    open(H_+'/../../src/Places.h','w').write('''/* Where things are on the panel: written by tools/design/assets.py from the scene, do not edit */
#pragma once
namespace places {
struct At { float x, y; };
constexpr At KNOB[16] = %s;      /* the middle of the ring */
constexpr At SKIRT[16] = %s;      /* the middle of the skirt: around it the pointer turns */
constexpr At GKNOB[3] = %s, GCAP[3] = %s;      /* on the guitar: the skirt, the cap */
constexpr At BLOCK[12] = %s; constexpr At FRAME[5] = %s; constexpr At MINI[2] = %s; constexpr float STEP0 = %s, STEPX = 21, STEPY = %s;
constexpr float FADX = %s, FADTOP = %s, FADLOW = %s, FCAPX = %s, FCAPY = %s, FCAPW = %s, FCAPH = %s;      /* the fader: where its coil stands; its cap in the middle of the way */
}
'''%(row([(KX[i%8],KY[i//8]) for i in range(16)]),row([P(*U(KX[i%8],KY[i//8],PZ),PZ+.14) for i in range(16)]),row([G_(x,y,.105) for x,y in GKN]),row([G_(x,y,.096+.386) for x,y in GKN]),row(fields),row([(791+119*i,499) for i in range(5)]),row(MINI),f2(806),f2(449),f2(FAD[0]),f2(FAD[1]),f2(FAD[2]),*['%.2ff'%v for v in FC]))
    print({n:os.path.getsize(OUT+'/'+n)//1000 for n in sorted(os.listdir(OUT))})

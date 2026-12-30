"""The panel: a grey guitar on the floor of a cheap room, at night. Light comes through a blind and a wet window; a name of steel on the wall, its two O are valves that glow; a strip of film; below it twelve keys of bakelite and the front of the amp, a sheet of black shrink paint with the knobs.
   python3 scene.py OUTDIR PERCENT SAMPLES WHAT [x y w h [suffix]]      WHAT: mask (alpha 0 where the bare wall is), gtr (alpha 1 only where the guitar is: it alone keeps its colours), dark (at rest), lit (everything alight), dry (dark, without the light from the window), sel0..sel4 (dark, the pickup switch neck .. bridge), cap, caplit (only the cap of the fader, in the middle of its way)
   1 unit = 100 panel units, camera high above, tilted a little. The guitar has a drawing of its own: model points, 100 = 1 unit of its own, 1 point = .8 panel units (G)."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
from mathutils import Vector
from scipy.interpolate import splprep,splev
from scipy.ndimage import distance_transform_edt,gaussian_filter,map_coordinates
out,pct,spp,what=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; os.makedirs(out,exist_ok=True); CAP_ONLY=what.startswith('cap'); EM=1. if 'lit' in what else 0.; DRY=what=='dry'; SEL=int(what[3:]) if what.startswith('sel') else 4; fine=pct>70; rnd=random.Random(4); R_=np.random.default_rng(4)
lin=lambda h:tuple((lambda c:c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4)(int(h[i:i+2],16)/255) for i in(0,2,4))
# ---------------------------------------------------------------- places, also read by assets.py and the plugin (src/Places.h)
KX=[100+146*i for i in range(8)]; KY=(728,878); SKIRT=.375; CAP=.300; COIL=.462; PZ=.36; SZ=.46
STRIP=(586,640); FIELD=122.4; FX0=15.6; TOP=(12,648,1488,952)
FILM=(438,560); FRAMES=[(791+119*i,499) for i in range(5)]; FRW=(104,70); FZ=-.66; STEPS=[806+21*i for i in range(32)]; STY=449; MENUS=((1407,480),(1407,518)); MEW=(132,29)
DISP=(1346,698,212,42); LAMPS=[(1262,y) for y in (744,773,802,831,860)]; MINI=[(785,662),(1167,662)]
FAD=(30,833,911)      # the tone of the drive: a straight coil, x, from y to y
GKN=[(473,627),(410,729),(337,804)]
WZ=-1.60; TZ=-1.10; NAME=(944,34,538,150); EYES=[]
EMB=(1.,.165,.018); EMBH=(1.,.36,.080); EMBD=(.030,.0060,.0022)      # the one colour: embers, their heart, embers gone out
# ---------------------------------------------------------------- materials
def chrome(name,ro=(.04,.16),worn=.35,scr=.05,base=(.62,.63,.645)):      # plated, thin in places, pitted, touched by many hands
    m=M(name); n=m.noise(2.6,det=9,ro=.7); w=m.rng(n,.44,.74,0,worn); sc=m.noise(30,(1,7,1),det=5,ro=.7); s2=m.noise(21,(8,1,1),det=5,ro=.7); nr=m.bump(m.op('ADD',sc,s2),scr,.003); c=m.mix(w,base,(.40,.395,.38)); c=m.mix(m.rng(m.noise(13,det=7,ro=.72),.62,.78,0,.55),c,(.085,.075,.062)); m.set(Base_Color=c,Metallic=1.,Roughness=m.op('ADD',m.rng(m.noise(6,det=8,ro=.68),.3,.72,*ro),m.op('MULTIPLY',w,.18)),Normal=nr); return m
CHROME=chrome('chrome'); CHROMEW=chrome('chromeworn',(.045,.17),.50,.07); POLISH=chrome('chromepolished',(.015,.07),.12,.03,(.43,.435,.45)); NICKEL=chrome('nickel',(.20,.34),.25,.05,(.74,.73,.71)); DCHROME=M('chromedeep'); DCHROME.set(Base_Color=(.030,.029,.028),Metallic=1.,Roughness=.45)
STEEL=M('steel'); STEEL.set(Base_Color=(.56,.555,.54),Metallic=1.,Roughness=STEEL.rng(STEEL.noise(9,det=6),.3,.7,.14,.34)); BLK=M('black'); BLK.set(Base_Color=(.0045,.0045,.0050),Roughness=.45); VOID=M('void'); VOID.set(Base_Color=(.0012,.0012,.0013),Roughness=.8)
POLE=M('pole'); POLE.set(Base_Color=POLE.mix(POLE.rng(POLE.noise(40,(1,8,1),det=4),.35,.7),(.42,.42,.425),(.66,.66,.67)),Metallic=1.,Roughness=POLE.rng(POLE.noise(30,(9,1,1),det=4),.3,.7,.12,.28),Normal=POLE.bump(POLE.noise(60,(1,14,1),det=3),.16,.004))
def plastic(name,c,c2,ro=(.20,.36),coat=.35,sss=.10,k=.5,sc=3.):
    m=M(name); n=m.noise(sc,det=7,ro=.62); m.set(Base_Color=m.mix(m.rng(n,.38,.72,0,k),c,c2),Roughness=m.rng(m.noise(8,det=7),.3,.7,*ro),Subsurface_Weight=sss,Subsurface_Radius=(.05,.035,.02),Coat_Weight=coat,Coat_Roughness=.10,Normal=m.bump(m.noise(90,det=3),.035,.003)); return m
WHITE=plastic('guard',lin('ebe5c9'),lin('e1d9b7'),(.10,.20),.7,.04); COVER=plastic('cover',lin('efebe1'),lin('e4ded0'),(.14,.28),.5,.14); COVERD=plastic('coverrim',lin('cfcaba'),lin('b8b19d'),(.22,.36),.4,.12); TIP=plastic('tip',lin('efebe2'),lin('e2ddd0'),(.12,.22),.6,.14); IVORY=plastic('ivory',lin('d9d2bb'),lin('c2b795'),(.18,.30),.5,.12)
def knobwhite(name,x,y,q):      # white, grey where the fingers don't reach
    m=M(name); g=m.n('TexCoord').outputs['Object']; f=m.n('VectorMath',operation='MULTIPLY'); f.inputs[1].default_value=(1,1,0); m.L(g,f.inputs[0]); r=m.n('VectorMath',operation='LENGTH'); m.L(f.outputs[0],r.inputs[0]); d=m.rng(r.outputs['Value'],0,1.02); e=m.ramp(d,[(0,(.05,)*3),(.62,(.10,)*3),(.70,(.55,)*3),(.755,(1,)*3),(.80,(.5,)*3),(.88,(.12,)*3),(1,(.5,)*3)]); mv=m.n('VectorMath',operation='ADD'); mv.inputs[1].default_value=(x*7.1,y*3.3,q*9); m.L(g,mv.inputs[0]); n=m.noise(3.4,det=8,ro=.66,vec=mv.outputs[0]); w=m.op('MULTIPLY',e,m.rng(n,.42,.70,0,.70)); m.set(Base_Color=m.mix(w,m.mix(m.rng(n,.3,.7),lin('ebe4d2'),lin('e0d6bd')),lin('857b66')),Roughness=m.rng(n,.3,.7,.18,.38),Subsurface_Weight=.12,Subsurface_Radius=(.05,.035,.02),Coat_Weight=.3,Coat_Roughness=.12,Normal=m.bump(m.noise(26,(1,8,1),det=5,vec=mv.outputs[0]),.05,.004)); return m
LACK=M('lack'); fl=LACK.n('TexVoronoi',feature='F1'); fl.inputs['Scale'].default_value=95.; LACK.L(LACK.n('TexCoord').outputs['Object'],fl.inputs['Vector']); fs=LACK.n('SeparateColor'); LACK.L(fl.outputs['Color'],fs.inputs[0]); fk=LACK.rng(fs.outputs[0],.0,1.,.72,1.30)      # charcoal frost: dark grey, a breath of green, fine flakes under clear lacquer
LACK.set(Base_Color=LACK.mix(fk,(.0,.0,.0),LACK.mix(LACK.rng(LACK.noise(1.1,det=4),.35,.65),(.120,.143,.147),(.138,.164,.168))),Metallic=.72,Roughness=LACK.rng(fs.outputs[1],0,1,.34,.60),Coat_Weight=1.,Coat_Roughness=LACK.rng(LACK.noise(1.6,det=9,ro=.68),.36,.74,.010,.060),Specular_IOR_Level=.3); LACK.L(LACK.bump(LACK.noise(55,(1,1,1),det=2),.012,.004),LACK.b.inputs['Coat Normal'])
STRG=M('string'); STRG.set(Base_Color=(.60,.60,.60),Metallic=1.,Roughness=.20)
def winding(name,col,pitch,ro=.22):      # wire round wire
    m=M(name); w=m.op('SINE',m.op('ADD',m.op('MULTIPLY',m.at('gx'),2*pi/pitch),m.at('gy'))); m.set(Base_Color=m.mix(m.rng(w,-1.,-.1),tuple(v*.30 for v in col),m.mix(m.rng(m.noise(5,det=6),.45,.75,0,.6),col,tuple(v*.55 for v in col))),Metallic=1.,Roughness=ro,Normal=m.bump(w,.9,.012)); return m
WOUND=winding('wound',(.60,.59,.57),.022)
GEM=M('gem'); gi=GEM.noise(9,det=4,ro=.6); GEM.set(Base_Color=GEM.mix(GEM.rng(gi,.35,.7),EMBD,(.075,.017,.006)),Roughness=.05,Coat_Weight=1.,Coat_Roughness=.02,Emission_Color=GEM.mix(GEM.rng(gi,.3,.7),EMB,EMBH),Emission_Strength=GEM.op('MULTIPLY',EM,GEM.op('MULTIPLY',GEM.at('co'),GEM.rng(gi,.3,.7,1.3,2.6))))
# ---------------------------------------------------------------- shapes
def spl(P,n=700,closed=True): P=np.array(P,float); P=np.vstack([P,P[:1]]) if closed else P; t,_=splprep(P.T,s=0,per=closed,k=min(3,len(P)-1)); return np.array(splev(np.linspace(0,1,n,endpoint=not closed),t)).T
def tube(P,r,m,name='tube',closed=False,n=12,par=None,**at):
    P=np.asarray(P,'f8'); D=(np.roll(P,-1,0)-np.roll(P,1,0)) if closed else np.gradient(P,axis=0); D/=np.linalg.norm(D,axis=1)[:,None]+1e-9; N=np.zeros_like(P); v=np.array([.01,.02,1.])
    for i in range(len(P)): v=v-D[i]*v.dot(D[i]); v/=np.linalg.norm(v)+1e-9; N[i]=v
    B=np.cross(D,N); a=np.linspace(0,2*pi,n,endpoint=False); r=np.broadcast_to(np.asarray(r,'f8'),len(P)); V=P[:,None]+r[:,None,None]*(N[:,None]*np.cos(a)[None,:,None]+B[:,None]*np.sin(a)[None,:,None]); l=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))])
    if closed: V=np.concatenate([V,V[:1]]); l=np.append(l,l[-1]+np.linalg.norm(P[0]-P[-1]))
    return grid(V,m,name,True,par=par,gx=np.repeat(l[:,None],n,1),gy=np.repeat(a[None],len(l),0),**at)
def turn(prof,m,x=0,y=0,z=0,n=64,par=None,rot=(0,0,0),flute=None,name='turned',sharp=35): return link(lathe([(max(a,.0004),b) for a,b in prof],m.m if isinstance(m,M) else m,n,None,sharp,flute),name,None,(x,y,z),rot,par=par)
def bar(x,y,z,w,d,h,m,bev=.01,rot=(0,0,0),par=None): return box(x,y,z,w,d,h,m.m if isinstance(m,M) else m,bev,rot,par)
def phillips(x,y,z,r,m,par=None,rot=None,h=.42):      # a pan head with a cross in it
    a=np.linspace(.12,1.42,10); turn([(r,0),(r,.12*r)]+[(r*math.cos(q)**.8,.12*r+h*r*math.sin(q)) for q in a],m,x,y,z,40,par); q=rnd.uniform(0,pi/2) if rot is None else rot
    for k in (0,1): bar(x,y,z+(.10+h)*r*.98,r*1.06,r*.21,r*.10,DCHROME,.0,(0,0,q+k*pi/2),par)
    turn([(r*.19,0),(r*.10,.004)],VOID,x,y,z+(.10+h)*r*1.04,16,par)
def stone(x,y,z,r,par=None,seat=CHROME,co=1.):
    if seat: turn([(r*1.42,-.02),(r*1.42,.010),(r*1.30,.024),(r*1.10,.026),(r*1.02,.006)],seat,x,y,z,28,par)
    a=np.linspace(0,pi/2*.98,7); t=np.linspace(0,2*pi,20,endpoint=False); V=np.stack([np.stack([r*math.cos(q)*np.cos(t),r*math.cos(q)*np.sin(t),np.full(20,r*.62*math.sin(q))],-1) for q in a]); o=grid(V,GEM,'gem',True,par=par,co=np.repeat((.45+.75*np.sin(a))[:,None]*co,20,1)); o.location=(x,y,z+.006); return o
# ---------------------------------------------------------------- the guitar, in its own drawing
g0=U(750,(496-130)*.8,0.); GU=bpy.data.objects.new('G',None); s.collection.objects.link(GU); GU.scale=(.8,)*3; GU.location=(g0[0]-.8*((750/.8+100)/100),g0[1]+.8*4.96,0)      # model point x,y,z: world = GU.location + .8 * (x/100, -y/100, z)
p2=lambda x,y,z=0.:(x/100,-y/100,z)
def height(poly,fn,m,step=2.,name='h',**k):      # a field of heights over a smooth outline; the outer row is pulled onto the outline
    x0,y0=poly.min(0)-8; x1,y1=poly.max(0)+8; q=3 if fine else 2; w,h=int((x1-x0)*q),int((y1-y0)*q); im=np.zeros((h,w),'u1'); cv2.fillPoly(im,[np.round((poly-(x0,y0))*q*16).astype('i4')],1,cv2.LINE_8,4); d=(distance_transform_edt(im)-distance_transform_edt(1-im))/q; d=gaussian_filter(d.astype('f4'),1.2*q); gy,gx=np.gradient(d*q)
    X,Y=np.meshgrid(np.arange(x0,x1,step),np.arange(y0,y1,step)); at=lambda a:map_coordinates(a,[(Y-y0)*q-.5,(X-x0)*q-.5],order=1,mode='nearest'); D,GX,GY=at(d),at(gx),at(gy); n=np.hypot(GX,GY)+1e-6; e=np.where(D<step*.55,-D,0)[...]; keep=D>-step*1.0; X=X+GX/n*e; Y=Y+GY/n*e; D=np.where(D<step*.55,0,D); Z=fn(D,X,Y); return grid(np.stack([X/100,-Y/100,Z],-1)[::-1],m,name,keep=keep[::-1],par=GU,**k)
def sheet(poly,z0,z1,m,bev=.02,off=0.,name='sheet',seg=4):
    P=np.array([p2(*q)[:2] for q in poly]); a=np.sum(P[:,0]*np.roll(P[:,1],-1)-np.roll(P[:,0],-1)*P[:,1]); P=P if a>0 else P[::-1]
    if off: D=np.roll(P,-1,0)-np.roll(P,1,0); D/=np.linalg.norm(D,axis=1)[:,None]+1e-9; P=P+np.stack([D[:,1],-D[:,0]],1)*off/100
    o=flat([P],z1-z0,bev,m,name,GU,seg); o.location=(0,0,(z0+z1)/2); return o
def mixed(segs,n=80):
    o=[]
    for q in segs: a=np.array(q,float) if len(q)==2 else spl(q,n,False); o.append(a if not o else a[1:])
    return np.vstack(o)[:-1]
body=spl([(27,560),(30,430),(50,305),(95,195),(165,105),(238,54),(310,39),(390,56),(470,96),(560,142),(650,182),(740,207),(820,211),(900,196),(980,167),(1060,149),(1130,151),(1192,168),(1240,196),(1256,226),(1236,248),(1170,256),(1105,282),(1050,330),(1016,392),(1002,470),(985,560),(930,622),(912,690),(935,745),(980,781),(1030,804),(1060,836),(1040,868),(980,884),(900,874),(800,852),(700,845),(600,857),(500,880),(400,896),(300,892),(200,864),(110,803),(56,725),(33,645)],1600)
la,lb=np.array((410.,66.)),np.array((46.,500.)); dv=(lb-la)/np.linalg.norm(lb-la); nv=np.array((dv[1],-dv[0])); nv=nv if nv@(-la)>0 else -nv; JA=math.atan2(640-778,292-163); JC,JS=math.cos(JA),math.sin(JA); JX,JY=231.,706.
def fbody(D,X,Y): r=36.; t=np.clip(D,0,r); z=np.sqrt(np.maximum(0,r*r-(r-t)**2))-r; sd=(X-la[0])*nv[0]+(Y-la[1])*nv[1]; w=9.; sp=w*np.logaddexp(0,(sd-4)/w); u=(X-JX)*JC+(Y-JY)*JS; v=-(X-JX)*JS+(Y-JY)*JC; return np.where(((u+2)/84)**2+(v/33)**2<1,-1.15,(z-.34*sp)/100)
height(body,fbody,LACK,1.6 if fine else 2.6,'body')
b2=np.vstack([body,body[:1]])/100; zz=np.linspace(-1.25,-.36,6); grid(np.stack([np.stack([b2[:,0],-b2[:,1],np.full(len(b2),z)],-1) for z in zz])[:,::-1],LACK,'side',par=GU)
# ---- the pickguard: white, black, white
gp=mixed([[(403,374),(404,335),(430,302),(470,282),(520,277),(570,285),(630,313),(690,346),(750,366),(820,375),(900,373),(962,366)],[(966,366),(985,369),(997,381),(997,397),(990,412)],[(990,412),(975,437),(960,470)],[(960,470),(930,560),(905,588)],[(905,588),(882,622),(874,665),(881,710),(906,755),(950,790),(1000,816),(1019,825)],[(1019,825),(1027,835),(1021,848),(1004,853)],[(1004,853),(965,853),(920,843),(860,829),(780,793),(700,772),(620,773),(540,791),(460,821),(380,850),(320,862)],[(320,862),(285,859),(264,841),(260,820),(270,800)],[(270,800),(300,772),(335,740),(366,698),(383,650),(388,600),(388,574)],[(388,574),(431,574)],[(431,574),(440,374)]])
sheet(gp,-.01,.026,WHITE,.006,5.2); sheet(gp,.026,.052,BLK,.003,3.0); sheet(gp,.052,.092,WHITE,.017,0.,seg=6); GZ=.092
SCREWS=((425,338),(568,302),(701,357),(975,390),(873,602),(829,803),(989,833),(575,766),(437,815),(285,832),(403,590))
for x,y in SCREWS: turn([(.098,.0004),(.082,.0008)],BLK,*p2(x,y,GZ)[:2],GZ,40,GU); phillips(*p2(x,y,GZ-.012),.078,CHROME,GU)
# ---- pickups
def stadium(x0,y0,x1,y1,r,n=40):
    a=math.atan2(y1-y0,x1-x0); return np.array([(px+r*math.cos(c+t),py+r*math.sin(c+t)) for c,(px,py) in ((a-pi/2,(x1,y1)),(a+pi/2,(x0,y0))) for t in np.linspace(0,pi,n)])
PK=[((528,411),(490,551)),((668,421),(657,563)),((831,432),(820,575))]
for (tx,ty),(bx,by) in PK:
    q=stadium(tx,ty,bx,by,24); sheet(q,GZ-.004,GZ+.003,VOID,.001,1.8); sheet(q,GZ-.03,GZ+.135,COVERD,.03,.2,seg=6); sheet(q,GZ+.0,GZ+.185,COVER,.050,-.7,seg=8)
    for k in range(6):
        f=k/5; x=tx+(bx-tx)*f; y=ty+(by-ty)*f; h=GZ+.185+(.022,.030,.062,.068,.030,.024)[k]; a,b,_=p2(x,y); turn([(.090,0),(.083,.0006)],VOID,a,b,GZ+.1853,36,GU); turn([(.078,GZ+.1),(.078,h-.022),(.070,h-.008),(.052,h),(.046,h-.004),(.030,h-.003),(.024,h+.002),(.004,h+.003)],POLE,a,b,0,44,GU,(0,0,rnd.uniform(0,6)))
    ux,uy=tx-bx,ty-by; l=math.hypot(ux,uy); ux/=l; uy/=l
    for x,y in ((tx+ux*34,ty+uy*34),(bx-ux*34,by-uy*34)): phillips(*p2(x,y,GZ-.006),.074,CHROMEW,GU)
# ---- knobs and the switch
def gknob(x,y,z,R,m,par,flutes=66,cap=.735,hh=1.,sk=.80):      # R = the skirt
    f=lambda u,h:(.020*R*(.5+.5*math.cos(2*pi*u*flutes))**.7 if .17*hh<h-z0<.40*hh else 0); z0=0.; pr=[(R*1.0,0),(R*1.02,.030*hh),(R*.99,.048*hh),(R*sk,.132*hh),(R*(sk-.035),.150*hh),(R*(sk-.045),.172*hh),(R*(cap-.015),.385*hh),(R*(cap-.045),.412*hh),(R*(cap-.11),.424*hh),(R*.40,.420*hh),(R*.02,.419*hh)]
    k=[]; [k.extend([(a[0]+(b[0]-a[0])*t/q,a[1]+(b[1]-a[1])*t/q) for t in range(q)]) for a,b in zip(pr,pr[1:]) for q in ((6 if .16*hh<a[1]<.38*hh else 1),)]; k.append(pr[-1]); return turn(k,m,x,y,z,flutes*(8 if fine else 4),par,(0,0,rnd.uniform(0,3)),f,'knob',30)
ONG=[]
for i,(x,y) in enumerate(GKN): a,b,_=p2(x,y); turn([(.425,.0004),(.395,.001)],VOID,a,b,GZ,64,GU); ONG.append(gknob(a,b,GZ+.004,.390,knobwhite('kg%d'%i,x/100.,y/100.,(.25,.55,.4)[i]),GU,60,.615,.92,.665))
sheet(stadium(506,764,544,732,2.3),GZ-.004,GZ+.0014,VOID,.0004)
for x,y in ((573,708),(481,781)): phillips(*p2(x,y,GZ-.006),.074,CHROMEW,GU)
q=SEL/4; tl=math.radians(16-32*q); a,b,_=p2(543-37*q,733+31*q); d=Vector((math.cos(math.radians(40)),math.sin(math.radians(40)),0))*math.sin(tl)+Vector((0,0,math.cos(tl))); e=d.to_track_quat('Z','Y').to_euler(); turn([(.030,-.05),(.030,.13)],STEEL,a,b,GZ,8,GU,e); turn([(.05,.115),(.098,.135),(.108,.19),(.108,.235),(.104,.245),(.105,.255),(.086,.50),(.072,.585),(.045,.620),(.01,.63)],TIP,a,b,GZ,56,GU,e)
# ---- the bridge: plate, six screws, bent saddles, springs, the bent-up end
bp=np.array([(322,368),(427,368),(435,371),(438,380),(430,564),(427,571),(420,574),(389,574),(386,577),(385,590),(380,594),(322,592),(317,587),(318,373)]); sheet(bp,0,.115,POLISH,.016,0,'plate',6); BR=.115; a,b,_=p2(350,565); turn([(.118,.0004),(.106,.003),(.092,-.004),(.090,-.10),(.01,-.10)],DCHROME,a,b,BR+.0008,40,GU); turn([(.090,0),(.01,.0005)],VOID,a,b,BR+.0012,40,GU)
sy=[400,428,456,485,513,541]
for i in range(6): phillips(*p2(427.5-.02*i,387+33.6*i,BR+.012),.088,CHROME,GU,h=.62)
for k,y in enumerate(sy):
    dx=-(y-400)*.040+(1.5,.5,2.5,-.5,1,2)[k]; tw=math.radians(rnd.uniform(-1.6,1.6)); S_=bpy.data.objects.new('saddle',None); s.collection.objects.link(S_); S_.parent=GU; S_.location=p2(378+dx,y,BR); S_.rotation_euler=(0,0,tw); W=.131
    # the bent sheet, seen along the string: down at the back, flat, up into the lip in front
    prof=[(-.245,.015),(-.262,.060),(-.262,.105),(-.245,.140),(-.215,.158),(-.175,.160),(-.15,.150),(.10,.150),(.150,.152),(.172,.166),(.186,.200),(.205,.228),(.235,.238),(.262,.226),(.276,.195),(.278,.08)]; P=spl(prof,46,False); ys=np.concatenate([[-W],np.linspace(-W+.012,W-.012,24),[W]]); V=np.stack([np.stack([P[:,0],np.full(len(P),v),P[:,1]-(.012 if abs(v)==W else 0)],-1) for v in ys]); hole=((np.abs(V[...,1])<.046)&(V[...,0]>-.055)&(V[...,0]<.120)&(V[...,2]>.1)); o=grid(V,NICKEL,'saddle',keep=~hole,par=S_)
    for sg in (-1,1): grid(np.stack([np.stack([P[:,0],np.full(len(P),sg*(W-.002)),z],-1) for z in (P[:,1]-.012,np.zeros(len(P)))])[::sg],NICKEL,'cheek',par=S_)
    bar(.03,0,.012,.30,.20,.02,DCHROME,.002,par=S_); bar(-.02,0,.020,.20,.085,.012,VOID,.002,par=S_)
    for sg in (-1,1): turn([(.052,-.05),(.052,.022),(.043,.034),(.030,.035),(.027,.012),(.004,.010)],CHROME,.232,sg*.078,.222,28,S_); turn([(.0275,0),(.002,.0006)],VOID,.232,sg*.078,.2355,6,S_)
    x0,x1=-.565-(dx/100),-.255; n=7.5; t=np.linspace(0,1,int(n*20)); rr=.064; tube(np.stack([x0+(x1-x0)*t,rr*np.cos(2*pi*n*t),.098+rr*np.sin(2*pi*n*t)],-1),.0115,CHROME,'spring',n=8,par=S_); tube(np.array([[x0-.03,0,.098],[x1+.42,0,.098]]),.026,winding('thread%d'%k,(.55,.55,.56),.020,.26),'screw',n=16,par=S_)
P=np.array([[-.055,-.02],[-.055,.150],[-.050,.172],[-.030,.182],[-.008,.176],[.004,.155],[.006,.0]]); ys=np.linspace(368.5,560,30); grid(np.stack([np.stack([3.24+P[:,0],np.full(len(P),-v/100),BR-.02+P[:,1]],-1) for v in ys]),CHROME,'end',par=GU)
for v in (368.5,560): grid(np.stack([np.stack([3.24+P[:,0]*k,np.full(len(P),-v/100),BR-.02+P[:,1]*k],-1) for k in (1.,.02)])[::(1 if v<400 else -1)],CHROME,'endcap',par=GU)
for k,y in enumerate(sy): turn([(.072,0),(.072,.02),(.055,.055),(.02,.070),(.004,.071)],CHROME,3.185,-y/100-.002,BR+.078,28,GU,(0,-pi/2,0))
# ---- jack plate: a boat with a deep bow
t_=np.linspace(0,2*pi,320,endpoint=False); el=np.array([(JX+u*JC-v*JS,JY+u*JS+v*JC) for u,v in zip(101*np.cos(t_),(40+8*np.cos(t_))*np.sin(t_))])
def fj(D,X,Y):
    u=(X-JX)*JC+(Y-JY)*JS; v=-(X-JX)*JS+(Y-JY)*JC; r=7.; t=np.clip(D,0,r); z=np.sqrt(np.maximum(0,r*r-(r-t)**2))/100+.02; w=np.where(u>4,27.,27.-14.*np.clip((4-u)/76,0,1)**1.5); wall=np.clip((55-u)/44,0,1); tr=np.clip((u+76)/80,0,1)**.75; dep=.56*np.minimum(st(0,1,wall)*.55+wall*.45,tr); cr=np.clip(1-(np.abs(v)/w)**np.where(u>10,6.,2.6),0,1)**.55; lip=.022*np.exp(-((np.abs(v)-w-2.5)/2.6)**2)*(u<56)*(u>-78); return z-dep*cr+lip
height(el,fj,POLISH,.8 if fine else 1.4,'jack'); uu=27.; jx,jy=JX+uu*JC,JY+uu*JS; nj=Vector((-JC*.62,JS*.62,.78)); e=nj.to_track_quat('Z','Y').to_euler(); a,b,_=p2(jx,jy); turn([(.165,-.02),(.165,.045),(.150,.058),(.118,.060)],CHROME,a,b,-.235,6,GU,e,None,'nut',20); turn([(.118,.02),(.118,.086),(.100,.100),(.082,.098),(.076,.06),(.074,-.10)],STEEL,a,b,-.235,40,GU,e); turn([(.075,0),(.002,.001)],VOID,a,b,-.225,30,GU,e)
for u in (84,-86): phillips(*p2(JX+u*JC,JY+u*JS,.082),.080,CHROME,GU)
# ---- the neck: roasted maple, black dots, 22 frets
XE=2140; ny=lambda x,f:(436+(x-896)*.0735)+((584+(x-896)*.0555)-(436+(x-896)*.0735))*f; NZ=.40; arch=lambda f:-.055*(2*f-1)**2; LS,XN=1797.,392.; fret=lambda n:XN+LS*2**(-n/12)
def neck():
    ppu=200 if fine else 100; x0,x1=864,XE; w,h=int((x1-x0)/100*ppu),int(1.9*ppu); X,F=np.meshgrid(np.linspace(x0,x1,w,dtype='f4')/100,np.linspace(0,1,h,dtype='f4')); c,hh,ro=Q.maple(X,F*1.6,ppu); strg=np.zeros_like(X)      # greyed where the fingers were, grime along the frets
    for k in range(6): strg+=np.exp(-((F-(.075+.17*k))/.050)**2)
    for n in range(1,23): d=(X*100-fret(n)); c=Q.lerp(c,(.050,.022,.010),.72*np.exp(-(np.abs(d)/3.2)**1.3)); mid=np.exp(-(((d+(fret(n)-fret(n-1))*-.5)/((fret(n-1)-fret(n))*.33))**2)); g=np.clip(.42*mid*strg*(.55+.45*Q.field(X.shape,.4*ppu,.2*ppu,n,2)),0,.6); c=Q.lerp(c,(.150,.085,.045),g)
    edge=np.clip(1-np.minimum(F,1-F)/.05,0,1); c=c*(1-.35*edge)[...,None]; m=M('maple'); col,_=m.picture(c[::-1],True); _,a=m.picture(np.stack([hh,ro,ro],-1)[::-1]); m.set(Base_Color=col,Roughness=m.rng(a[1],0,1,.22,.42),Normal=m.bump(a[0],.30,.012),Coat_Weight=.35,Coat_Roughness=.16)
    ed=[0,.4,1.,1.7,2.4]; wd=148.; fs_=sorted([q/wd for q in ed]+[q for q in np.linspace(.022,.11,10)]+list(np.linspace(.13,.87,38))+[1-q for q in np.linspace(.022,.11,10)]+[1-q/wd for q in ed]); us=np.array(ed+[4,7,11,16,24]+list(np.linspace(32,1262,110))); V=[]
    for f in fs_: yy=436+f*148; rc=15.; tc=min(rc,min(f,1-f)*wd); xl=874.+rc-math.sqrt(max(0.,rc*rc-(rc-tc)**2)); xx=xl+us; D=np.minimum(us,min(f,1-f)*wd); t=np.clip(D,0,2.4); e=(np.sqrt(np.maximum(0,2.4**2-(2.4-t)**2))-2.4)/100; V.append(np.stack([xx/100,-ny(xx,f)/100,NZ+e+arch(f)],-1))
    V=np.array(V); cu=(V[...,0]*100-x0)/(x1-x0); cv=np.array(fs_)[:,None]*np.ones_like(cu); grid(V[::-1],m,'neck',par=GU,cu=cu[::-1],cv=cv[::-1])
    for row,q in ((V[0][::-1],.5),(V[:,0],.5),(V[-1],.5)): W_=np.stack([row,row*(1,1,0)+(0,0,NZ-.23),row*(1,1,0)+(0,0,.0)]); grid(W_,m,'neckside',par=GU,cu=np.repeat(((row[:,0]*100-x0)/(x1-x0))[None],3,0),cv=np.full(W_.shape[:2],q))
neck()
for n in range(1,23): f=np.linspace(-.006,1.006,30); x=fret(n)+(f-.5)*-3.2; tube(np.stack([x/100,-ny(x,f)/100,NZ+.004+arch(np.clip(f,0,1))-.010*(np.abs(f-.5)>.497)],-1),.031,STEEL,'fret',n=10,par=GU)
DOT=M('dot'); DOT.set(Base_Color=(.0170,.0175,.0195),Roughness=.30,Coat_Weight=.3)
for n in (21,19,17,15,12,9): x=(fret(n)+fret(n-1))/2; [turn([(.090,-.03),(.090,.004),(.086,.0052),(.002,.0054)],DOT,*p2(x,ny(x,f))[:2],NZ+arch(f),44,GU) for f in ((.5,) if n!=12 else (.27,.73))]
rs=(2.35,1.95,1.55,1.12,.92,.76)      # thick strings: C standard
for k in range(6):
    y0=sy[k]; y1=472+(594-472)*k/5; yE=y1+(y1-y0)/(1300-384)*(XE-1300); dx=-(y0-400)*.040+(1.5,.5,2.5,-.5,1,2)[k]; P=np.array([(3.80,0,.02),(3.88,0,.10),(3.95,0,.185),(3.99,0,.232),(4.02,0,.250),(4.06,0,.258)])+(dx/100,-y0/100,BR); E_=np.linspace(0,1,240 if k<3 else 30)[1:,None]; P=np.vstack([P,P[-1]+(np.array([XE/100,-yE/100,NZ+.115])-P[-1])*E_]); P[:,2]+=rs[k]/100*.6; tube(P,rs[k]/100,WOUND if k<3 else STRG,'string',n=10,par=GU)
turn([(.095,0),(.095,.02),(.060,.05),(.052,.12),(.075,.19),(.10,.22),(.085,.245),(.01,.25)],CHROME,12.44,-2.36,-.62,40,GU,(0,math.pi/2,.1))      # the strap button at the horn
# ---- traces of use: scratches, dust, a hair or two
from matplotlib.path import Path as MP
gin,bin_=MP(gp),MP(body); SCRW,SCRB,DUST=M('scrw'),M('scrb'),M('dust'); SCRW.set(Base_Color=lin('bdbbb0'),Roughness=.35); SCRB.set(Base_Color=(.15,.155,.155),Roughness=.4); DUST.set(Base_Color=(.40,.39,.36),Roughness=.95)
busy=[(473,627,42),(410,729,42),(327,812,42)]+[(x,y,12) for x,y in SCREWS]
free=lambda x,y:all(math.hypot(x-a,y-b)>r for a,b,r in busy) and not(312<x<444 and 362<y<600) and not any(abs(x-(tx+(bx-tx)*(y-ty)/(by-ty)))<34 and ty-50<y<by+50 for (tx,ty),(bx,by) in PK) and math.hypot((x-524)/40,(y-748)/34)>1 and not(x>870 and 425<y<600) and math.hypot(((x-JX)*JC+(y-JY)*JS)/108,(-(x-JX)*JS+(y-JY)*JC)/56)>1
arm=lambda x,y:-.34*9*math.log1p(math.exp(min(60,((x-la[0])*nv[0]+(y-la[1])*nv[1]-4)/9)))/100
c_=0
while c_<130:
    g_=c_<52; x,y=(rnd.gauss(690,95),rnd.choice((rnd.uniform(380,440),rnd.uniform(555,660)))) if g_ else (rnd.uniform(60,1100),rnd.uniform(120,870)); l=rnd.uniform(5,34 if g_ else 60); a=rnd.gauss(-1.15,.4) if g_ else rnd.uniform(0,pi); x2,y2=x+l*math.cos(a),y+l*math.sin(a)
    if (all(gin.contains_point(q,radius=-14) for q in((x,y),(x2,y2))) if g_ else all(bin_.contains_point(q,radius=-45) and not gin.contains_point(q,radius=9) for q in((x,y),(x2,y2)))) and free(x,y) and free(x2,y2): z=lambda u,v:GZ if g_ else arm(u,v); xm,ym=(x+x2)/2+rnd.uniform(-1,1),(y+y2)/2+rnd.uniform(-1,1); tube([p2(x,y,z(x,y)-.0006),p2(xm,ym,z(xm,ym)+.0004),p2(x2,y2,z(x2,y2)-.0006)],rnd.uniform(.0007,.0016),SCRW if g_ else SCRB,'scratch',n=6,par=GU); c_+=1
V=[];F=[]
def speck(x,y,z,r):
    n=len(V); a=rnd.uniform(0,6); V.extend([(x+r*(.6+.8*rnd.random())*math.cos(a+k*2*pi/6),y+r*(.6+.8*rnd.random())*math.sin(a+k*2*pi/6),z+.0006) for k in range(6)]+[(x,y,z+r*.7)]); F.extend([(n+k,n+(k+1)%6,n+6) for k in range(6)])
c_=0
while c_<620:
    x,y=rnd.uniform(40,1250),rnd.uniform(60,890); g_=gin.contains_point((x,y),radius=-8)
    if (g_ and rnd.random()<.25 or (not g_ and not gin.contains_point((x,y),radius=8) and bin_.contains_point((x,y),radius=-42))) and free(x,y): speck(*p2(x,y,GZ if g_ else arm(x,y)),rnd.uniform(.0016,.0050)); c_+=1
me=bpy.data.meshes.new('dust'); me.from_pydata(V,[],F); me.materials.append(DUST.m); put(me,'dust',GU)
ROOM=[]      # what the light from the window reaches besides the guitar
# ---------------------------------------------------------------- the wall
def wall():
    a,b=U(-120,-120,WZ),U(1620,760,WZ); ppu=150 if fine else 75; X,Y=np.meshgrid(np.linspace(a[0],b[0],int((b[0]-a[0])*ppu),dtype='f4'),np.linspace(a[1],b[1],int((a[1]-b[1])*ppu),dtype='f4')); c,h=Q.wall(X,Y,ppu); m=M('wall'); col,_=m.picture(c,True); _,q=m.picture(np.stack([h]*3,-1)); m.set(Base_Color=col,Roughness=.62,Normal=m.bump(q[0],.30,.035)); V=np.array([[[a[0],b[1],WZ],[b[0],b[1],WZ]],[[a[0],a[1],WZ],[b[0],a[1],WZ]]]); ROOM.append(grid(V,m,'wall',cu=np.array([[0,1],[0,1]]),cv=np.array([[0,0],[1,1]])))
wall()
# ---------------------------------------------------------------- the name: steel, painted once; the two O are valves, seen from above
def letters():
    x0,y0,W,H=NAME; T=19.; w=dict(M=79,O=112,L=40,C=53,H=54); g=(W-3-(79+224+80+53+54))/6; out=[]; x=x0
    for ch in 'MOLLOCH': out.append((ch,x,w[ch])); x+=w[ch]+g
    P=[]
    for i,(ch,x,k) in enumerate(out):
        t,b=y0,y0+H
        if ch=='M': P.append([(x,b),(x,t),(x+T+3,t),(x+k/2,t+H*.60),(x+k-T-3,t),(x+k,t),(x+k,b),(x+k-T,b),(x+k-T,t+H*.36),(x+k/2+5,t+H*.90),(x+k/2-5,t+H*.90),(x+T,t+H*.36),(x+T,b)])
        if ch=='L': P.append([(x,t),(x+T,t),(x+T,b-17),(x+k,b-17),(x+k,b),(x,b)])
        if ch=='C': q=k/2; o=[(x+k,t+44),(x+k,t+q)]+[(x+q+q*math.cos(a),t+q-q*math.sin(a)) for a in np.linspace(0,pi,30)]+[(x+q+q*math.cos(a),b-q-q*math.sin(a)) for a in np.linspace(pi,2*pi,30)]+[(x+k,b-44),(x+k-T+1,b-44)]; r=q-T+1; o+=[(x+q+r*math.cos(a),b-q-r*math.sin(a)) for a in np.linspace(2*pi,pi,24)]+[(x+q+r*math.cos(a),t+q-r*math.sin(a)) for a in np.linspace(pi,0,24)]+[(x+k-T+1,t+44)]; P.append(o)
        if ch=='H': x+=3; m=t+H*.47; P.append([(x,t),(x+T,t),(x+T,m-8),(x+k-T,m-8),(x+k-T,t),(x+k,t),(x+k,b),(x+k-T,b),(x+k-T,m+8),(x+T,m+8),(x+T,b),(x,b)])
        if ch=='O': EYES.append((x+k/2,y0+H/2))
    return P
PAINT=M('signpaint'); n1=PAINT.noise(3.1,det=10,ro=.72); n2=PAINT.noise(11,det=8,ro=.7); chip=PAINT.rng(PAINT.op('ADD',PAINT.op('MULTIPLY',n1,.6),PAINT.op('MULTIPLY',n2,.4)),.605,.612); ru=PAINT.rng(PAINT.op('ADD',PAINT.op('MULTIPLY',n1,.6),PAINT.op('MULTIPLY',n2,.4)),.575,.612,0,.7); run=PAINT.noise(2.6,(2.2,.8,1),det=9,ro=.7)
PAINT.set(Base_Color=PAINT.mix(chip,PAINT.mix(ru,PAINT.mix(PAINT.rng(run,.50,.74,0,.62),lin('bcbab1'),lin('77766f')),lin('3b3937')),(.120,.118,.115)),Metallic=chip,Roughness=PAINT.mix(chip,(.42,)*3,(.38,)*3),Normal=PAINT.bump(chip,-.6,.012,PAINT.bump(PAINT.noise(38,det=4),.10,.006)))
def name():
    r0=random.Random(9)
    for i,P in enumerate(letters()):
        V=np.array([U(a,b,TZ) for a,b in P]); c=V.mean(0); o=flat([V[::-1]-c if np.sum(V[:,0]*np.roll(V[:,1],-1)-np.roll(V[:,0],-1)*V[:,1])<0 else V-c],.26,.018,PAINT,'letter',seg=4); o.location=(c[0],c[1],TZ-.13); o.rotation_euler=(0,0,math.radians((.0,.35,-.5,.2,-2.3)[i])); o.location.y-=(.0,.0,.0,.0,.035)[i]; ROOM.append(o)      # the H has lost a screw
        lo,hi=V.min(0),V.max(0)
    for k,(ex,ey) in enumerate(EYES): eye(k,*U(ex,ey,TZ))
def eye(k,x,y):      # a valve in its socket: steel ring, glass, mica, the grey anode with its slit, behind it the cathode
    e=bpy.data.objects.new('eye%d'%k,None); s.collection.objects.link(e); e.location=(x,y,TZ); e.rotation_euler=(0,0,math.radians((-2.5,3.)[k])); R=.560; n0=len(s.objects)
    turn([(R-.012,-.30),(R,-.27),(R,-.045),(R-.022,-.008),(R-.055,.006),(R-.085,-.004),(R-.108,-.030),(R-.128,-.09),(R-.135,-.26)],PAINT,0,0,0,160,e)
    for j in range(6): a=j*pi/3+.3+k*.2; phillips((R-.055)*math.cos(a),(R-.055)*math.sin(a),.000,.026,CHROMEW,e,h=.5)
    CUP=M('cup%d'%k); d=CUP.n('TexCoord').outputs['Object']; f=CUP.n('VectorMath',operation='MULTIPLY'); f.inputs[1].default_value=(1,1,0); CUP.L(d,f.inputs[0]); r=CUP.n('VectorMath',operation='LENGTH'); CUP.L(f.outputs[0],r.inputs[0]); fall=CUP.ramp(CUP.rng(r.outputs['Value'],0,.44),[(0,(1,)*3),(.35,(.55,)*3),(.7,(.16,)*3),(1,(.03,)*3)]); CUP.set(Base_Color=(.020,.018,.017),Roughness=.5,Emission_Color=EMB,Emission_Strength=CUP.op('MULTIPLY',CUP.op('MULTIPLY',fall,CUP.rng(CUP.noise(5,det=5),.3,.7,.7,1.2)),.62+.75*EM)); turn([(.44,-.262),(.02,-.26)],CUP,0,0,0,96,e)
    AN=M('anode%d'%k); AN.set(Base_Color=AN.mix(AN.rng(AN.noise(6,det=6),.35,.7),(.060,.060,.062),(.120,.119,.118)),Metallic=.9,Roughness=.40,Normal=AN.bump(AN.noise(60,det=3),.06,.003)); MI=M('mica%d'%k); MI.set(Base_Color=MI.mix(MI.rng(MI.noise(7,det=7),.4,.7),(.055,.050,.044),(.150,.135,.112)),Roughness=.30,Coat_Weight=.5)
    q=[(.335*math.cos(a)*(1+.05*(j%2)),.335*math.sin(a)*(1+.05*(j%2))) for j,a in enumerate(np.linspace(0,2*pi,24,endpoint=False))]; o=flat([q,[(p*.60,v*.86) for p,v in circle(0,0,.215,.250,60)][::-1]],.020,.004,MI,'mica',e); o.location=(0,0,-.200)
    for sg in (-1,1):      # the anode: two shells, a slit between them
        a=np.linspace(-1.22,1.22,40); p=np.stack([sg*(.045+.150*np.cos(a)**.8),.235*np.sin(a)/math.sin(1.22)],1); inn=np.stack([sg*np.interp(np.linspace(-1,1,40),[-1,-.55,0,.55,1],[.012,.028,.042,.028,.012]),np.linspace(.235,-.235,40)],1); V=np.vstack([p,inn]); V=V if np.sum(V[:,0]*np.roll(V[:,1],-1)-np.roll(V[:,0],-1)*V[:,1])>0 else V[::-1]; o=flat([V],.09,.010,AN,'anode',e); o.location=(0,0,-.155)
        for u in (-.17,0,.17): bar(sg*.135,u,-.105,.075,.022,.012,AN,.003,(0,0,0),e)
        turn([(.013,-.2),(.013,-.055),(.004,-.050)],STEEL,sg*.262,.0,0,12,e); turn([(.010,-.2),(.010,-.085),(.004,-.080)],STEEL,sg*.215,.185,0,12,e); turn([(.010,-.2),(.010,-.085),(.004,-.080)],STEEL,sg*.215,-.185,0,12,e)
    HOT=M('hot%d'%k); HOT.set(Base_Color=(.02,.006,.002),Roughness=.5,Emission_Color=HOT.mix(HOT.rng(HOT.noise(9,(1,.6,1),det=4),.35,.65),(1.,.24,.030),(1.,.44,.120)),Emission_Strength=7.+5.*EM); V=np.linspace(-1,1,40); w=.040*(1-np.abs(V)**2.2)+.004; o=flat([[(w[i],V[i]*.225) for i in range(40)]+[(-w[i],V[i]*.225) for i in range(39,-1,-1)]],.03,.004,HOT,'cathode',e); o.location=(0,0,-.225)
    GL=M('glass%d'%k); GL.set(Base_Color=(1,1,1),Roughness=.0,Transmission_Weight=1.,IOR=1.12,Specular_IOR_Level=.8); a=np.linspace(0,pi/2*.985,16); turn([(.425,-.22)]+[(.425*math.cos(q),-.03+.155*math.sin(q)) for q in a],GL,0,0,0,96,e).visible_shadow=False
    ROOM.extend(list(s.objects)[n0:])
name()
for k,(ex,ey) in enumerate(EYES): x,y=U(ex,ey,TZ); area((x,y,TZ+.16),(x,y,WZ),.55,.55,0,EMB); l=bpy.data.lights.new('ember','POINT'); l.energy=24+20*EM; l.color=(1.,.26,.045); l.shadow_soft_size=.30; o=bpy.data.objects.new('ember',l); s.collection.objects.link(o); o.location=(x,y,TZ+.50); o.visible_glossy=False
# ---------------------------------------------------------------- the film: five pictures, 32 holes for the steps, light behind it
CELL=M('film'); CELL.set(Base_Color=CELL.mix(CELL.rng(CELL.noise(1.6,det=8,ro=.7),.4,.7),(.0085,.0080,.0078),(.020,.0185,.0170)),Roughness=CELL.rng(CELL.noise(3,(1,6,1),det=7,ro=.7),.35,.7,.10,.32),Coat_Weight=.6,Coat_Roughness=.06,Normal=CELL.bump(CELL.noise(2.2,(1,.35,1),det=3),.25,.05))
wave=lambda x:FZ+.045*math.sin(x*1.15+.8)+.022*math.sin(x*2.9)
def film():
    a,b=U(660,FILM[0],FZ),U(1560,FILM[1],FZ); y0,y1=b[1],a[1]; xs=np.linspace(a[0],b[0],int((b[0]-a[0])/.05)); hw,hh=.062,.042
    X=lambda px,py:U(px,py,FZ); holes=[X(x,STY) for x in range(806-21*7,1560,21)]+[X(x,FILM[0]+FILM[1]-STY) for x in range(806-21*7,1560,21)]; out=[(a[0],y0),(b[0],y0),(b[0],y1),(a[0],y1)]; n=lambda v:v
    o=flat([out]+[rrect(x-hw,y-hh,x+hw,y+hh,.016,4)[::-1] for x,y in holes if a[0]+.1<x<b[0]-.1],.014,.003,CELL,'film',seg=2); bm=bmesh.new(); bm.from_mesh(o.data)
    for x in np.arange(a[0]+.15,b[0],.15): bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=(x,0,0),plane_no=(1,0,0))
    for v in bm.verts: v.co.z+=wave(v.co.x)
    bm.to_mesh(o.data); bm.free(); [setattr(p,'use_smooth',True) for p in o.data.polygons]; o.data.set_sharp_from_angle(angle=math.radians(35)); ROOM.append(o)
    for i,x in enumerate(STEPS): p,q=X(x,STY); m=M('step%d'%i) if i<2 else None; o=flat([rrect(p-hw-.012,q-hh-.012,p+hw+.012,q+hh+.012,.02,4)],.012,.002,(STEPB if i%4==0 else STEPA),'steplight',seg=2); o.location=(0,0,wave(p)-.030)
    for i,(cx,cy) in enumerate(FRAMES): shot(i,cx,cy)
    for cx,cy in MENUS: pane(cx,cy,*MEW)
def stepmat(name,k): m=M(name); m.set(Base_Color=EMBD if k>1 else (.012,.0040,.0022),Roughness=.25,Coat_Weight=1.,Emission_Color=m.mix(m.rng(m.noise(6,det=3),.3,.7),EMB,EMBH),Emission_Strength=1.9*EM); return m
STEPA,STEPB=stepmat('stepa',1),stepmat('stepb',2)
def shot(i,cx,cy):      # a picture on the film; alight: the lamp of the projector stands behind it
    x,y=U(cx,cy,FZ); w,h=FRW[0]/200,FRW[1]/200; im=Q.frame(i); m=M('shot%d'%i); _,q=m.picture(np.repeat(im[...,None],3,-1)); m.set(Base_Color=m.mix(q[0],(.0035,.0034,.0034),(.150,.150,.150)),Roughness=.16,Coat_Weight=.8,Coat_Roughness=.05,Emission_Color=m.mix(EM,m.mix(q[0],(.006,.006,.006),(1.,1.,1.)),m.ramp(q[0],[(0,(.16,.020,.002)),(.35,(.85,.150,.020)),(.75,(1.,.34,.075)),(1,(1.,.62,.28))])),Emission_Strength=m.op('MULTIPLY',m.rng(q[0],0,1,.22,1.9),.075+.925*EM)); xs=np.linspace(-w,w,16); V=np.array([[[x+u,y+v,wave(x+u)+.0105] for u in xs] for v in (-h,h)]); ROOM.append(grid(V,m,'shot',cu=np.repeat(((xs+w)/(2*w))[None],2,0),cv=np.array([[0.]*16,[1.]*16])))
def pane(cx,cy,pw,ph): x,y=U(cx,cy,FZ); w,h=pw/200,ph/200; m=M('pane%d'%cy); m.set(Base_Color=(.0030,.0030,.0032),Roughness=.10,Coat_Weight=1.,Coat_Roughness=.03); o=flat([rrect(-w,-h,w,h,.035)],.012,.003,m,'pane'); o.location=(x,y,wave(x)+.012); ROOM.append(o); o=flat([rrect(-w-.012,-h-.012,w+.012,h+.012,.045),rrect(-w,-h,w,h,.035)],.018,.004,CHROMEW,'panerim'); o.location=(x,y,wave(x)+.013); ROOM.append(o)
film()
# ---------------------------------------------------------------- twelve keys of bakelite between two rails
def keys():
    y=U(0,sum(STRIP)/2,SZ)[1]; h=(STRIP[1]-STRIP[0])/200+.02; bar(0,y,SZ-.16,16.4,2*h+.06,.14,BLK,.02)
    for sg in (-1,1): P=np.array([(x,y+sg*(h+.035),SZ+.012) for x in np.linspace(-8.2,8.2,60)]); tube(P,.040,CHROME,'rail',n=18)
    for i in range(12):
        x=U(FX0+FIELD*(i+.5),sum(STRIP)/2,SZ)[0]; w,k=1.125/2,.455/2; pp=240 if fine else 120; Xp,Yp=np.meshgrid(np.linspace(-w,w,int(2*w*pp),dtype='f4'),np.linspace(k,-k,int(2*k*pp),dtype='f4')); c,cl=Q.bakelite(Xp+i*1.7,Yp+i*.9,pp,20+i); rub=np.exp(-((Xp-.05*math.sin(i*2.1))/.42)**2-((Yp+.01)/.16)**2)*(.35+.65*rnd.random()); ed=np.minimum(w-np.abs(Xp),k-np.abs(Yp)); sc=Q.lines(Xp.shape,14,.22*pp,50+i,.9,1,.1)*(ed>.03); c=Q.lerp(c,(.050,.032,.024),np.clip(.30*rub+.35*sc,0,1)); m=M('key%d'%i); col,_=m.picture(c,True); _,q=m.picture(np.stack([cl,np.clip(ed/.17,0,1),np.clip(.55-.35*rub+.25*sc,0,1)],-1)); glow=m.op('MULTIPLY',m.rng(q[1],0,1,.30,1.),m.rng(q[0],0,1,.62,1.20)); m.set(Base_Color=m.mix(.6*EM,col,(.10,.018,.005)),Roughness=m.rng(q[2],0,1,.12,.40),Coat_Weight=.35,Coat_Roughness=.10,Emission_Color=m.mix(m.rng(glow,.3,1.2),(1.,.12,.010),(1.,.27,.045)),Emission_Strength=m.op('MULTIPLY',glow,.92*EM))
        n=26; u=np.linspace(-1,1,n); V=[]      # a cap a little hollow, its edges round
        o=flat([rrect(-w,-k,w,k,.055)],.16,.030,m,'key',seg=6); me=o.data; co=np.zeros(len(me.vertices)*3,'f4'); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); attr(me,'cu',(co[:,0]+w)/(2*w)); attr(me,'cv',(co[:,1]+k)/(2*k)); o.location=(x+rnd.uniform(-.006,.006),y+rnd.uniform(-.005,.005),SZ-.06+rnd.uniform(-.012,.012)); o.rotation_euler=(math.radians(rnd.uniform(-.8,.8)),math.radians(rnd.uniform(-.5,.5)),math.radians(rnd.uniform(-.22,.22)))
keys()
# ---------------------------------------------------------------- the front of the amp
def top():
    a,b=U(TOP[0],TOP[1],PZ),U(TOP[2],TOP[3],PZ); x0,x1,y1,y0=a[0],b[0],a[1],b[1]; ppu=220 if fine else 110; X,Y=np.meshgrid(np.linspace(x0,x1,int((x1-x0)*ppu),dtype='f4'),np.linspace(y1,y0,int((y1-y0)*ppu),dtype='f4')); hh=Q.shrink(X,Y,ppu); d=np.minimum(np.minimum(X-x0,x1-X),np.minimum(Y-y0,y1-Y)); big=Q.field(X.shape,1.6*ppu,1.1*ppu,5,4); ho=np.full(X.shape,9.,'f4')
    for i in range(16): u,v=U(KX[i%8],KY[i//8],PZ); ho=np.minimum(ho,np.hypot(X-u,Y-v)-.53)
    rub=np.clip(1-ho/.22,0,1)*np.clip(.45+.40*big,0,1)*.55+np.clip(1-d/.09,0,1)*np.clip(.5+.5*Q.field(X.shape,.5*ppu,.4*ppu,9,4),0,1); worn=np.clip((rub-.42)*3.2+(hh-.55)*.9,0,1)*(rub>.12); c=np.array([.0360,.0365,.0380],'f4')*(1+.20*big)[...,None]*(.70+.50*hh)[...,None]; dirt=np.clip(.35*big+.2*Q.field(X.shape,.3*ppu,.3*ppu,12,4),0,1); c=Q.lerp(c,(.026,.024,.021),dirt*(1-hh)*.55); c=Q.lerp(c,(.30,.295,.285),worn*.72); m=M('shrinkpaint'); col,_=m.picture(c,True); _,q=m.picture(np.stack([hh,worn,np.clip(.5+.2*big,0,1)],-1)); m.set(Base_Color=col,Metallic=m.rng(q[1],0,1,0,.95),Roughness=m.op('SUBTRACT',m.rng(q[2],0,1,.34,.52),m.op('MULTIPLY',q[1],.12)),Normal=m.bump(q[0],.75,.022),Specular_IOR_Level=.45); gx,gy=np.meshgrid(np.linspace(x0,x1,40),np.linspace(y1,y0,20)); grid(np.stack([gx,gy,np.full_like(gx,PZ)],-1)[::-1],m,'front',cu=((gx-x0)/(x1-x0))[::-1],cv=((gy-y0)/(y1-y0))[::-1])
    f=lambda o:rrect(x0-o,y0-o,x1+o,y1+o,.10+o*.6,10); o=flat([f(.085),f(-.0)[::-1]],.16,.030,CHROMEW,'frame',seg=6); o.location=(0,0,PZ-.02); BK=M('cabinet'); BK.set(Base_Color=(.0030,.0030,.0032),Roughness=.6); c0,c1=U(-60,573,PZ-.10),U(1560,1010,PZ-.10); grid(np.array([[[c0[0],c1[1],PZ-.12],[c1[0],c1[1],PZ-.12]],[[c0[0],c0[1],PZ-.12],[c1[0],c0[1],PZ-.12]]]),BK,'cabinet')
    for px,py in ((27,662),(1473,662),(27,938),(1473,938)): phillips(*U(px,py,PZ),PZ-.004,.068,CHROMEW)
    px=1194; u=U(px,0,PZ)[0]; lo,hi=U(px,930,PZ)[1],U(px,672,PZ)[1]      # a rib between the knobs and the window
    for q in (-.035,.035): tube(np.array([(u+q,v,PZ+.004) for v in np.linspace(lo,hi,30)]),.0155,CHROMEW,'rib',n=12)
top()
COILM=M('coil'); COILM.set(Base_Color=COILM.mix(COILM.rng(COILM.noise(8,det=5),.35,.7),(.050,.036,.030),(.120,.085,.066)),Metallic=.75,Roughness=.42,Emission_Color=COILM.mix(COILM.at('co'),EMB,(1.,.30,.055)),Emission_Strength=COILM.op('MULTIPLY',COILM.rng(COILM.at('co'),0,1,1.5,4.4),EM)); TRO=M('trough'); TRO.set(Base_Color=(.0060,.0055,.0052),Roughness=.36,Emission_Color=EMB,Emission_Strength=.22*EM)
SKM=[]
def bake(name,k):      # a skirt of bakelite, grey dust in its flutes
    m=M(name); g=m.n('TexCoord').outputs['Object']; f=m.n('VectorMath',operation='MULTIPLY'); f.inputs[1].default_value=(1,1,0); m.L(g,f.inputs[0]); r=m.n('VectorMath',operation='LENGTH'); m.L(f.outputs[0],r.inputs[0]); d=m.rng(r.outputs['Value'],0,SKIRT); e=m.ramp(d,[(0,(.0,)*3),(.72,(.0,)*3),(.80,(.9,)*3),(.86,(.5,)*3),(.93,(.10,)*3),(1,(.55,)*3)]); mv=m.n('VectorMath',operation='ADD'); mv.inputs[1].default_value=(k*7.1,k*3.3,k); m.L(g,mv.inputs[0]); n=m.noise(3.0,det=8,ro=.66,vec=mv.outputs[0]); m.set(Base_Color=m.mix(m.op('MULTIPLY',e,m.rng(n,.40,.70,0,.75)),m.mix(m.rng(n,.35,.7),(.0105,.0095,.0092),(.0210,.0165,.0145)),(.120,.108,.090)),Roughness=m.rng(n,.3,.7,.14,.34),Coat_Weight=.4,Coat_Roughness=.10,Normal=m.bump(m.noise(24,(1,8,1),det=5,vec=mv.outputs[0]),.05,.004)); return m
def dial(k,px,py):
    x,y=U(px,py,PZ); e=bpy.data.objects.new('dial%d'%k,None); s.collection.objects.link(e); e.location=(x,y,PZ); t0,t1=math.radians(-135),math.radians(135); t=np.linspace(t0,t1,120); r0,r1=COIL-.046,COIL+.046      # a trough in the sheet, its lip of steel, in it a heating coil
    out=[((r1+0)*math.sin(q),(r1)*math.cos(q)) for q in t]+[(COIL*math.sin(t1)+.046*math.sin(t1+pi/2*u)*1.,COIL*math.cos(t1)+.046*math.cos(t1+pi/2*u)) for u in np.linspace(.1,1.9,14)]+[(r0*math.sin(q),r0*math.cos(q)) for q in t[::-1]]+[(COIL*math.sin(t0)+.046*math.sin(t0-pi+pi/2*u),COIL*math.cos(t0)+.046*math.cos(t0-pi+pi/2*u)) for u in np.linspace(.1,1.9,14)]; V=np.array(out)[::-1]; V=V if np.sum(V[:,0]*np.roll(V[:,1],-1)-np.roll(V[:,0],-1)*V[:,1])>0 else V[::-1]; o=flat([V],.010,.002,TRO,'trough',e,2); o.location=(0,0,.001); c=(V.mean(0)); P=np.column_stack([V,np.full(len(V),.010)]); tube(P,.0125,CHROMEW,'lip',True,10,e)
    n=54; q=np.linspace(0,1,n*(14 if fine else 9)); th=t0+.035+(t1-t0-.07)*q; w=.0215; ph=2*pi*n*q; rr=COIL+w*np.cos(ph); z=.020+w*.9*np.sin(ph); c_=np.clip(np.minimum(q,1-q)/.03,0,1); tube(np.stack([rr*np.sin(th),rr*np.cos(th),z],-1),.0070 if fine else .0085,COILM,'coil',n=6,par=e,co=np.repeat((.35+.65*c_)[:,None]*(.72+.28*np.sin(ph))[:,None]**2,6,1))
    turn([(SKIRT+.018,.0004),(SKIRT-.03,.001)],VOID,0,0,.004,72,e); R=SKIRT/1.02; m=bake('kb%d'%k,k+1); gknob(0,0,.010,R,m,e,48,.80,.86,.86); h=.010+.86*.424; IV=plastic('iv%d'%k,lin(('b7ae94','b0a486','bbb39b','a99b79')[k%4]),lin(('8c8062','7d6f50','978b6d','6f6143')[k%4]),(.22,.40),.35,.10,(.65,.9,.7,1.)[k%4],2.+rnd.random()); turn([(CAP*1.05,-.05),(CAP*1.05,.004),(CAP*1.03,.018),(CAP*.985,.024),(CAP*.955,.016),(CAP*.945,-.02)],CHROME,0,0,h,96,e); turn([(CAP*.95,-.012),(CAP*.80,-.011)],VOID,0,0,h,64,e); turn([(CAP*.905,-.02),(CAP*.905,.004),(CAP*.88,.014),(CAP*.80,.020),(CAP*.5,.026),(.002,.028)],IV,0,0,h,96,e,(rnd.uniform(-.004,.004),rnd.uniform(-.004,.004),rnd.uniform(0,6)))
for k in range(16): dial(k,KX[k%8],KY[k//8])
def fader():      # the same coil, pulled straight; on it a cap of bakelite with a line of ivory
    x,y=U(FAD[0],(FAD[1]+FAD[2])/2,PZ); L=U(FAD[0],FAD[1],PZ)[1]-y; e=bpy.data.objects.new('dial16',None); s.collection.objects.link(e); e.location=(x,y,PZ); e.rotation_euler=(0,0,-math.atan2(U(FAD[0],FAD[1],PZ)[0]-U(FAD[0],FAD[2],PZ)[0],2*L)); w=.046;      # (upright for the eye above it)
    V=np.array([(w*math.cos(a),L+w*math.sin(a)) for a in np.linspace(0,pi,18)]+[(w*math.cos(a),-L+w*math.sin(a)) for a in np.linspace(pi,2*pi,18)]); o=flat([V],.010,.002,TRO,'trough',e,2); o.location=(0,0,.001); tube(np.column_stack([V,np.full(len(V),.010)]),.0125,CHROMEW,'lip',True,10,e)
    n=22; q=np.linspace(0,1,n*(14 if fine else 9)); a=.0215; ph=2*pi*n*q; c_=np.clip(np.minimum(q,1-q)/.05,0,1); tube(np.stack([a*np.cos(ph),(2*q-1)*(L-.004),.020+a*.9*np.sin(ph)],-1),.0070 if fine else .0085,COILM,'coil',n=6,par=e,co=np.repeat((.35+.65*c_)[:,None]*(.72+.28*np.sin(ph))[:,None]**2,6,1))
    if not CAP_ONLY: return
    m=M('kbf'); q=m.noise(5.,det=8,ro=.66); m.set(Base_Color=m.mix(m.rng(q,.35,.7),(.0125,.0115,.0112),(.0260,.0210,.0190)),Roughness=m.rng(q,.3,.7,.16,.36),Coat_Weight=.4,Coat_Roughness=.10); IV=plastic('ivf',lin('b7ae94'),lin('8c8062'),(.22,.40),.35,.10,.8,2.3); c=bpy.data.objects.new('dialcap',None); s.collection.objects.link(c); c.location=(x,y,PZ)
    box(0,0,.095,.215,.135,.13,m.m,.016,par=c)
    for i in (-1,1): [box(0,i*(.030+.022*j),.160+.004*j,.198,.013,.020,m.m,.005,par=c) for j in range(2)]      # ribs for the finger, a hollow between
    box(0,0,.158,.200,.016,.010,IV.m,.003,par=c)
fader()
GLASS=M('smoked'); GLASS.set(Base_Color=(.0022,.0021,.0021),Roughness=.05,Coat_Weight=1.,Coat_Roughness=.02)
def window(cx,cy,w,h,z,rim=.05): x,y=U(cx,cy,z); w,h=w/200,h/200; o=flat([rrect(-w-rim,-h-rim,w+rim,h+rim,.09),rrect(-w,-h,w,h,.05)[::-1]],.07,.018,CHROMEW,'frame'); o.location=(x,y,z+.012); o=flat([rrect(-w-.02,-h-.02,w+.02,h+.02,.06)],.03,.004,GLASS,'glasspane'); o.location=(x,y,z)
window(*DISP,PZ+.01,.05)
for x,y in LAMPS: a,b=U(x,y,PZ); stone(a,b,PZ,.062)
for x,y in MINI: a,b=U(x,y,PZ); stone(a,b,PZ,.040)
# ---------------------------------------------------------------- light: a street lamp through a blind and a wet pane; everything else is night
meshes=[o for o in s.objects if o.type=='MESH']; AMP_=[o for o in meshes if o.name.split('.')[0] in ('front','frame','cabinet','rib','trough','lip','coil','glasspane','key','rail','gem') or (o.parent and o.parent.name.startswith('dial'))]; kids=set(AMP_); GT=[o for o in meshes if o not in kids]
def coll(n,L): c=bpy.data.collections.new(n); [c.objects.link(o) for o in L]; return c
CA,CG,CALL=coll('amp',AMP_),coll('guitar and room',GT),coll('all',meshes); ONK=coll('knobs on the guitar',ONG)
def gobo():
    g=Q.gobo(110 if fine else 80); Lp=np.array((-15.,19.,20.)); h=5.; k=(Lp[2]-h)/Lp[2]; m=bpy.data.materials.new('gobo'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); im=bpy.data.images.new('gobo',g.shape[1],g.shape[0],float_buffer=True); im.colorspace_settings.name='Non-Color'; z=np.ones((*g.shape,4),'f4'); z[...,:3]=g[...,None]; im.pixels.foreach_set(z[::-1].ravel()); im.pack(); t=nt.nodes.new('ShaderNodeTexImage'); t.image=im; t.extension='CLIP'; b=nt.nodes.new('ShaderNodeBsdfTransparent'); o_=nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(t.outputs[0],b.inputs[0]); nt.links.new(b.outputs[0],o_.inputs[0])
    C_=[Lp+(np.array((x,y,0.))-Lp)*k for x,y in ((Q.RX[0],Q.RY[0]),(Q.RX[1],Q.RY[0]),(Q.RX[1],Q.RY[1]),(Q.RX[0],Q.RY[1]))]; me=bpy.data.meshes.new('gobo'); me.from_pydata([tuple(map(float,v)) for v in C_],[],[(0,1,2,3)]); u=me.uv_layers.new(); [setattr(u.data[i],'uv',v) for i,v in enumerate(((0,0),(1,0),(1,1),(0,1)))]; me.materials.append(m); o=put(me,'gobo'); o.visible_camera=o.visible_diffuse=o.visible_glossy=o.visible_transmission=False; return o
GB=gobo(); CWIN=coll('window',GT+[GB]); CAW=coll('window on the amp',AMP_+[GB]); LQ=('body','side'); CMET=coll('all but lacquer and wall',[o for o in GT if o.name.split('.')[0] not in LQ+('wall',)]); CRIM=coll('all but the wall',[o for o in GT if o.name.split('.')[0]!='wall']); CFAR=coll('the guitar',[o for o in GT if o.name.split('.')[0] not in ('wall','film','shot','pane','panerim','steplight')])
def lamp(l,rec=None,blk=None): l.light_linking.receiver_collection=rec; l.light_linking.blocker_collection=blk or CALL; return l
if not DRY: lamp(area((-15.,19.,20.),(0.,0.,0.),.22,.22,33000,(1.,.985,.960),False),CG,CWIN); lamp(area((-15.,19.,20.),(0.,0.,0.),.30,.30,30000,(.965,.985,1.),False),CA,CAW)      # the window
lamp(area((-9.,12.,11.),(-.5,-.2,.2),3.2,3.2,230,(.97,.985,1.),False),CG); lamp(area((-9.5,11.,12.),(-.5,-.2,.2),2.2,3.,260,(.97,.985,1.)),CMET)      # what the room gives back
lamp(area((1.,15.5,4.6),(0,2.5,.0),21.,.45,330,(.93,.97,1.)),CRIM); lamp(area((-15.5,1.5,4.2),(-7.,1.,0),.45,9.,170,(.92,.96,1.)),CRIM); lamp(area((13.,4.,7.),(4.,0.,.3),3.,5.,170,(.88,.95,1.)),CFAR)      # thin lights behind: the edge of the lacquer
lamp(area((-24.,8.,17.),(0.,-3.2,.3),.75,.75,9500,(.975,.985,1.),False),CA); lamp(area((-8.5,3.,9.5),(0.,-3.2,.3),4.,1.6,420,(1.,.985,.96)),CA); lamp(area((3.,-13.,8.),(1.,-3.,.2),9.,2.,120,(1.,.95,.88)),CA); lamp(area((2.,9.,5.5),(0.,-3.,.3),14.,.7,420,(.86,.94,1.)),CA)
FL=lamp(area((-5.6,-9.,6.),(-5.3,-.3,.2),2.6,1.6,120,(1.,.97,.92)),ONK,ONK)
l=area((4.6,1.2,1.4),(3.2,.6,.3),6.5,1.6,3.5*(1+1.6*EM),(1.,.24,.04),False); lamp(l,CG)      # the eyes on the strings and the frets
def room():
    h,w=800,1100; im=bpy.data.images.new('room',w,h,float_buffer=True); z=np.ones((h,w,4),'f4'); z[...,:3]=Q.room(w,h); im.pixels.foreach_set(z[::-1].ravel()); im.pack(); k=bpy.data.materials.new('room'); k.use_nodes=True; nt=k.node_tree; nt.nodes.clear(); n=nt.nodes.new; e=n('ShaderNodeEmission'); t=n('ShaderNodeTexImage'); t.image=im; o_=n('ShaderNodeOutputMaterial'); nt.links.new(t.outputs[0],e.inputs[0]); e.inputs[1].default_value=1.4; nt.links.new(e.outputs[0],o_.inputs[0]); me=bpy.data.meshes.new('room'); me.from_pydata([(-15,-8,17),(15,-8,17),(15,14,17),(-15,14,17)],[],[(0,1,2,3)]); u=me.uv_layers.new(); [setattr(u.data[i],'uv',v) for i,v in enumerate(((0,0),(1,0),(1,1),(0,1)))]; me.materials.append(k); q=put(me,'room'); q.visible_camera=q.visible_diffuse=q.visible_shadow=False
def of_guitar(o):
    while o: 
        if o is GU: return True
        o=o.parent
    return False
if CAP_ONLY: [setattr(o,'visible_camera',False) for o in s.objects if o.type=='MESH' and not (o.parent and o.parent.name=='dialcap')]
if what=='gtr': [setattr(o,'is_holdout',True) for o in s.objects if o.type=='MESH' and not of_guitar(o)]
if what=='mask': [setattr(o,'is_holdout',True) for o in s.objects if o.name.split('.')[0]=='wall']
room(); world((.030,.036,.042),.35)
cam=bpy.data.cameras.new('c'); cam.sensor_width=36; cam.lens=36*DIST/15.; co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co; co.location=(0,-math.sin(TILT)*DIST,math.cos(TILT)*DIST); co.rotation_euler=(TILT,0,0); cam.dof.use_dof=True; cam.dof.focus_distance=DIST-.05; cam.dof.aperture_fstop=5.
r=s.render; r.resolution_x=1500; r.resolution_y=960; r.resolution_percentage=pct; s.cycles.max_bounces=6; s.cycles.glossy_bounces=4; s.cycles.diffuse_bounces=3; s.cycles.transmission_bounces=4; s.cycles.transparent_max_bounces=6; s.cycles.blur_glossy=.4; s.cycles.sample_clamp_indirect=6; s.cycles.use_adaptive_sampling=True; s.cycles.adaptive_threshold=.015; s.cycles.denoising_prefilter='ACCURATE'; s.cycles.denoising_input_passes='RGB_ALBEDO_NORMAL'; suf=''
if len(sys.argv)>8: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960; suf=sys.argv[9] if len(sys.argv)>9 else ''
r.film_transparent=True; r.image_settings.color_mode='RGBA'; r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'; go(out+'/%s%s.exr'%(what,suf),spp)

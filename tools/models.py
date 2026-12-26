# Original scenery models, designed for this project. Writes assets/<name>.mesh (float32 pos3 normal3 colour3 per vertex) and a preview.
import bpy, bmesh, math, random, struct, sys, os
from mathutils import Vector, noise, Matrix
OUT=sys.argv[sys.argv.index('--')+1]
def reset(): bpy.ops.wm.read_factory_settings(use_empty=True)
def mix(a,b,t): t=max(0,min(1,t)); return tuple(a[i]*(1-t)+b[i]*t for i in range(3))
class Model:
    def __init__(s): s.tris=[]
    def add(s,bm,colour,mat=Matrix()):
        bmesh.ops.triangulate(bm,faces=bm.faces[:]); bm.normal_update(); nm=mat.to_3x3().inverted_safe().transposed()
        for f in bm.faces:
            n=(nm@f.normal).normalized(); s.tris.append([(mat@v.co,n,colour(mat@v.co,n)) for v in f.verts])
        bm.free(); return s
    def blob(s,c,r,low,high,rough=.22,seed=0,sq=.85,sub=2):
        bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=sub,radius=1)
        for v in bm.verts:
            k=1+rough*noise.noise(v.co*1.9+Vector((seed*7.1,seed*3.3,seed))); v.co=Vector((v.co.x*r*k,v.co.y*r*k,v.co.z*r*k*sq))
        c=Vector(c); s.add(bm,lambda p,n:mix(low,high,.5+.5*n.z+.12*noise.noise(p*6)),Matrix.Translation(c)); return s
    def cone(s,z,r1,r2,h,col,seg=7,x=0,y=0,tilt=0):
        bm=bmesh.new(); bmesh.ops.create_cone(bm,cap_ends=True,segments=seg,radius1=r1,radius2=r2,depth=h)
        s.add(bm,lambda p,n:mix(tuple(k*.72 for k in col),col,.5+.5*n.z+.25*noise.noise(p*5)),Matrix.Translation((x,y,z+h/2))@Matrix.Rotation(tilt,4,'Y')); return s
    def box(s,c,size,col,rot=0):
        bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1)
        s.add(bm,lambda p,n:mix(tuple(k*.7 for k in col),col,.55+.45*n.z),Matrix.Translation(c)@Matrix.Rotation(rot,4,'Z')@Matrix.Diagonal((*size,1))); return s
    def save(s,name):
        with open(os.path.join(OUT,name+'.mesh'),'wb') as f:
            f.write(struct.pack('<I',len(s.tris)*3))
            for t in s.tris:
                for p,n,c in t: f.write(struct.pack('<9f',p.x,p.z,-p.y,n.x,n.z,-n.y,*c))   # to y-up
        print(name,len(s.tris),'triangles'); return s
BARK=(.36,.23,.16); random.seed(4); M={}
t=Model().cone(0,.17,.10,.75,BARK)
for i,(x,y,z,r) in enumerate([(0,0,1.15,.56),(.33,.10,.95,.38),(-.32,-.06,.98,.40),(.05,-.33,.92,.37),(-.05,.32,.95,.36),(.06,.02,1.55,.38)]): t.blob((x,y,z),r,(.07,.25,.17),(.42,.66,.25),seed=i)
M['tree_round']=t
t=Model().cone(0,.13,.09,.5,BARK)
for i in range(5): t.cone(.38+i*.34,.60-i*.105,.10-i*.015,.52,mix((.07,.27,.23),(.22,.52,.33),i/4),seg=9)
M['tree_pine']=t
t=Model()
for i,(x,y,r) in enumerate([(0,0,.33),(.23,.05,.23),(-.22,.03,.24),(.03,-.2,.22)]): t.blob((x,y,r*.75),r,(.09,.30,.18),(.46,.70,.28),seed=i+9)
M['bush']=t
M['rock']=Model().blob((0,0,.24),.42,(.28,.28,.34),(.68,.66,.64),rough=.5,seed=3,sq=.75,sub=1).blob((.30,-.16,.11),.18,(.30,.30,.36),(.66,.64,.62),rough=.5,seed=5,sub=1)
W=(.78,.62,.42); M['fence']=Model().box((-.38,0,.27),(.12,.12,.54),W).box((.38,0,.27),(.12,.12,.54),W).box((0,0,.38),(1.0,.055,.09),W).box((0,0,.20),(1.0,.055,.09),W)
M['lamp']=Model().cone(0,.13,.10,.12,(.24,.25,.32),8).cone(.12,.045,.04,1.35,(.24,.25,.32),8).box((0,0,1.58),(.20,.20,.24),(1.6,1.25,.70)).cone(1.70,.20,.02,.16,(.24,.25,.32),6)
t=Model()
for i in range(16):
    a=random.random()*6.28; r=random.random()**.5*.40; t.cone(0,.045,.0,.26+.22*random.random(),mix((.16,.44,.19),(.50,.74,.27),random.random()),seg=3,x=math.cos(a)*r,y=math.sin(a)*r,tilt=(random.random()-.5)*.6)
M['grass']=t
t=Model()
for i,c in enumerate([(.95,.55,.45),(.98,.84,.45),(.80,.66,.96),(.96,.95,.92)]):
    x,y=[(-.22,-.18),(.2,-.1),(-.1,.2),(.24,.24)][i]; t.cone(0,.018,.014,.20,(.25,.50,.22),4,x,y).blob((x,y,.24),.075,mix(c,(0,0,0),.25),c,rough=.1,seed=i,sub=1)
M['flowers']=t

# ---- second set: forest, rock, fences and town details (all original designs) ----
def bevbox(self,c,size,col,rot=0,bev=.03,tilt=0,noisy=.16):
    bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1)
    for v in bm.verts: v.co=Vector((v.co.x*size[0],v.co.y*size[1],v.co.z*size[2]))
    bmesh.ops.bevel(bm,geom=bm.edges[:],offset=bev,segments=1,affect='EDGES',profile=.5)
    self.add(bm,lambda p,n:mix(tuple(k*.62 for k in col),col,.5+.45*n.z+noisy*noise.noise(p*7)),Matrix.Translation(c)@Matrix.Rotation(rot,4,'Z')@Matrix.Rotation(tilt,4,'Y')); return self
Model.bevbox=bevbox
def rockwall(seed,w=1.0,h=1.5,depth=.34):
    # a cliff face looking toward -y (south), one tile wide; edges line up so faces tile side by side
    t=Model(); bm=bmesh.new(); nx,nz=7,9; g=[]
    for j in range(nz+1):
        row=[]
        for i in range(nx+1):
            x=-w/2+w*i/nx; z=h*j/nz; edge=min(i,nx-i)/nx
            ledge=.10*(1 if (j*3//nz)%2 else 0)
            n=noise.noise(Vector((x*2.6+seed*5.3,z*2.2,seed*1.7)))*min(1,edge*5)
            y=-depth*(1-z/h)**1.3-ledge*(1-z/h)-.17*n; row.append(bm.verts.new((x,y if j<nz else 0,z)))
        g.append(row)
    for j in range(nz):
        for i in range(nx): bm.faces.new((g[j][i],g[j][i+1],g[j+1][i+1],g[j+1][i]))
    lo,hi=(.27,.18,.17),(.74,.58,.45)
    t.add(bm,lambda p,n:mix(lo,hi,.18+.62*(p.z/h)+.34*n.z+.30*noise.noise(p*3.4)))
    random.seed(seed)
    for _ in range(3):
        r=.09+.10*random.random(); t.blob((random.uniform(-.38,.38),-depth-.05-random.random()*.10,r*.5),r,(.34,.25,.22),(.72,.60,.48),rough=.5,seed=seed+_,sub=1)
    for _ in range(4): t.cone(h-.02,.05,.0,.16+.10*random.random(),(.40,.66,.27),3,random.uniform(-.45,.45),.05,(random.random()-.5)*.8)
    return t
for i in range(3): M['cliff_%d'%i]=rockwall(i+1)
def bank(seed):
    t=Model(); random.seed(seed)
    for i in range(6): r=.115+.05*random.random(); t.blob((-.42+i*.168,-.02+.05*random.random(),r*.55),r,(.30,.19,.15),(.62,.43,.31),rough=.45,seed=seed*9+i,sub=1,sq=1.0)
    for i in range(7): x=-.45+i*.15; t.blob((x,.07,.20),.10,(.16,.42,.20),(.47,.74,.34),rough=.3,seed=seed+i,sub=1,sq=.55)
    for i in range(5): t.cone(.20,.035,.0,.17+.08*random.random(),(.44,.72,.30),3,random.uniform(-.45,.45),.05,(random.random()-.5)*.9)
    return t
for i in range(3): M['ledge_%d'%i]=bank(i+2)
def oak(seed,pal):
    t=Model(); random.seed(seed); t.cone(0,.34,.20,.95,BARK,9)
    for i in range(5):
        a=i*1.257+seed; t.cone(0,.13,.02,.34,BARK,5,math.cos(a)*.27,math.sin(a)*.27,0)
    t.blob((0,0,1.75),.82,*pal,seed=seed,rough=.3)
    for i in range(7):
        a=i*.898+seed*.7; t.blob((math.cos(a)*.74,math.sin(a)*.66,1.38+.18*random.random()),.46+.10*random.random(),*pal,seed=seed*7+i,rough=.3)
    for i in range(4):
        a=i*1.57+seed; t.blob((math.cos(a)*.42,math.sin(a)*.40,2.18+.12*random.random()),.42,*pal,seed=seed*5+i,rough=.3)
    return t
M['oak_0']=oak(1,((.05,.21,.13),(.36,.62,.22))); M['oak_1']=oak(2,((.07,.24,.10),(.50,.68,.22))); M['oak_2']=oak(3,((.04,.20,.17),(.24,.55,.32)))
t=Model(); random.seed(8)
for i in range(6): a=i*1.05; t.blob((math.cos(a)*.21,math.sin(a)*.21,.27),.24,(.08,.28,.15),(.44,.70,.27),seed=i+30,rough=.28)
t.blob((0,0,.45),.29,(.08,.28,.15),(.52,.76,.30),seed=41,rough=.28)
for i in range(5): a=i*1.26+.4; t.blob((math.cos(a)*.34,math.sin(a)*.30,.42),.045,(.8,.45,.45),(1,.78,.74),seed=i,sub=1)
M['hedge']=t
LOG=(.52,.33,.22); CUT=(.90,.74,.52)
def log(t,x,y,h,r=.13):
    t.cone(0,r*1.08,r,h,LOG,9,x,y); t.cone(h,r*.98,r*.80,.035,CUT,9,x,y); t.cone(h+.035,r*.42,r*.40,.008,(.70,.50,.33),7,x,y); return t
t=Model(); log(t,-.25,0,.62); log(t,.25,0,.56); t.bevbox((0,0,.33),(1.0,.07,.08),(.60,.42,.28)); M['posts']=t
STONE=(.74,.76,.82)
def pillar(t,x,y): t.bevbox((x,y,.05),(.27,.27,.10),(.55,.57,.64)).bevbox((x,y,.31),(.19,.19,.46),STONE).bevbox((x,y,.57),(.25,.25,.08),(.88,.90,.94)); return t
t=Model(); pillar(t,-.25,0); pillar(t,.25,0); t.bevbox((0,0,.40),(1.0,.05,.06),(.62,.65,.72),bev=.012).bevbox((0,0,.22),(1.0,.05,.06),(.62,.65,.72),bev=.012); M['rail']=t
t=Model(); t.cone(0,.30,.24,.30,LOG,10).cone(.30,.235,.21,.03,CUT,10).cone(.33,.13,.125,.006,(.70,.50,.33),9).cone(.336,.05,.04,.006,(.62,.42,.28),7)
for i in range(4): a=i*1.57+.5; t.cone(0,.11,.02,.14,LOG,5,math.cos(a)*.26,math.sin(a)*.26)
M['stump']=t
t=Model()
for x,y,h,c in [(0,0,.26,(.88,.34,.28)),(.17,.08,.17,(.93,.62,.30)),(-.14,.10,.14,(.88,.34,.28))]: t.cone(0,.035,.03,h,(.94,.90,.80),6,x,y).cone(h-.02,.13*h/.26+.03,.02,.10,c,8,x,y)
M['mushrooms']=t
t=Model(); random.seed(12)
for i in range(9):
    a=i*.70; L=.30+.12*random.random()
    for k in range(4):
        u=(k+.5)/4; t.bevbox((math.cos(a)*L*u,math.sin(a)*L*u,.10+.22*math.sin(u*2.6)),(L/3.4,.10*(1.1-u),.015),mix((.14,.40,.18),(.46,.72,.28),u),rot=a,bev=.004)
M['fern']=t
t=Model(); random.seed(14)
for i in range(7): r=.035+.05*random.random(); t.blob((random.uniform(-.4,.4),random.uniform(-.4,.4),r*.4),r,(.42,.40,.42),(.80,.77,.72),rough=.4,seed=i,sub=1,sq=.7)
M['pebbles']=t
t=Model().blob((0,0,.30),.44,(.30,.30,.36),(.76,.74,.72),rough=.42,seed=21,sq=.80,sub=2).blob((.26,-.20,.13),.19,(.32,.32,.38),(.74,.72,.70),rough=.45,seed=22,sub=1).blob((-.28,-.18,.10),.15,(.32,.32,.38),(.74,.72,.70),rough=.45,seed=23,sub=1)
M['boulder']=t
t=Model()
for i in range(6): a=i*1.05; r=.30 if i%2 else .16; t.cone(.0,.13,.12,.018,(.26,.56,.30),9,math.cos(a)*r,math.sin(a)*r)
t.blob((.12,.1,.07),.07,(.90,.55,.66),(1,.86,.90),seed=1,sub=1); M['lily']=t
IRON=(.20,.22,.30); t=Model()
t.cone(0,.17,.14,.10,IRON,8).cone(.10,.09,.06,.14,IRON,8).cone(.24,.042,.036,1.42,IRON,8).cone(.86,.062,.062,.05,IRON,8)
t.bevbox((0,0,1.68),(.34,.05,.045),IRON,bev=.01).bevbox((0,0,1.68),(.05,.34,.045),IRON,bev=.01)
t.bevbox((0,0,1.86),(.21,.21,.26),(3.2,2.4,1.25),bev=.02,noisy=0)
for x in(-.11,.11):
    for y in(-.11,.11): t.bevbox((x,y,1.86),(.028,.028,.30),IRON,bev=.005)
t.cone(2.00,.21,.03,.16,IRON,8).cone(2.14,.028,.028,.08,IRON,6); M['streetlamp']=t
t=Model().bevbox((0,-.02,.27),(.92,.30,.05),(.72,.50,.32)).bevbox((0,.14,.48),(.92,.05,.20),(.72,.50,.32))
for x in(-.36,.36): t.bevbox((x,0,.13),(.07,.28,.26),IRON,bev=.01)
M['bench']=t

# ---- battle arenas and scenery dressing (original designs) ----
def disc(self,z,r,col,edge,seg=40,h=.10,wob=.05,seed=0):
    bm=bmesh.new(); top=[];bot=[]
    for i in range(seg):
        a=i*2*math.pi/seg; k=r*(1+wob*noise.noise(Vector((math.cos(a)*2+seed,math.sin(a)*2,seed)))); top.append(bm.verts.new((math.cos(a)*k*.94,math.sin(a)*k*.94,z+h))); bot.append(bm.verts.new((math.cos(a)*k,math.sin(a)*k,z)))
    c=bm.verts.new((0,0,z+h*1.05))
    for i in range(seg): j=(i+1)%seg; bm.faces.new((top[i],top[j],c)); bm.faces.new((bot[i],bot[j],top[j],top[i]))
    self.add(bm,lambda p,n:mix(edge,col,(.25 if n.z<.6 else .85)+.35*noise.noise(p*2.4))); return self
Model.disc=disc
def stage(col,edge,seed):
    t=Model().disc(0,1.55,col,edge,seed=seed); random.seed(seed)
    for i in range(16): a=i*.3927+random.random()*.2; r=.07+.07*random.random(); t.blob((math.cos(a)*1.56,math.sin(a)*1.56,r*.5),r,mix(edge,(0,0,0),.2),mix(edge,(1,1,1),.35),rough=.45,seed=seed*3+i,sub=1)
    return t
t=stage((.52,.74,.34),(.44,.33,.24),1); random.seed(3)
for i in range(26): a=random.random()*6.28; t.cone(.05,.04,0,.18+.14*random.random(),mix((.24,.52,.22),(.60,.80,.34),random.random()),3,math.cos(a)*1.45,math.sin(a)*1.45,(random.random()-.5)*.7)
M['stage_field']=t; M['stage_forest']=stage((.34,.50,.25),(.30,.23,.18),2); M['stage_rock']=stage((.70,.60,.50),(.50,.42,.38),4)
t=Model().disc(0,1.55,(.84,.86,.92),(.42,.46,.60),wob=0,seg=48).disc(.10,1.22,(.60,.68,.84),(.88,.90,.96),wob=0,seg=48,h=.03).disc(.13,1.10,(.86,.88,.94),(.60,.68,.84),wob=0,seg=48,h=.02); M['stage_hall']=t
def hill(seed,lo,hi,w=9,h=3.4):
    t=Model(); bm=bmesh.new(); n=16;m=9;g=[]
    for j in range(m+1):
        row=[]
        for i in range(n+1):
            x=(i/n-.5)*w; y=(j/m-.5)*w*.55; f=max(0,1-(x/(w*.5))**2)*max(0,1-(y/(w*.275))**2); row.append(bm.verts.new((x,y,h*f**.8*(1+.45*noise.noise(Vector((x*.55+seed*3,y*.6,seed)))))))
        g.append(row)
    for j in range(m):
        for i in range(n): bm.faces.new((g[j][i],g[j][i+1],g[j+1][i+1],g[j+1][i]))
    t.add(bm,lambda p,k:mix(lo,hi,p.z/h*.75+.25*k.z+.25*noise.noise(p*.9))); return t
M['hill_0']=hill(1,(.24,.47,.27),(.62,.80,.40)); M['hill_1']=hill(2,(.22,.44,.33),(.55,.76,.46),w=11,h=4.2)
def peak(seed):
    t=Model(); bm=bmesh.new(); seg=11; rings=[]
    for j,(r,z) in enumerate([(2.7,0),(2.0,1.4),(1.35,2.9),(.7,4.3),(.12,5.4)]):
        rings.append([bm.verts.new((math.cos(i*6.2832/seg)*r*(1+.40*noise.noise(Vector((i*1.7,j*1.3,seed)))),math.sin(i*6.2832/seg)*r*.8*(1+.40*noise.noise(Vector((i*1.1,j*2.3,seed+4)))),z+(.35*noise.noise(Vector((i*2.1,j*.7,seed+9))) if j else 0))) for i in range(seg)])
    for j in range(4):
        for i in range(seg): k=(i+1)%seg; bm.faces.new((rings[j][i],rings[j][k],rings[j+1][k],rings[j+1][i]))
    bm.faces.new(rings[-1])
    t.add(bm,lambda p,n:(.95,.97,1.0) if p.z+.7*noise.noise(p*1.3)>3.5 else mix((.36,.38,.52),(.68,.66,.74),p.z/4+.3*n.z)); return t
M['peak_0']=peak(1); M['peak_1']=peak(5)
t=Model()
for i,(x,z,r) in enumerate([(0,.35,.62),(.65,.22,.46),(-.66,.24,.48),(1.12,.12,.28),(-1.15,.13,.30),(.25,.55,.42)]): t.blob((x,0,z),r,(.80,.85,.94),(1,1,1),rough=.16,seed=i+60,sq=.7)
M['cloud']=t
PLANK=(.66,.46,.30)
t=Model().cone(0,.24,.29,.30,PLANK,12).cone(.30,.29,.24,.30,PLANK,12).cone(.10,.285,.295,.05,IRON,12).cone(.44,.295,.285,.05,IRON,12).cone(.60,.20,.20,.01,(.50,.34,.22),12); M['barrel']=t
t=Model().bevbox((0,0,.26),(.50,.50,.50),PLANK)
for z in(.05,.47):
    for a in(0,1): t.bevbox((0,(-.255 if a else .255),z),(.54,.035,.09),(.52,.35,.22),bev=.008).bevbox(((-.255 if a else .255),0,z),(.035,.54,.09),(.52,.35,.22),bev=.008)
M['crate']=t
t=Model().cone(0,.20,.25,.30,(.80,.47,.34),10).cone(.30,.27,.27,.05,(.88,.56,.42),10).cone(.345,.22,.22,.01,(.30,.21,.16),10)
random.seed(6)
for i in range(9): a=i*.70; t.bevbox((math.cos(a)*.15,math.sin(a)*.15,.58),(.10,.035,.50),mix((.14,.42,.22),(.42,.72,.34),random.random()),rot=a,tilt=.45,bev=.006)
M['planter']=t
t=Model().cone(0,.07,.06,2.5,(.80,.66,.36),8).cone(2.5,.10,.02,.16,(.95,.80,.42),8).bevbox((0,-.07,2.28),(.86,.05,.05),(.80,.66,.36),bev=.01)
for i in range(5): t.bevbox((0,-.08,2.12-i*.26),(.72-.015*i*i,.03,.27),mix((.20,.42,.62),(.34,.62,.80),i/4),bev=.004)
t.bevbox((0,-.105,1.70),(.22,.02,.22),(.96,.86,.52),rot=0,tilt=.785,bev=.004); M['banner']=t
t=Model().cone(0,.26,.24,.14,(.76,.77,.84),10).cone(.14,.17,.16,2.5,(.86,.87,.93),10).cone(2.64,.22,.28,.16,(.76,.77,.84),10); M['column']=t
random.seed(17); t=Model()
for i in range(7): x=random.uniform(-.3,.3); y=random.uniform(-.15,.15); h=.5+.4*random.random(); t.cone(0,.022,.016,h,(.36,.58,.28),4,x,y,(random.random()-.5)*.2)
for x,y,h in [(-.2,0,.72),(.12,.08,.84),(.26,-.06,.62)]: t.cone(0,.018,.016,h,(.36,.58,.28),4,x,y).cone(h,.045,.04,.17,(.46,.30,.20),7,x,y)
M['reeds']=t

# ---- third set: chiselled rocks and soft leafy foliage; replaces the first versions ----
def chisel(self,c,size,lo,hi,seed,pts=17,bev=.05,moss=None):
    random.seed(seed); bm=bmesh.new()
    for i in range(pts):
        z=1-2*(i+.5)/pts; a=i*2.39996+random.uniform(-.35,.35); r=math.sqrt(max(0,1-z*z)); k=random.uniform(.84,1.10)
        bm.verts.new((math.cos(a)*r*k*size[0],math.sin(a)*r*k*size[1],max(-.35,z*k)*size[2]))
    h=bmesh.ops.convex_hull(bm,input=bm.verts[:]); bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS')
    bmesh.ops.dissolve_limit(bm,angle_limit=.22,verts=bm.verts[:],edges=bm.edges[:])
    before=set(f.index for f in bm.faces); big=max(f.calc_area() for f in bm.faces)
    bmesh.ops.bevel(bm,geom=bm.edges[:],offset=bev*min(size),segments=1,affect='EDGES',profile=.6)
    bm.normal_update(); C=Vector(c); edge=[(f.calc_center_median(),f.calc_area()) for f in bm.faces]; small=[p+C for p,ar in edge if ar<big*.10]
    def col(p,n):
        t=.20+.42*max(0,n.z)+.22*(p.z-c[2])/size[2]+.10*noise.noise(p*2.2)
        if small and min((q-p).length for q in small)<bev*min(size)*1.1: t+=.20
        k=mix(lo,hi,t)
        return mix(k,moss,max(0,min(1,(n.z-.55)*2.2+noise.noise(p*3.1)))) if moss else k
    self.add(bm,col,Matrix.Translation(C)); return self
Model.chisel=chisel
def foliage(self,c,r,low,high,seed,leaves=46,leaf=.15,sq=.86):
    # smooth dark core plus outward-facing leaf shapes that share the core's round shading
    C=Vector(c); random.seed(seed); bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=2,radius=1)
    for v in bm.verts: k=1+.16*noise.noise(v.co*2+Vector((seed,seed*2.1,0))); v.co=Vector((v.co.x*r*k,v.co.y*r*k,v.co.z*r*k*sq))*.93
    bmesh.ops.triangulate(bm,faces=bm.faces[:])
    shade=lambda p,n:mix(low,high,.42+.46*n.z+.16*noise.noise(p*2.7))
    for f in bm.faces:
        self.tris.append([(v.co+C,v.co.normalized(),mix(low,shade(v.co+C,v.co.normalized()),.62)) for v in f.verts])
    bm.free()
    for i in range(leaves):
        z=1-1.72*(i+.5)/leaves; a=i*2.39996+random.random()*.6; q=math.sqrt(max(0,1-z*z)); n=Vector((math.cos(a)*q,math.sin(a)*q,z)); p=C+Vector((n.x*r,n.y*r,n.z*r*sq))
        t=n.cross(Vector((random.random()-.5,random.random()-.5,1.1))).normalized(); b=n.cross(t).normalized(); L=leaf*random.uniform(.75,1.3); up=n*L*.42
        col=mix(shade(p,n),high,random.uniform(0,.38)); dark=mix(low,col,.55); N=(n+Vector((0,0,.25))).normalized()
        v0,v1,v2,v3=p-b*L,p+t*L*.55+up*.5,p+b*L*1.05+up,p-t*L*.55+up*.5
        self.tris.append([(v0,N,dark),(v1,N,col),(v2,N,mix(col,(1,1,.75),.10))]); self.tris.append([(v0,N,dark),(v2,N,mix(col,(1,1,.75),.10)),(v3,N,col)])
    return self
Model.foliage=foliage
def leafy(seed,lo,hi,scale=1,trunk=.95):
    t=Model(); t.cone(0,.30*scale,.16*scale,trunk*scale,BARK,9)
    for i in range(5): a=i*1.257+seed; t.cone(0,.12*scale,.02,.30*scale,BARK,5,math.cos(a)*.24*scale,math.sin(a)*.24*scale)
    S=scale; t.foliage((0,0,(trunk+.74)*S),.78*S,lo,hi,seed*11,64,.19*S)
    for i in range(6): a=i*1.047+seed*.7; t.foliage((math.cos(a)*.68*S,math.sin(a)*.60*S,(trunk+.42+.16*((i*7+seed)%3)/2)*S),.50*S,lo,hi,seed*13+i,34,.17*S)
    for i in range(3): a=i*2.09+seed; t.foliage((math.cos(a)*.34*S,math.sin(a)*.32*S,(trunk+1.16)*S),.44*S,lo,hi,seed*17+i,30,.16*S)
    return t
M['oak_0']=leafy(1,(.07,.22,.13),(.43,.62,.22)); M['oak_1']=leafy(2,(.10,.25,.11),(.56,.67,.23)); M['oak_2']=leafy(3,(.05,.20,.15),(.31,.55,.27))
M['tree_round']=leafy(5,(.08,.25,.13),(.50,.66,.24),.66,1.0)
t=Model().cone(0,.15,.10,.5,BARK,8)
for lv in range(6):
    z=.40+lv*.29; r=.66-lv*.102; n=13-lv
    t.cone(z+.02,r*.70,.05,.46,(.10,.27,.18),10)
    for i in range(n):
        a=i*6.2832/n+lv*.41; d=Vector((math.cos(a),math.sin(a),0)); s=Vector((-d.y,d.x,0)); top=Vector((0,0,z+.40)); tip=d*r*(1+.10*math.sin(i*2.7+lv))+Vector((0,0,z-.04)); w=s*r*.33; N=(d*.75+Vector((0,0,.75))).normalized()
        lo,hi=(.08,.25,.17),mix((.22,.47,.25),(.42,.63,.30),lv/6+.12*math.sin(i*3.1)); mid=d*r*.62+Vector((0,0,z+.10))
        t.tris.append([(top,N,lo),(mid-w,N,mix(lo,hi,.55)),(tip,N,hi)]); t.tris.append([(top,N,lo),(tip,N,hi),(mid+w,N,mix(lo,hi,.55))])
t.cone(1.98,.17,.004,.52,(.30,.55,.28),8)
M['tree_pine']=t
t=Model()
for i,(x,y,r) in enumerate([(0,0,.31),(.23,.05,.22),(-.22,.03,.23),(.03,-.2,.21)]): t.foliage((x,y,r*.72),r,(.08,.25,.14),(.48,.66,.26),40+i,26,.10)
M['bush']=t
t=Model()
for i in range(6): a=i*1.05; t.foliage((math.cos(a)*.20,math.sin(a)*.20,.27),.25,(.08,.25,.14),(.45,.65,.26),50+i,24,.095)
t.foliage((0,0,.44),.29,(.08,.25,.14),(.52,.70,.28),59,34,.10); M['hedge']=t
G0,G1=(.27,.28,.34),(.80,.78,.75); MOSS=(.40,.56,.25)
M['boulder']=Model().chisel((0,.02,.27),(.43,.38,.40),G0,G1,3).chisel((.31,-.20,.10),(.16,.14,.14),G0,G1,7,11).chisel((-.32,-.17,.08),(.12,.12,.11),G0,G1,9,10)
M['rock']=Model().chisel((0,0,.17),(.36,.30,.26),G0,G1,12,15,moss=MOSS).chisel((.30,-.13,.08),(.14,.13,.12),G0,G1,15,10)
t=Model(); random.seed(14)
P=[(random.uniform(-.4,.4),random.uniform(-.4,.4),random.uniform(.035,.085)) for _ in range(7)]
for i,(x,y,r) in enumerate(P): t.chisel((x,y,r*.35),(r,r*.85,r*.7),(.40,.38,.38),(.82,.79,.73),70+i,9,.10)
M['pebbles']=t
def cliff2(seed,h=1.5,plants=True):
    t=Model(); lo,hi=(.29,.24,.25),(.74,.65,.55); random.seed(seed*77)
    bm=bmesh.new(); vs=[bm.verts.new(p) for p in [(-.5,-.10,0),(.5,-.10,0),(.5,-.02,h),(-.5,-.02,h)]]; bm.faces.new(vs); t.add(bm,lambda p,n:mix((.22,.18,.19),(.40,.33,.31),p.z/h))
    slabs={1:[(-.24,.62,.58,1.30),(.27,.44,.50,.92),(.30,1.16,.42,.66),(-.05,.16,.40,.42)],2:[(-.30,.40,.42,.86),(.14,.66,.66,1.36),(-.30,1.08,.46,.78),(.40,.18,.30,.44)],3:[(-.02,.36,.86,.76),(-.27,1.02,.52,.92),(.27,.98,.54,1.00),(.40,.30,.26,.60)]}[seed]
    for j,(x,z,w,hh) in enumerate(slabs):
        w=min(w,2*(.5-abs(x))+.10); t.chisel((x,-.06-.10*(1-z/h),z),(w*.60,.25+.06*(1-z/h),hh*.58),lo,mix(hi,(.84,.76,.66),random.random()*.5),seed*31+j*7,14,.07)
    for i in range(3): r=random.uniform(.06,.13); t.chisel((random.uniform(-.4,.4),-.40,r*.4),(r,r*.9,r*.8),lo,hi,seed*41+i,9,.09)
    for i in range(3 if plants else 0): t.foliage((random.uniform(-.38,.38),-.04,h-.02),.10,(.12,.30,.13),(.50,.66,.27),seed*51+i,10,.08)
    return t
for i in range(3): M['cliff_%d'%i]=cliff2(i+1); M['crag_%d'%i]=cliff2(i+1,plants=False)
def bank2(seed):
    # a few stones half sunk in the earth face, small roots and an overhanging leafy lip; the bank itself is terrain built in the engine
    t=Model(); random.seed(seed*5+1); lo,hi=(.34,.31,.33),(.80,.74,.66)
    sets={2:[(-.20,.13,.17,.20),(.02,.06,.11,.10),(.30,.18,.09,.09)],3:[(.12,.12,.21,.18),(-.26,.08,.10,.11),(-.12,.04,.07,.06)],4:[(-.05,.20,.10,.10),(.24,.09,.15,.14),(-.32,.05,.08,.08)]}[seed]
    for j,(x,z,w,h) in enumerate(sets): t.chisel((x,.02,z),(w,.10+.05*w,h),lo,hi,seed*61+j,13,.09,moss=(.42,.57,.26) if j==0 else None)
    for i in range(3):
        x=random.uniform(-.38,.38); p=Vector((x,-.03,.36))
        for k in range(4):
            q=p+Vector((random.uniform(-.05,.05),random.uniform(-.03,.0),-.06)); w=Vector((.013*(1-k*.2),0,0)); N=Vector((0,-1,.3)).normalized(); c=(.33,.22,.16); t.tris.append([(p-w,N,c),(p+w,N,c),(q+w*.7,N,c)]); t.tris.append([(p-w,N,c),(q+w*.7,N,c),(q-w*.7,N,c)]); p=q
    return t
for i in range(3): M['ledge_%d'%i]=bank2(i+2)

# ---- fourth set: small things that fill empty ground ----
def petal(t,c,n,r,col,mid,seed,k=5):
    n=Vector(n).normalized(); u=n.cross(Vector((0,1,.2))).normalized(); v=n.cross(u); C=Vector(c)
    for i in range(k):
        a=i*6.2832/k+seed; b=a+.62; m=(a+b)/2; p=C+u*math.cos(a)*r*.75+v*math.sin(a)*r*.75; q=C+u*math.cos(b)*r*.75+v*math.sin(b)*r*.75; e=C+(u*math.cos(m)+v*math.sin(m))*r+n*.012
        t.tris.append([(C,n,mix(col,mid,.35)),(p,n,col),(e,n,col)]); t.tris.append([(C,n,mix(col,mid,.35)),(e,n,col),(q,n,col)])
    for i in range(4):
        a=i*1.5708; t.tris.append([(C+n*.02,n,mid),(C+n*.012+(u*math.cos(a)+v*math.sin(a))*r*.3,n,mid),(C+n*.012+(u*math.cos(a+1.58)+v*math.sin(a+1.58))*r*.3,n,mid)])
def flowerpatch(col,mid,seed,n=9):
    t=Model(); random.seed(seed)
    for i in range(n):
        x,y=random.uniform(-.40,.40),random.uniform(-.38,.38); h=random.uniform(.13,.25); l=Vector((random.uniform(-.05,.05),random.uniform(-.05,.02),h)); w=Vector((.010,0,0)); N=Vector((0,-.4,1)).normalized(); b=Vector((x,y,0)); g=(.24,.45,.18)
        t.tris.append([(b-w,N,g),(b+w,N,g),(b+l,N,(.42,.62,.26))])
        for s_ in (-1,1): t.tris.append([(b+l*.2,N,g),(b+l*.45+Vector((s_*.05,-.01,0)),N,(.40,.62,.25)),(b+l*.55,N,g)])
        petal(t,b+l,(random.uniform(-.3,.3),-.55,1),random.uniform(.045,.070),mix(col,(1,1,1),random.random()*.25),mid,i)
    return t
M['bloom_0']=flowerpatch((.95,.94,.90),(.96,.74,.20),1); M['bloom_1']=flowerpatch((.98,.80,.28),(.82,.46,.14),2); M['bloom_2']=flowerpatch((.58,.52,.90),(.96,.88,.45),3); M['bloom_3']=flowerpatch((.95,.55,.62),(.98,.86,.52),4)
t=Model(); random.seed(8)
for i in range(16):
    c=Vector((random.uniform(-.4,.4),random.uniform(-.38,.38),random.uniform(.02,.05))); N=Vector((random.uniform(-.2,.2),-.2,1)).normalized(); r=random.uniform(.035,.055)
    for k in range(3):
        a=k*2.094+i; e=c+Vector((math.cos(a)*r,math.sin(a)*r,0)); w=Vector((-math.sin(a),math.cos(a),0))*r*.55; t.tris.append([(c,N,(.22,.44,.20)),(e-w,N,(.38,.62,.28)),(e+w,N,(.44,.68,.30))])
M['clover']=t
def tube(t,a,b,r1,r2,c1,c2,seg=9,end=None):
    a,b=Vector(a),Vector(b); d=(b-a).normalized(); u=d.cross(Vector((0,.3,1))).normalized(); v=d.cross(u)
    for i in range(seg):
        A,B=i*6.2832/seg,(i+1)*6.2832/seg; na=u*math.cos(A)+v*math.sin(A); nb=u*math.cos(B)+v*math.sin(B); ca,cb=mix(c1,c2,.5+.5*na.z),mix(c1,c2,.5+.5*nb.z)
        t.tris.append([(a+na*r1,na,ca),(a+nb*r1,nb,cb),(b+nb*r2,nb,cb)]); t.tris.append([(a+na*r1,na,ca),(b+nb*r2,nb,cb),(b+na*r2,na,ca)])
        if end: t.tris.append([(a,-d,end),(a+nb*r1,-d,mix(end,c1,.35)),(a+na*r1,-d,mix(end,c1,.35))]); t.tris.append([(b,d,end),(b+na*r2,d,mix(end,c1,.35)),(b+nb*r2,d,mix(end,c1,.35))])
t=Model(); tube(t,(-.62,.05,.17),(.60,-.06,.16),.18,.15,(.26,.17,.13),(.56,.40,.28),11,(.80,.64,.44)); tube(t,(.12,-.02,.28),(.22,-.10,.48),.055,.035,(.26,.17,.13),(.56,.40,.28),6,(.80,.64,.44))
for i,(x,r) in enumerate([(-.30,.13),(.02,.10),(.36,.11)]): t.blob((x,.02-.02*i,.30),r,(.20,.36,.16),(.48,.64,.28),seed=i+80,sq=.38,sub=2)
t.chisel((-.5,-.24,.05),(.10,.09,.08),G0,G1,91,9); M['log']=t
t=Model()
for r,row in enumerate([5,4,3]):
    for i in range(row): tube(t,(-.30+.0,.0,0) if False else ((i-(row-1)/2)*.17,-.22,.085+r*.145),((i-(row-1)/2)*.17,.22,.085+r*.145),.082,.082,(.30,.20,.15),(.58,.41,.28),8,mix((.84,.68,.46),(.74,.55,.36),((i*3+r)%4)/3))
M['woodpile']=t
t=Model().box((0,0,.12),(.86,.24,.22),(.62,.42,.28)).box((0,0,.235),(.92,.29,.035),(.74,.53,.36)).box((0,0,.25),(.80,.20,.03),(.30,.21,.16)); random.seed(12)
for i in range(11):
    x=-.36+i*.072; h=random.uniform(.10,.20); t.foliage((x,random.uniform(-.04,.05),.29),.075,(.14,.34,.15),(.46,.66,.28),200+i,7,.055); petal(t,(x,random.uniform(-.09,-.03),.30+h*.6),(random.uniform(-.2,.2),-.8,.7),.055,[(.95,.55,.60),(.98,.94,.88),(.98,.80,.34)][i%3],(.96,.80,.30),i)
M['flowerbox']=t
def spire(seed,lo,hi,n=5,glow=0):
    t=Model(); random.seed(seed)
    for i in range(n):
        x,y=(0,0) if i==0 else (random.uniform(-.30,.30),random.uniform(-.24,.24)); h=.95 if i==0 else random.uniform(.28,.62); r=.19 if i==0 else random.uniform(.08,.13); z=0
        for k in range(4):
            f=1-k/4; hh=h*.34; bm=bmesh.new(); bmesh.ops.create_cone(bm,cap_ends=True,segments=7,radius1=r*(f*.92+.10),radius2=r*max(.03,(f-.25)*.92+.05),depth=hh); t.add(bm,lambda p,n:mix(lo,hi,.35+.4*n.z+.35*p.z/h+.15*noise.noise(p*5)),Matrix.Translation((x+random.uniform(-.012,.012),y,z+hh/2))@Matrix.Rotation(random.random()*2,4,'Z')); z+=hh*.74
    for i in range(3): r=random.uniform(.05,.09); t.chisel((random.uniform(-.38,.38),random.uniform(-.34,.1),r*.4),(r,r,r*.8),lo,hi,seed*7+i,9,.09)
    return t
M['spire_0']=spire(1,(.25,.20,.22),(.72,.60,.54)); M['spire_1']=spire(4,(.25,.20,.22),(.72,.60,.54),4)
t=Model(); random.seed(21)
for i in range(6):
    a=random.uniform(-.5,.5); b=random.uniform(-.35,.35); h=random.uniform(.22,.52); r=.055+.05*h; o=Vector((random.uniform(-.17,.17),random.uniform(-.12,.12),0)); ax=(Matrix.Rotation(a,3,'Y')@Matrix.Rotation(b,3,'X'))@Vector((0,0,1)); u=ax.cross(Vector((0,1,.1))).normalized(); v=ax.cross(u); m,tip=o+ax*h*.72,o+ax*h
    for k in range(6):
        A,B=k*1.0472,(k+1)*1.0472; p=lambda q,c:c+(u*math.cos(q)+v*math.sin(q))*r; n=(u*math.cos((A+B)/2)+v*math.sin((A+B)/2)); lo,hi=(.22,.42,.62),mix((.55,.86,.95),(.85,.98,1),(k%3)/2)
        t.tris.append([(p(A,o),n,lo),(p(B,o),n,lo),(p(B,m),n,hi)]); t.tris.append([(p(A,o),n,lo),(p(B,m),n,hi),(p(A,m),n,hi)]); t.tris.append([(p(A,m),n,hi),(p(B,m),n,hi),(tip,(n+ax).normalized(),(.92,1,1))])
M['crystal']=t
reset()
for k,m in M.items(): m.save(k)
mat=bpy.data.materials.new('v'); mat.use_nodes=True; nt=mat.node_tree; b=next(n for n in nt.nodes if n.type=='BSDF_PRINCIPLED'); a=nt.nodes.new('ShaderNodeVertexColor'); a.layer_name='Col'; nt.links.new(a.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.9
for i,(k,m) in enumerate(M.items()):
    me=bpy.data.meshes.new(k); me.from_pydata([p for t in m.tris for p,_,_ in t],[],[(j*3,j*3+1,j*3+2) for j in range(len(m.tris))]); ca=me.color_attributes.new('Col','FLOAT_COLOR','CORNER')
    for j,c in enumerate([c for t in m.tris for _,_,c in t]): ca.data[j].color=(*c,1)
    me.materials.append(mat); o=bpy.data.objects.new(k,me); o.location=((i%9)*2.9-11.6,-(i//9)*3.6+7.0,0); bpy.context.collection.objects.link(o)
bpy.ops.mesh.primitive_plane_add(size=60); g=bpy.data.materials.new('g'); g.use_nodes=True; next(n for n in g.node_tree.nodes if n.type=='BSDF_PRINCIPLED').inputs['Base Color'].default_value=(.30,.42,.20,1); bpy.context.object.data.materials.append(g)
bpy.ops.object.light_add(type='SUN',rotation=(.75,.25,.6)); bpy.context.object.data.energy=3.6; bpy.context.object.data.color=(1,.88,.70)
sc=bpy.context.scene; sc.world=bpy.data.worlds.new('w'); sc.world.use_nodes=True
bg=next((n for n in sc.world.node_tree.nodes if n.type=='BACKGROUND'),None)
if bg: bg.inputs[0].default_value=(.45,.58,.80,1); bg.inputs[1].default_value=.6
bpy.ops.object.camera_add(location=(0,-27,21.5),rotation=(.90,0,0)); sc.camera=bpy.context.object; sc.camera.data.lens=42
for e in ('BLENDER_EEVEE','BLENDER_EEVEE_NEXT','CYCLES'):
    try: sc.render.engine=e; break
    except TypeError: pass
sc.render.resolution_x,sc.render.resolution_y=1700,1050; sc.render.filepath=os.path.join(OUT,'..','shots','models.png'); sc.view_settings.view_transform='Standard'; bpy.ops.render.render(write_still=True)

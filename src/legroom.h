// Room for the fight with a creature of which there is only one. They stand in narrow places: rocks, water and walls all round.
// With its cry its element takes the ground over, outwards from where it stands: ice, lava, current, flowers, water, rock, steel; or the stones of the
// place tear loose, whirl round it and hang in the air. The edge bursts one place after the other, and behind it something like a crown rises.
// It uses the ground of the gym leaders (arena.h). HD_LEGROOM=0 leaves the place as it is. Included by realtime.h after legend.h.
static bool legRooms(){return ar.on&&ar.who==LEAD_ELEMENT;}
static float legHash(int i,int k){return rnd(i,k,331);}
static const float LEG_SPREAD=6.2f;   // squares a second

// a point of rock, ice or torn metal: five sides that lean together
static void legSpike(Mesh&m,V3 p,float r,float h,V3 lean,V3 c,float turn,float top=.12f){
  V3 a[5],b[5];
  for(int i=0;i<5;i++){const float w=turn+i*1.2566f;a[i]=p+V3{std::cos(w)*r,-.05f,std::sin(w)*r};b[i]=p+V3{std::cos(w)*r*top,h*(.92f+.08f*std::cos(w)),std::sin(w)*r*top}+lean*h;}
  for(int i=0;i<5;i++){const int j=(i+1)%5;const float w=turn+(i+.5f)*1.2566f,s=.62f+.38f*std::max(0.f,.35f*std::cos(w)+.80f*std::sin(w)+.25f);flat(m,a[j],a[i],b[i],b[j],c*s);}
  flat(m,b[4],b[2],b[1],b[0],c*1.15f);flat(m,b[4],b[3],b[2],b[2],c*1.15f);
}
// a rough stone of 80 faces round the middle p
static void legStone(Mesh&m,V3 p,float r,int seed,V3 c){
  static std::vector<V3> F;
  if(F.empty()){
    const float g=1.618f;const V3 v[12]={{-1,g,0},{1,g,0},{-1,-g,0},{1,-g,0},{0,-1,g},{0,1,g},{0,-1,-g},{0,1,-g},{g,0,-1},{g,0,1},{-g,0,-1},{-g,0,1}};
    static const int T[60]={0,11,5,0,5,1,0,1,7,0,7,10,0,10,11,1,5,9,5,11,4,11,10,2,10,7,6,7,1,8,3,9,4,3,4,2,3,2,6,3,6,8,3,8,9,4,9,5,2,4,11,6,2,10,8,6,7,9,8,1};
    for(int i=0;i<60;i+=3){const V3 a=norm(v[T[i]]),b=norm(v[T[i+1]]),d=norm(v[T[i+2]]),ab=norm(a+b),bd=norm(b+d),da=norm(d+a);for(V3 q:{a,ab,da,ab,b,bd,da,bd,d,ab,bd,da})F.push_back(q);}
  }
  auto at=[&](V3 d){const int k=(int)std::lround(d.x*50)*7+(int)std::lround(d.y*50)*131+(int)std::lround(d.z*50)*1009;const float q=r*(.78f+.40f*rnd(k,seed,335));return p+V3{d.x*q*1.12f,d.y*q*.84f,d.z*q*.92f};};
  for(size_t i=0;i<F.size();i+=3){flat(m,at(F[i]),at(F[i+1]),at(F[i+2]),at(F[i+2]),c*(.94f+.12f*rnd((int)i,seed,336)));m.resize(m.size()-3);}   // the second half of the square is empty
}

// ---------- the ground, one square of an eighth after the other, nearest first ----------
// how near a point is to a crack: the second nearest seed less the nearest
static float legCrack(float x,float z,float size,int k){
  x/=size;z/=size;const int X=(int)std::floor(x),Z=(int)std::floor(z);float a=9,b=9;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){const float d=std::hypot(X+i+.15f+.7f*rnd(X+i,Z+j,k)-x,Z+j+.15f+.7f*rnd(X+i,Z+j,k+1)-z);if(d<a){b=a;a=d;}else if(d<b)b=d;}
  return (b-a)*size;
}
static struct{std::vector<float> reach;GLuint vao=0,vbo=0;std::vector<V3> rim,crown;}legFloor;   // reach: how far from it each square of the mesh lies
static bool legTile(int way,float cx,float cz,int i,int j,float d,float rim,V3&c,bool&lit){
  const float n=gymNoise(cx*.55f,cz*.7f,3),s=rnd(i,j,332);lit=false;
  if(rim<.20f*n+.10f*s)return false;
  switch(way){
    case WAY_ICE:{   // large clear fields, white lines where it has cracked, frost at the edge
      const float w=legCrack(cx,cz,1.9f,341);const bool streak=(((i+j*2)%37)+37)%37<3&&n>.52f;
      c=w<.055f?V3{.93f,.97f,1.f}:rim<.45f+.25f*s?V3{.80f,.90f,.97f}:streak?V3{.74f,.88f,.97f}:n>.55f?V3{.47f,.70f,.88f}:n>.34f?V3{.40f,.63f,.84f}:V3{.34f,.56f,.79f};c=c*(.97f+.05f*s);return true;}
    case WAY_LAVA:{   // rock that has just gone solid, still open in the cracks
      const float w=legCrack(cx,cz,2.15f,351);if(w<.085f&&n>.36f){lit=true;c=w<.045f?V3{2.1f,1.05f,.20f}:V3{1.35f,.36f,.05f};return true;}
      c=(w<.2f?V3{.52f,.27f,.18f}:n>.5f?V3{.43f,.34f,.32f}:V3{.36f,.28f,.27f})*(.92f+.16f*s);return true;}
    case WAY_BOLT:{   // burnt where it stood, and current running outwards in the floor
      const float a=std::atan2(cz-leg.rock.z,cx-leg.rock.x),burnt=1.25f+.55f*std::sin(a*7)+.3f*std::sin(a*13+2),w=legCrack(cx,cz,2.3f,361);
      if(w<.15f&&n>.36f){lit=true;c=w<.075f?V3{2.1f,1.9f,.85f}:V3{1.3f,1.0f,.22f};return true;}
      c=(d<burnt*.6f?V3{.10f,.09f,.10f}:V3{.24f,.21f,.20f})*(.9f+.2f*s);return d<burnt||(w<.23f&&n>.36f);}
    case WAY_HANG:return false;   // the floor holds, only the holes of the stones are in it
    case WAY_BLOOM:c=(n>.56f?V3{.42f,.66f,.26f}:n>.36f?V3{.35f,.59f,.24f}:V3{.29f,.52f,.23f})*(.94f+.12f*s);if(s>.985f)c={.96f,.86f,.55f};else if(s<.012f)c={.95f,.62f,.75f};return true;
    case WAY_WATER:{const float w=std::fabs(std::fmod(d+.35f*n,1.5f)-.75f);c=w<.05f?V3{.86f,.95f,1.f}:n>.58f?V3{.32f,.60f,.86f}:n>.34f?V3{.25f,.51f,.80f}:V3{.20f,.43f,.72f};return true;}
    case WAY_ROCK:{const float w=legCrack(cx,cz,1.3f,381);c=(w<.07f?V3{.24f,.18f,.14f}:n>.5f?V3{.60f,.49f,.37f}:V3{.53f,.43f,.33f})*(.92f+.14f*s);return true;}
    default:{const int a=((i%16)+16)%16,b=((j%12)+12)%12;const bool nail=(a==2||a==13)&&(b==2||b==9);c=(a==0||b==0?V3{.24f,.27f,.32f}:nail?V3{.80f,.84f,.90f}:n>.5f?V3{.55f,.59f,.65f}:V3{.50f,.54f,.60f})*(.96f+.07f*s);return true;}
  }
}
static void legFloorMake(){
  struct Tile{float x,z,d;V3 c;bool lit;};std::vector<Tile> all;const GymRect f=gymField();const float g=.125f;const int way=legKindOf();
  for(float z=f.z0;z<f.z1-.01f;z+=g)for(float x=f.x0;x<f.x1-.01f;x+=g){
    const int i=(int)std::lround(x*8),j=(int)std::lround(z*8);Tile t{x,z,std::hypot(x+g/2-leg.rock.x,(z+g/2-leg.rock.z)*1.15f),{},false};
    if(!legTile(way,x+g/2,z+g/2,i,j,t.d,std::min(std::min(x+g/2-f.x0,f.x1-x-g/2),std::min(z+g/2-f.z0,f.z1-z-g/2)),t.c,t.lit))continue;
    t.d+=.5f*rnd(i,j,333);all.push_back(t);
  }
  std::sort(all.begin(),all.end(),[](const Tile&a,const Tile&b){return a.d<b.d;});
  Mesh m;legFloor.reach.clear();
  for(auto&t:all){legFloor.reach.push_back(t.d);if(t.lit)gymLit(m,{t.x,.015f,t.z+g},{t.x+g,.015f,t.z+g},{t.x+g,.015f,t.z},{t.x,.015f,t.z},t.c);else arenaQuad(m,t.x,t.z,t.x+g,t.z+g,.014f,t.c);}
  if(!legFloor.vao){glGenVertexArrays(1,&legFloor.vao);glGenBuffers(1,&legFloor.vbo);glBindVertexArray(legFloor.vao);glBindBuffer(GL_ARRAY_BUFFER,legFloor.vbo);attribs();}
  glBindBuffer(GL_ARRAY_BUFFER,legFloor.vbo);glBufferData(GL_ARRAY_BUFFER,std::max<size_t>(1,m.size())*sizeof(Vtx),m.data(),GL_STATIC_DRAW);
}
static float legReach(){return ar.back?std::max(0.f,13*(1-ar.home/.75f)):ar.t*LEG_SPREAD;}
static void legFloorDraw(){   // nothing has to be sent again while it spreads: only more and more of the mesh is drawn
  if(!legRooms()||legFloor.reach.empty())return;
  const int n=(int)(std::upper_bound(legFloor.reach.begin(),legFloor.reach.end(),legReach())-legFloor.reach.begin());
  if(n>0){glBindVertexArray(legFloor.vao);glDrawArrays(GL_TRIANGLES,0,n*6);}
}

// ---------- what stands and hangs round it ----------
static void legRoom(V3 at){
  static const bool off=getenv("HD_LEGROOM")&&!atoi(getenv("HD_LEGROOM"));if(!legOn()||off||!here)return;
  arenaStop();ar.on=true;ar.now=false;ar.who=LEAD_ELEMENT;ar.t=ar.home=0;leg.rock=at;
  const V3 boss=rt.boss;rt.boss=at;arenaRule();rt.boss=boss;for(auto&t:ar.things)t.goal={0,-9,0};   // whatever stood there, the element swallows it
  const GymRect f=gymField();const int way=legKindOf();legFloor.rim=gymRound(-.12f,way==WAY_BOLT||way==WAY_STEEL?1.25f:.72f,true);legFloor.crown.clear();
  for(int i=1;i<=5;i++)for(int s:{-1,1}){const float x=at.x+s*(.45f+.78f*i);if(x>f.x0+.3f&&x<f.x1-.3f)legFloor.crown.push_back({x,(float)i,f.z0+.12f*i});}
  legFloorMake();if(way!=WAY_HANG)return;
  // stones on both sides and behind; the walls of the place are what they break out of
  std::vector<V3> W;for(int y=(int)f.z0;y<(int)f.z1;y++)for(int x=(int)f.x0;x<(int)f.x1;x++)if(gymStone(x,y))W.push_back({x+.5f,0,y+.5f});if(W.empty())W.push_back(at);
  const V3 mid{(f.x0+f.x1)/2,0,(f.z0+f.z1)/2},L=legCol();const int N=21;
  for(int q=0;q<N;q++){
    const float a=3.1416f*(.97f+1.06f*q/(N-1)),far=.93f+.16f*legHash(q,25);const V3 goal=mid+V3{std::cos(a)*5.6f*far,0,std::sin(a)*3.7f*far};
    V3 from=W[0];for(V3 w:W)if(flat(w,goal)+2.f*legHash((int)(w.x+w.z*64),24)<flat(from,goal)+2.f*legHash((int)(from.x+from.z*64),24))from=w;
    ArenaThing t;t.inside=true;const float big=.34f+.46f*legHash(q,21)*legHash(q,20)+.10f*legHash(q,19);
    legStone(t.m,from,big,q+3,V3{.88f,.80f,.92f}+L*.16f);if(q%2)legStone(t.m,from+V3{big*1.25f,-big*.9f,.1f},big*.32f,q+40,V3{.80f,.72f,.86f}+L*.16f);
    for(auto&v:t.m){t.lo={std::min(t.lo.x,v.p[0]),std::min(t.lo.y,v.p[1]),std::min(t.lo.z,v.p[2])};t.hi={std::max(t.hi.x,v.p[0]),std::max(t.hi.y,v.p[1]),std::max(t.hi.z,v.p[2])};}
    t.goal=goal;t.delay=.03f*flat(from,at);ar.things.push_back(t);
  }
}
// where one of the hanging stones is now, seen from where it broke out: one turn round the place, then it stands in the air. A second turn when it breaks out again
static V3 legThing(const ArenaThing&t,int i,float){
  const float k=arenaDone(t.delay,.7f);const V3 mid{(ar.x0+ar.x1)/2,0,(ar.z0+ar.z1)/2};V3 g=t.goal-mid;
  const float turn=ar.back?0:6.2832f*(ease((ar.t-.25f)/1.9f)-1+(leg.rage>=0?ease(leg.rage/1.6f):0))+.07f*std::sin(rt.T*.45f),a=std::atan2(g.z/3.7f,g.x/5.6f)+turn,r=std::hypot(g.x/5.6f,g.z/3.7f);
  V3 d=(mid+V3{std::cos(a)*5.6f*r,0,std::sin(a)*3.7f*r}-t.mid())*k;
  d.y=k*(.75f+1.35f*legHash(i,2)+1.3f*std::max(0.f,std::sin(a))+.07f*std::sin(rt.T*1.5f+i*1.9f));return d;   // higher where it passes in front
}
static void legBloom(Mesh&m,V3 p,float h,int q){const V3 C[3]={{.98f,.70f,.84f},{.99f,.92f,.72f},{.80f,.72f,.98f}};legSpike(m,p,.05f,h,{0,0,0},{.30f,.52f,.22f},q,.6f);Area::bloom_(m,p+V3{0,h,0},.20f+.10f*legHash(q,14),C[q%3],q);}
static void legGround(Mesh&m){
  if(ar.t<=0&&!ar.back)return;const GymRect f=gymField();const int way=legKindOf();const V3 mid{(f.x0+f.x1)/2,0,(f.z0+f.z1)/2},L=legCol();arenaFar(m,legReach()+1);
  if(way==WAY_HANG){   // the holes the stones came out of
    for(auto&t:ar.things){
      if(!t.inside||t.goal.y<0||arenaDone(t.delay,.7f)<.06f)continue;const V3 p=t.mid();const float r=std::min(.55f,(t.hi.x-t.lo.x)*.42f);
      for(float z=-r;z<r;z+=.125f)for(float x=-r;x<r;x+=.125f){const float d=std::hypot(x+.06f,(z+.06f)*1.35f)/r+.18f*rnd((int)((p.x+x)*8),(int)((p.z+z)*8),334);if(d<1)arenaQuad(m,p.x+x,p.z+z,p.x+x+.125f,p.z+z+.125f,.018f,d>.72f?V3{.20f,.17f,.22f}:V3{.055f,.045f,.075f});}
    }
    return;
  }
  auto up=[&](float from,float len){return gymPop(cl01(ar.back?1-ar.home/.6f:(ar.t-from)/len));};
  // the edge; low in front, where it would hide the fight
  for(size_t i=0;i<legFloor.rim.size();i++){
    const int q=(int)i;const V3 p=legFloor.rim[i]+V3{(legHash(q,3)-.5f)*.3f,0,(legHash(q,4)-.5f)*.3f};const bool front=p.z>f.z1-.8f;const float k=up(flat(p,leg.rock)/LEG_SPREAD,.45f);if(k<=.01f)continue;
    const float h=(front?.22f+.16f*legHash(q,5):.50f+.80f*legHash(q,5)*legHash(q,6)+.25f*legHash(q,7))*k,turn=legHash(q,9)*6,shade=.86f+.2f*legHash(q,11);const V3 out=norm(V3{p.x-mid.x,0,p.z-mid.z}),lean=out*(.10f+.35f*legHash(q,8));
    switch(way){
      case WAY_ICE:legSpike(m,p,.17f+.12f*legHash(q,10),h,lean,V3{.62f,.84f,.98f}*shade,turn);legSpike(m,p+V3{.24f,0,.10f},.12f,h*.55f,lean*1.6f,V3{.78f,.92f,1.f},turn+1);break;
      case WAY_LAVA:legSpike(m,p,.24f+.12f*legHash(q,10),h*.85f,lean*.5f,V3{.27f,.19f,.17f}*shade,turn,.55f);if(legHash(q,12)<.5f&&k>.9f)gymLitBox(m,p.x-.07f,p.z+.24f,p.x+.07f,p.z+.30f,.02f,.10f+.10f*legHash(q,13),{1.9f,.75f,.12f});break;
      case WAY_BLOOM:legBloom(m,p,h*.8f,q);legBloom(m,p+V3{.30f,0,.18f},h*.5f,q+1);break;
      case WAY_WATER:legSpike(m,p,.30f+.12f*legHash(q,10),h*.75f,out*-.45f,V3{.40f,.68f,.92f}*shade,turn,.30f);legSpike(m,p+V3{.1f,0,.14f},.16f,h*.95f,out*-.55f,V3{.86f,.95f,1.f},turn+1,.2f);break;
      case WAY_ROCK:legSpike(m,p,.32f+.14f*legHash(q,10),h*.95f,lean*.4f,V3{.55f,.44f,.33f}*shade,turn,.62f);break;
      default:legSpike(m,p,.34f+.16f*legHash(q,10),h*.62f,out*(.55f+.4f*legHash(q,8)),(way==WAY_STEEL?V3{.58f,.63f,.70f}:V3{.62f,.60f,.52f})*shade,turn,.62f);   // plates of the floor, bent up
    }
  }
  // the crown behind it, from the middle outwards like two wings that open
  for(size_t i=0;i<legFloor.crown.size();i++){
    const V3 c=legFloor.crown[i],p{c.x,0,c.z};const float n=c.y,k=up(1.20f+.085f*n,.38f),side=c.x<leg.rock.x?-1.f:1.f;if(k<=.01f)continue;const int q=(int)i+70;
    const float h=(3.05f-.36f*n+.25f*legHash(q,5))*k;const V3 lean{side*(.10f+.085f*n),0,-.05f};
    switch(way){
      case WAY_ICE:legSpike(m,p,.34f,h,lean,V3{.95f,1.35f,1.60f},q,.05f);legSpike(m,p+V3{side*.22f,0,.22f},.20f,h*.62f,lean*1.5f,V3{1.35f,1.60f,1.75f},q+1,.05f);break;
      case WAY_LAVA:{legSpike(m,p,.38f,h*.9f,lean*.6f,V3{.62f,.40f,.34f},q,.42f);const V3 a=p+V3{0,0,.36f};const float w=.045f;for(int e=0;e<4;e++){const float y0=h*.9f*e/4.6f,y1=h*.9f*(e+1)/4.6f,z0=(e&1?.05f:-.05f),z1=-z0,in=.075f;gymLit(m,a+V3{lean.x*.6f*y0+z0-w,y0,-in*e},a+V3{lean.x*.6f*y0+z0+w,y0,-in*e},a+V3{lean.x*.6f*y1+z1+w,y1,-in*(e+1)},a+V3{lean.x*.6f*y1+z1-w,y1,-in*(e+1)},{1.9f,.70f,.12f});}break;}
      case WAY_BLOOM:legSpike(m,p,.16f,h*.7f,lean*.5f,V3{.36f,.27f,.18f},q,.5f);Area::bush_(m,p+V3{lean.x*.5f*h*.7f,h*.62f,0},{.62f*k,.46f*k,.46f*k},46,q%3?V3{.97f,.70f,.82f}:V3{.52f,.76f,.34f},q);break;
      case WAY_WATER:legSpike(m,p,.40f,h*.8f,{side*-.10f,0,.16f},V3{.32f,.60f,.90f},q,.32f);legSpike(m,p+V3{0,0,.2f},.22f,h*.92f,{side*-.10f,0,.22f},V3{.84f,.94f,1.f},q+1,.25f);break;
      case WAY_ROCK:legSpike(m,p,.42f,h*.85f,lean*.25f,V3{.57f,.45f,.34f},q,.78f);legStone(m,p+V3{lean.x*.25f*h,h*.92f,0},.36f*k,q,{.62f,.50f,.38f});break;
      default:legSpike(m,p,.40f,h*.75f,lean*1.3f,way==WAY_STEEL?V3{.60f,.66f,.74f}:V3{.60f,.58f,.50f},q,.55f);if(way==WAY_BOLT)gymLitBox(m,p.x+lean.x*h-.05f,p.z,p.x+lean.x*h+.05f,p.z+.08f,h*.74f,h*.80f,L*1.1f);
    }
  }
}
// light behind every stone that hangs in the air (without it they are lost before a dark cave), curtains of light over the ice, current between the plates
static void legRoomFx(Mesh&o,V3 R,V3 Up){
  if(!legRooms()||(ar.t<=0&&!ar.back))return;const int way=legKindOf();const V3 L=legCol();const GymRect f=gymField();const float far=ar.back?1-cl01(ar.home/.5f):1;
  if(way==WAY_HANG){
    int i=0;for(auto&t:ar.things){i++;if(!t.inside||t.goal.y<0)continue;const float k=arenaDone(t.delay,.7f);if(k<.05f)continue;
      const V3 p=t.mid()+legThing(t,i,0)+V3{0,t.hi.y*.45f,-.35f};const float r=.42f+.42f*(t.hi.x-t.lo.x);fxQuad(o,p,R*r,Up*r,L*.55f,(.17f+.04f*std::sin(rt.T*2+i))*k,0,0,0);}
  }else if(way==WAY_ICE){
    const float k=ease((ar.t-1.3f)/1.2f)*far*(leg.dim>.05f?1:0);if(k<=0)return;
    for(int i=0;i<30;i++){const float u=i/29.f,w=std::sin(rt.T*.5f+i*.62f),v=std::sin(i*.37f+rt.T*.23f);const V3 p{f.x0-1.f+(f.x1-f.x0+2)*u,3.3f+.45f*v,f.z0-1.2f};fxQuad(o,p,V3{.80f,0,0},V3{.10f*w,1.25f+.35f*w,0},mixv({.16f,.85f,.50f},{.35f,.40f,1.0f},.5f+.5f*std::sin(i*.29f+rt.T*.3f)),.085f*k*(.65f+.35f*w),17,0,(float)i);}
  }
}
// One place of the edge bursts
static void legBurst(V3 p,int i){
  const V3 L=legCol();rt.shake=std::max(rt.shake,.24f);
  switch(legKindOf()){
    case WAY_LAVA:
      for(int q=0;q<13;q++)part(p+V3{frr(-.18f,.18f),.1f,0},{frr(-.3f,.3f),frr(2.2f,6.2f),0},frr(.45f,.8f),frr(.30f,.48f),.10f,{2.2f,1.05f,.25f},{1.4f,.22f,.04f},3,1,-5,.6f);
      for(int q=0;q<6;q++)part(p+V3{0,.3f,0},{frr(-1.8f,1.8f),frr(3,5.5f),frr(-.6f,.6f)},1.2f,.09f,.05f,{2.2f,.9f,.18f},{.9f,.16f,.04f},6,.4f,-8);break;
    case WAY_BOLT:legBolt(p,2.9f);break;
    case WAY_ICE:for(int q=0;q<14;q++)part(p+V3{frr(-.2f,.2f),.2f,0},{frr(-1.4f,1.4f),frr(1.6f,4.4f),frr(-.4f,.4f)},frr(.6f,1.f),frr(.05f,.11f),.03f,{1.2f,1.5f,1.9f},{.7f,1.0f,1.6f},6,.25f,-7);puff(p,4,1.4f);break;
    case WAY_WATER:for(int q=0;q<20;q++)part(p+V3{frr(-.2f,.2f),.1f,0},{frr(-.8f,.8f),frr(2.5f,6.f),frr(-.3f,.3f)},frr(.6f,1.f),frr(.06f,.14f),.04f,{.8f,1.1f,1.5f},{.4f,.75f,1.3f},0,.25f,-9);break;
    case WAY_BLOOM:for(int q=0;q<14;q++)part(p+V3{frr(-.2f,.2f),.3f,0},{frr(-1.2f,1.2f),frr(1.4f,3.4f),frr(-.4f,.4f)},frr(1.f,1.6f),.075f,.05f,q%3?V3{1.25f,.75f,.95f}:V3{1.2f,1.1f,.6f},{.95f,.75f,.7f},6,0,-3,1);break;
    default:puff(p,6,1.8f);for(int q=0;q<7;q++)part(p+V3{0,.2f,0},{frr(-1.4f,1.4f),frr(1.5f,4.f),frr(-.4f,.4f)},.9f,frr(.06f,.13f),.05f,V3{.34f,.30f,.30f}+L*.05f,{.2f,.18f,.2f},6,0,-8);
  }
}
// one sixtieth of a second: the first moment is the creature's own (legend.h sets ar.now)
static void legRoomStep(){
  if(!legRooms()||(ar.t<=0&&!ar.back))return;const int way=legKindOf();const V3 L=legCol();const bool hangs=way==WAY_HANG,turns=ar.back?ar.home<1.1f:ar.t<2.4f||(leg.rage>=0&&leg.rage<1.7f);
  if(hangs||turns)ar.stale=true;if(turns)shAge=0;
  if(ar.back){   // it breaks up
    if(ar.home<.02f+1/60.f)for(auto&p:legFloor.crown)for(int q=0;q<5;q++)part({p.x,frr(.3f,1.8f),p.z},{frr(-1,1),frr(0,1.6f),frr(0,.8f)},.8f,frr(.05f,.12f),.03f,way==WAY_ICE?V3{.9f,1.2f,1.5f}:L*.5f,L*.25f,6,0,-6);
    return;
  }
  const float R=legReach();
  if(R<9){
    rt.shake=std::max(rt.shake,.22f);
    if(!hangs)for(int i=0;i<4;i++){const float a=fr01()*6.283f;const V3 p=leg.rock+V3{std::cos(a)*R,.1f,std::sin(a)*R*.85f};if(!arenaHolds(p.x,p.z))continue;
      if(way==WAY_LAVA)part(p+V3{0,.15f,0},{0,frr(.4f,1.f),0},.5f,.30f,.08f,{2.2f,.95f,.2f},{1.4f,.2f,.04f},3,1);else part(p,{frr(-.6f,.6f),frr(.6f,1.8f),0},.6f,.07f,.02f,L*1.2f,L*.8f,0,.6f,-2);}
  }
  // round the edge from behind to the front, on both sides at once; again when it has lost half of its life
  const float clock=leg.rage>=0?leg.rage+.05f:ar.t-.55f;const GymRect f=gymField();
  while(leg.bursts<6&&clock>leg.bursts*.16f){
    const float a=-1.5708f+.35f+leg.bursts*.42f;const V3 mid{(f.x0+f.x1)/2,0,(f.z0+f.z1)/2};
    for(int s:{-1,1}){const V3 p=mid+V3{s*std::min(5.5f,std::cos(a)*7.2f),0,std::sin(a)*3.7f};legBurst(p,leg.bursts);}
    if(!(leg.bursts&1))rtSE(15);leg.bursts++;
  }
  if(way==WAY_LAVA&&ar.t>1.7f&&!legFloor.crown.empty())for(int e=rt.phase==P_INTRO?4:2;e>0;e--){   // the crown burns: two wings of fire
    const V3 c=legFloor.crown[(size_t)(fr01()*.999f*legFloor.crown.size())];const float h=(3.0f-.36f*c.y)*.9f,side=c.x<leg.rock.x?-1.f:1.f;
    part({c.x+side*(.06f+.05f*c.y)*h+frr(-.12f,.12f),h*(1-.6f*fr01()*fr01()),c.z+.25f},{side*frr(.3f,.9f),frr(.9f,2.0f),0},frr(.4f,.7f),frr(.15f,.27f),.05f,{2.1f,.90f,.20f},{1.3f,.20f,.04f},3,.9f);
  }
  if(way==WAY_LAVA&&fr01()<.30f){const V3 p=legFloor.rim[(size_t)(fr01()*.999f*legFloor.rim.size())];if(p.z<f.z1-.8f)part(p+V3{frr(-.2f,.2f),.25f,.15f},{0,frr(.5f,1.1f),0},.6f,.28f,.08f,{2.0f,.85f,.18f},{1.3f,.2f,.04f},3,1);}
  if(way==WAY_BOLT&&fr01()<.05f&&legFloor.crown.size()>3){   // current jumps from plate to plate
    const V3 a=legFloor.crown[(size_t)(fr01()*.999f*legFloor.crown.size())];part({a.x,1.2f,a.z+.3f},{0,0,0},.16f,.7f,.7f,{3.6f,3.2f,1.6f},{2.6f,2.f,.7f},7,.8f);}
}

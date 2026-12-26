// Room for the fight against a gym leader. Included by realtime.h.
// A ground of 12 x 8 squares opens round the two, whatever stands there: small things hop to its edge or join its ring, everything else folds flat
// (the scenery's own shader does that), and people who stood there step aside. Afterwards everything goes back the same way.
// Pieces of scenery that move by themselves are taken out of the area's own meshes and split into the things that stand there (a rock, a bush).
// What each leader puts on the ground is in gyms.h, what stands round it in leaders.h. HD_LEADER=1..8 (9..13: the four and the champion) opens that ground against any trainer, 0 none at all.
static void puff(V3 p,int n,float s);
static void part(V3 p,V3 v,float life,float s0,float s1,V3 c0,V3 c1,int shape,float add=1,float g=0,float drag=0,float a=1);
static void fxQuad(Mesh&o,V3 c,V3 r,V3 u,V3 col,float a,int shape,float t,float seed);
static bool cellFree(int x,int y);

enum{LEAD_NONE,LEAD_ROCK,LEAD_WATER,LEAD_BOLT,LEAD_GRASS,LEAD_POISON,LEAD_MIND,LEAD_FIRE,LEAD_EARTH,LEAD_ELEMENT=-1};   // the last: a legendary creature (legroom.h); below zero, for the numbers after the leaders are the four and the champion (elite.h)
// the number the game gives to each leader among all trainers
static int leadOf(int trainer){switch(trainer){case 414:return LEAD_ROCK;case 415:return LEAD_WATER;case 416:return LEAD_BOLT;case 417:return LEAD_GRASS;case 418:return LEAD_POISON;case 420:return LEAD_MIND;case 419:return LEAD_FIRE;case 350:return LEAD_EARTH;}
  switch(trainer){case 410:return 9;case 411:return 10;case 412:return 11;case 413:return 12;case 438:case 439:case 440:return 13;}   // the four and the champion, see elite.h
  return LEAD_NONE;}

// People are 16 x 32 dots, those on a bicycle 32 x 32.
static bool isPerson(const Spr&s){return s.h==32&&(s.w==16||s.w==32);}
static V3 standsAt(const Spr&s){return{(camX+s.x+s.w/2)/16,0,(camY+s.y+32)/16-.12f};}
struct ArenaThing{Mesh m;V3 lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f},goal{0,0,0};float delay=0;bool puffed=false,inside=false,copy=false;
  V3 mid()const{return{(lo.x+hi.x)/2,0,(lo.z+hi.z)/2};}float tall()const{return hi.y;}};   // goal.y below 0: it has no place and folds with the rest
static bool legRooms();static V3 legThing(const ArenaThing&t,int i,float k);static void legGround(Mesh&m);static void legRoomStep();static void legFloorDraw();
struct ArenaGuest{size_t spr=0,npc=0;V3 from{0,0,0},to{0,0,0};int x=0,y=0,hop=0;};   // somebody who stood where the fight is and steps aside
static struct Arena{bool sent=false,now=false,on=false,back=false,stale=true;int who=LEAD_NONE;float t=0,home=0,x0=0,z0=0,x1=0,z1=0;std::vector<ArenaThing> things;Mesh fixed;std::set<int> parts;
  std::vector<ArenaGuest> guests;GLuint vao[2]={0,0},vbo[2]={0,0};int nFixed=0,nMove=0,art=0;float moat=0,apron=0;}ar;   // moat: width of the pit round the ground, apron: of plain floor for the scenery

static const float ARENA_FROM=2.25f;   // seconds into the opening: the split screen is just parting
static const float ARENA_TIME=3.f;     // how much longer the opening takes
static float eliteRush=1;   // how fast the ceremony of the four goes by: a press while it is on hurries it, whoever comes back for the fifth time has seen it
static float arenaTime(){return ar.on?ARENA_TIME+(ar.who>LEAD_EARTH?2.f:0):0;}
static float smooth01(float t){t=std::max(0.f,std::min(1.f,t));return t*t*(3-2*t);}
static bool arenaHolds(float x,float z){return x>ar.x0&&x<ar.x1&&z>ar.z0&&z<ar.z1;}
// how far the change has come for something that begins "delay" seconds later than the first: 0 as it was, 1 changed
static float arenaDone(float delay,float len=.55f){if(ar.back){len=std::min(len,.8f);delay=std::min(delay,.35f);}return ar.back?1-smooth01((ar.home-.15f-delay*.6f)/len):smooth01((ar.t-delay)/len);}
static float arenaLong(){return ar.who==LEAD_EARTH?1.7f:ar.who==LEAD_GRASS?1.5f:1.f;}   // how long the ground takes to open
static float arenaOpen(){return arenaDone(0,arenaLong());}

// ---------- taking the scenery apart ----------
static void arenaSplit(){
  int W=here->PW,H=here->PH;std::vector<Vtx> all;ar.parts.clear();
  for(int i=0;i<W*H;i++){if(!here->any[i])continue;const float x=i/H*8-here->EXT,z=i%H*8-here->EXT;if(x>ar.x1+4||x+8<ar.x0-4||z>ar.z1+6||z+8<ar.z0-4)continue;
    ar.parts.insert(i);Mesh a,b;std::vector<V3> l;here->buildPart(i,a,b,l);all.insert(all.end(),a.begin(),a.end());all.insert(all.end(),b.begin(),b.end());}
  // triangles that share a corner belong together; the floor belongs to nobody
  const int n=(int)all.size()/3;std::vector<int> up(n);for(int i=0;i<n;i++)up[i]=i;std::function<int(int)> root=[&](int i){while(up[i]!=i)i=up[i]=up[up[i]];return i;};
  std::vector<bool> flat_(n);std::map<std::array<int,3>,int> at;
  for(int i=0;i<n;i++){const Vtx*v=&all[i*3];flat_[i]=v[0].p[1]<.03f&&v[1].p[1]<.03f&&v[2].p[1]<.03f;if(flat_[i])continue;
    for(int k=0;k<3;k++){std::array<int,3> q{(int)std::lround(v[k].p[0]*16),(int)std::lround(v[k].p[1]*16),(int)std::lround(v[k].p[2]*16)};auto r=at.insert({q,i});if(!r.second)up[root(i)]=root(r.first->second);}}
  std::map<int,ArenaThing> T;for(int i=0;i<n;i++)if(!flat_[i]){auto&t=T[root(i)];for(int k=0;k<3;k++){const Vtx&v=all[i*3+k];t.m.push_back(v);t.lo={std::min(t.lo.x,v.p[0]),std::min(t.lo.y,v.p[1]),std::min(t.lo.z,v.p[2])};t.hi={std::max(t.hi.x,v.p[0]),std::max(t.hi.y,v.p[1]),std::max(t.hi.z,v.p[2])};}}
  std::vector<ArenaThing> L;for(auto&q:T)L.push_back(std::move(q.second));
  // parts of one drawing that only touch: small things whose places overlap are one
  auto small=[](const ArenaThing&t){return t.hi.x-t.lo.x<3.3f&&t.hi.z-t.lo.z<2.6f&&t.hi.y<3.2f;};
  for(bool again=true;again;){again=false;for(size_t i=0;i<L.size();i++)for(size_t j=i+1;j<L.size();j++){auto&a=L[i],&b=L[j];if(!small(a)||!small(b))continue;const float ox=std::min(a.hi.x,b.hi.x)-std::max(a.lo.x,b.lo.x),oz=std::min(a.hi.z,b.hi.z)-std::max(a.lo.z,b.lo.z);
      if(ox<-.09f||oz<-.10f||(ox<.05f&&oz<.05f))continue;a.m.insert(a.m.end(),b.m.begin(),b.m.end());a.lo={std::min(a.lo.x,b.lo.x),std::min(a.lo.y,b.lo.y),std::min(a.lo.z,b.lo.z)};a.hi={std::max(a.hi.x,b.hi.x),std::max(a.hi.y,b.hi.y),std::max(a.hi.z,b.hi.z)};L.erase(L.begin()+j);again=true;j--;}}
  ar.fixed.clear();ar.things.clear();for(int i=0;i<n;i++)if(flat_[i])for(int k=0;k<3;k++)ar.fixed.push_back(all[i*3+k]);
  for(auto&t:L){if(small(t)&&t.hi.y>.12f)ar.things.push_back(std::move(t));else ar.fixed.insert(ar.fixed.end(),t.m.begin(),t.m.end());}
  if(getenv("HD_RTDBG"))for(auto&t:ar.things)printf("thing %.2f..%.2f, %.2f..%.2f, %.2f high\n",t.lo.x,t.hi.x,t.lo.z,t.hi.z,t.hi.y);}

// ---------- what is drawn on the ground ----------
static void arenaQuad(Mesh&o,float x0,float z0,float x1,float z1,float y,V3 c){flat(o,{x0,y,z1},{x1,y,z1},{x1,y,z0},{x0,y,z0},c,1);}
// the marks of a fighting ground, in the dots of the game's own drawings
static void arenaMarks(Mesh&o,float y,V3 c,float grow){const float X0=ar.x0+.15f,X1=ar.x1-.15f,Z0=ar.z0+.15f,Z1=ar.z1-.2f,cx=(X0+X1)/2,cz=(Z0+Z1)/2,hw=(X1-X0)/2,hh=(Z1-Z0)/2,R=std::min(1.5f,hh*.5f);const int W=(int)(hw*32),H=(int)(hh*32);
  auto on=[&](int i,int j){const float x=(i+.5f)/16-hw,z=(j+.5f)/16-hh;if(std::max(std::fabs(x)/hw,std::fabs(z)/hh)>grow)return false;const float r=std::sqrt(x*x+z*z);if(i<3||j<3||i>=W-3||j>=H-3)return true;if(std::fabs(r-R)<.09f)return true;return std::fabs(z)<.075f&&r>R;};
  for(int j=0;j<H;j++)for(int i=0;i<W;){if(!on(i,j)){i++;continue;}int k=i;while(k<W&&on(k,j))k++;arenaQuad(o,X0+i/16.f,Z0+j/16.f,X0+k/16.f,Z0+(j+1)/16.f,y,c);i=k;}}

// the floor drawing of a square, and how often this area uses it
static int arenaArt(int x,int y){return grid[(y+EXT)*(mapW+2*EXT)+x+EXT]&0x3ff;}
static std::map<int,int> arenaUse(){std::map<int,int> use;for(int y=0;y<mapH;y++)for(int x=0;x<mapW;x++)if(cellFree(x,y))use[arenaArt(x,y)]++;return use;}
static int arenaPlain(){int best=0,bn=0;for(auto&q:arenaUse())if(q.second>bn){bn=q.second;best=q.first;}return best;}
// a stone block, darker towards its foot
static void arenaBox(Mesh&o,float x0,float z0,float x1,float z1,float y0,float y1,V3 c){flat(o,{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},c*.72f);flat(o,{x1,y0,z1},{x1,y0,z0},{x1,y1,z0},{x1,y1,z1},c*.60f);flat(o,{x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},c*.66f);arenaQuad(o,x0,z0,x1,z1,y1,c);}

// ---------- where the ground opens ----------
static const int GROUND_W=12,GROUND_H=8;
// how badly a drawing of the floor joins with itself, 0 = without a seam: half a path beside half a meadow must not be repeated
static float arenaSeam(int art){static std::map<long long,float> had;const long long key=(long long)here->curLayout<<10|art;auto i=had.find(key);if(i!=had.end())return i->second;auto far=[&](int x0,int y0,int x1,int y1){const u32 a=here->cellPx(art,x0,y0),b=here->cellPx(art,x1,y1);float d=0;for(int k=0;k<24;k+=8)d+=std::abs((int)(a>>k&255)-(int)(b>>k&255));return std::min(120.f,d);};float d=0;for(int q=0;q<16;q++)d+=std::max(far(0,q,15,q),far(q,0,q,15));return had[key]=d/16;}
static bool arenaFlat(int x,int y){return cellFree(x,y)&&cellKind(x,y)==0;}
static bool arenaPlainOne(int x,int y){const int b=arenaFlat(x,y)?here->attr(arenaArt(x,y))&0x1ff:-1;return b==0||b==0xd0||b==0xd1;}   // no arrows, doors or stairs: nothing that does something is repeated (d0, d1: the road that only pulls a bicycle down)
// the ground the two stand on: the drawing of plain floor used most within eight squares, near ones counting more, and one that can be repeated
static int arenaNear(V3 m){std::map<int,float> n;for(int y=(int)m.z-8;y<=(int)m.z+8;y++)for(int x=(int)m.x-8;x<=(int)m.x+8;x++)if(arenaPlainOne(x,y))n[arenaArt(x,y)]+=1/(2+flat({x+.5f,0,y+.5f},m));int best=-1;float bn=0;for(auto&q:n){const float v=q.second*std::exp(-arenaSeam(q.first)/22);if(v>bn){bn=v;best=q.first;}}return best<0?arenaPlain():best;}
// The floor one could walk on already stays; a square something stood on gets the drawing of the nearest floor beside it that can be repeated.
static std::array<int,GROUND_W*GROUND_H> arenaArts;
static void arenaFloor(){const int X0=(int)std::lround(ar.x0-.1f),Z0=(int)std::lround(ar.z0-.15f);for(int z=0;z<GROUND_H;z++)for(int x=0;x<GROUND_W;x++){int&art=arenaArts[z*GROUND_W+x];const int cx=X0+x,cz=Z0+z;auto gone=[&](int i,int j){return arenaHolds(i+.5f,j+.5f)&&!arenaFlat(i,j);};
    if(arenaFlat(cx,cz)){art=arenaArt(cx,cz);/* the rim of a pool or the foot of a wall goes with what it belonged to */if(arenaSeam(art)<18||!(gone(cx-1,cz)||gone(cx+1,cz)||gone(cx,cz-1)||gone(cx,cz+1)))continue;}art=ar.art;float bd=6.5f;for(int j=-4;j<=4;j++)for(int i=-5;i<=5;i++){const int X=X0+x+i,Y=Z0+z+j;const float d=std::abs(i)+1.4f*std::abs(j);if(d<bd&&arenaPlainOne(X,Y)){const float v=d+arenaSeam(arenaArt(X,Y))*.12f;if(v<bd){bd=v;art=arenaArt(X,Y);}}}}}
static void arenaPlace(){const V3 m=mixv(rt.hero,rt.boss,.5f);const float x0=std::floor(std::max(rt.hero.x+4.f-GROUND_W,std::min(rt.hero.x-4.f,m.x-GROUND_W/2.f))+.5f),top=std::min(rt.hero.z,rt.boss.z),z0=std::floor(std::min(top-1.6f,m.z-GROUND_H/2.f+.6f));ar.x0=x0+.1f;ar.x1=x0+GROUND_W-.1f;ar.z0=z0+.15f;ar.z1=z0+GROUND_H;ar.art=arenaNear(m);arenaFloor();}
static void arenaFar(Mesh&o,float R){const float X0=ar.x0-.1f,Z0=ar.z0-.15f,cx=X0+GROUND_W/2.f,cz=Z0+GROUND_H/2.f;const float kind=here&&here->stream?7:0;for(int z=0;z<GROUND_H;z++)for(int x=0;x<GROUND_W;x++){const float a=X0+x,b=Z0+z;if(std::hypot(a+.5f-cx,b+.5f-cz)>R-.8f)continue;quad(o,{a,.008f,b+1},{a+1,.008f,b+1},{a+1,.008f,b},{a,.008f,b},cellUV(arenaArts[z*GROUND_W+x],0),kind);}}
// places along the edge, nearest first come first served; the two sides and the back before the front, where things would hide the fight
static std::vector<V3> arenaEdge(){std::vector<V3> v;for(float z=ar.z0+.55f;z<ar.z1-.2f;z+=1.05f)for(float x:{ar.x0+.5f,ar.x1-.5f})v.push_back({x,0,z});for(float x=ar.x0+1.6f;x<ar.x1-1.4f;x+=1.05f)v.push_back({x,0,ar.z0+.3f});return v;}
static V3 arenaSeat(std::vector<V3>&free_,V3 from,float gap){int bi=-1;float bd=1e9f;for(size_t i=0;i<free_.size();i++){if(flat(free_[i],rt.boss)<gap)continue;const float d=flat(free_[i],from);if(d<bd){bd=d;bi=(int)i;}}if(bi<0)return{0,-9,0};const V3 p=free_[bi];free_.erase(free_.begin()+bi);return p;}
static bool arenaHops(){return ar.who==LEAD_ROCK||ar.who==LEAD_BOLT||ar.who==LEAD_GRASS||ar.who==LEAD_FIRE||ar.who>LEAD_EARTH;}   // the others let small things fold with the rest
static void arenaRule(){
  arenaPlace();std::vector<V3> seats=arenaEdge();const V3 mid{(ar.x0+ar.x1)/2,0,(ar.z0+ar.z1)/2};
  for(size_t i=0;i<sprs.size();i++){auto&s=sprs[i];if(!isPerson(s))continue;const V3 p=standsAt(s);size_t best=99;for(size_t k=0;k<rt.npc.size();k++)if(flat(rt.npc[k],p)<.05f)best=k;if(best==99||flat(p,rt.boss)<.3f||flat(p,rt.start)<.3f||p.x<ar.x0-.3f-ar.moat-ar.apron||p.x>ar.x1+.3f+ar.moat+ar.apron||p.z<ar.z0-.1f-ar.moat-ar.apron||p.z>ar.z1+.3f+ar.moat)continue;const V3 to=arenaSeat(seats,p,1.f);if(to.y<0)continue;ar.guests.push_back({i,best,p,to,s.x,s.y,s.hop});}
  if(arenaHops()){const float a=ar.x0,b=ar.x1,c=ar.z0,d=ar.z1;arenaSplit();ar.x0=a;ar.x1=b;ar.z0=c;ar.z1=d;std::vector<int> L;
    for(size_t i=0;i<ar.things.size();i++){auto&t=ar.things[i];const V3 m=t.mid();t.inside=t.hi.x>a&&t.lo.x<b&&t.hi.z>c&&t.lo.z<d;t.delay=.055f*flat(m,mid);t.goal={0,-9,0};if(t.inside&&t.hi.x-t.lo.x<2.4f&&t.hi.y>.25f)L.push_back((int)i);}
    std::sort(L.begin(),L.end(),[&](int p,int q){return ar.things[p].tall()>ar.things[q].tall();});for(int i:L){auto&t=ar.things[i];t.goal=arenaSeat(seats,t.mid(),1.5f);}}}

#include "gyms.h"
#include "leaders.h"
// ---------- beginning and end ----------
static void arenaStop(){ar.on=ar.back=ar.now=ar.sent=false;ar.who=LEAD_NONE;ar.things.clear();ar.parts.clear();ar.guests.clear();ar.fixed.clear();ar.stale=true;ar.moat=ar.apron=0;walls.clear();lead=Lead();shAge=0;}
static void arenaBegin(){arenaStop();if(!rt.trainer||!here)return;static const char*e=getenv("HD_LEADER");ar.who=e?atoi(e):leadOf(r16(0x020386AE));if(!ar.who)return;
  ar.on=true;ar.t=ar.home=0;ar.moat=gymMoat(ar.who);ar.apron=leadApron(ar.who);arenaRule();gymPlan();leadPlan();
  if(getenv("HD_RTDBG"))printf("arena of leader %d: hero %.1f,%.1f trainer %.1f,%.1f, %.1f..%.1f, %.1f..%.1f, floor %d, %d things, %d people step aside\n",ar.who,rt.hero.x,rt.hero.z,rt.boss.x,rt.boss.z,ar.x0,ar.x1,ar.z0,ar.z1,ar.art,(int)ar.things.size(),(int)ar.guests.size());}

static bool arenaOpens(int x,int y){return ar.on&&arenaHolds(x+.5f,y+.5f);}   // free because of the fight

// one sixtieth of a second
static void arenaStep(float dt){if(!ar.on)return;
  if(rt.phase==P_HOME&&!ar.back){ar.back=true;ar.home=0;for(auto&t:ar.things)t.puffed=false;}
  const bool moves=ar.back||(legRooms()?ar.now:rt.phase==P_INTRO&&rt.t>ARENA_FROM);if(ar.back)ar.home+=dt;else{if(moves)ar.t+=dt*eliteRush;if(rt.phase!=P_INTRO&&!legRooms())ar.t=std::max(ar.t,ar.who>LEAD_EARTH?5.f:3.f);}
  if(!legRooms()&&moves&&(ar.back?ar.home<1.1f:ar.t<(ar.who>LEAD_EARTH?4.4f:2.8f))){ar.stale=true;shAge=0;
    for(auto&t:ar.things)if(t.inside&&(!arenaHops()||t.goal.y>=0)){const float k=arenaDone(t.delay);if(k>0&&k<1){if(!t.puffed){t.puffed=true;puff({t.mid().x,0,t.hi.z+.1f},7,1.2f);}if(!ar.back&&fr01()<.25f)puff(t.mid()+(arenaHops()?(t.goal-t.mid())*k:V3{0,0,.3f}),1,.8f);if(!ar.back)rt.shake=std::max(rt.shake,.20f);}}
    if(!arenaHops()&&!ar.back&&ar.t<1.f){rt.shake=std::max(rt.shake,.20f);for(int i=0;i<2;i++){const float a=6.283f*fr01(),r=ar.t*7;const V3 p{(ar.x0+ar.x1)/2+std::cos(a)*r,0,(ar.z0+ar.z1)/2+std::sin(a)*r};if(arenaHolds(p.x,p.z))puff(p,1,1.f);}}}
  for(auto&s:sprs)if(s.h<=16&&s.w<=16){const V3 p{(camX+s.x+s.w/2)/16,0,(camY+s.y+s.h)/16-.12f};if(arenaHolds(p.x,p.z))s.sink=1.3f*arenaDone(.05f*flat(p,rt.start),.4f);}   // a young tree or a thing lying about goes under
  for(auto&g:ar.guests){const float k=arenaDone(.05f,.6f);const V3 p=mixv(g.from,g.to,k);const int hop=(int)std::lround(std::fabs(std::sin(k*9.42f))*5);auto&s=sprs[g.spr];s.dx=(p.x-g.from.x)*16;s.dy=(p.z-g.from.z)*16;s.y=g.y-hop;s.hop=g.hop+hop;rt.npc[g.npc]=p;}
  if(legRooms()){legRoomStep();return;}leadStep(dt);gymStep();}

// ---------- drawing ----------
static bool arenaSkips(const Area*a,int part){return ar.on&&a==here.get()&&ar.parts.count(part);}
static void arenaUpload(){if(!ar.stale)return;ar.stale=false;if(!ar.vao[0]){glGenVertexArrays(2,ar.vao);glGenBuffers(2,ar.vbo);for(int i:{0,1}){glBindVertexArray(ar.vao[i]);glBindBuffer(GL_ARRAY_BUFFER,ar.vbo[i]);attribs();}}
  Mesh o=ar.fixed,m;
  int which=0;for(auto&t:ar.things){which++;if(!t.inside||t.goal.y<0){o.insert(o.end(),t.m.begin(),t.m.end());continue;}const float k=arenaDone(t.delay);V3 d=(t.goal-t.mid())*k;d.y=std::fabs(std::sin(k*12.5f))*.16f*(1-k*.5f);if(legRooms())d=legThing(t,which,k);if(t.copy)d={0,-(t.hi.y+.15f)*(1-k),0};if(t.copy&&k<=0)continue;size_t a=m.size();m.insert(m.end(),t.m.begin(),t.m.end());for(;a<m.size();a++){m[a].p[0]+=d.x;m[a].p[1]+=d.y;m[a].p[2]+=d.z;}}
  if(legRooms())legGround(m);else gymMesh(m);
  const Mesh*q[2]={&o,&m};for(int i:{0,1}){if(!i&&legRooms()&&ar.sent)continue;/* what does not move is sent once */glBindBuffer(GL_ARRAY_BUFFER,ar.vbo[i]);glBufferData(GL_ARRAY_BUFFER,std::max<size_t>(1,q[i]->size())*sizeof(Vtx),q[i]->data(),GL_DYNAMIC_DRAW);}ar.sent=true;ar.nFixed=(int)o.size();ar.nMove=(int)m.size();}
// what the scenery's own shader needs: where the ground opens, how far, where the pit is and how dark it gets
static void arenaFold(GLuint p,bool on){const float k=ar.on?arenaOpen():0;auto u=[&](const char*n){return glGetUniformLocation(p,n);};glUniform1f(u("open"),on?k:0);glUniform1f(u("dark"),leadDark());
  const GymRect e=gymEdge(ar.who>LEAD_EARTH?ar.moat*cl01((k-.75f)*4):ar.moat*k);const bool pit=on&&ar.moat>0&&k>0;glUniform4f(u("pit"),pit?e.x0:0,pit?e.z0:0,pit?e.x1:0,pit?e.z1:0);
  if(ar.on){const GymRect r=gymEdge((ar.who>LEAD_EARTH?0:ar.moat)+(ar.who>LEAD_EARTH?3.5f:ar.apron));glUniform4f(u("ring"),r.x0,r.z0,r.x1,r.z1-ar.apron*.65f);}}
static void arenaDraw(GLuint p,bool shadow){if(!ar.on){arenaFold(p,false);return;}glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,here->tex);worldOff(p,0,0);
  glBindVertexArray(ar.vao[0]);glDrawArrays(GL_TRIANGLES,0,ar.nFixed);arenaFold(p,false);glBindVertexArray(ar.vao[1]);glDrawArrays(GL_TRIANGLES,0,ar.nMove);if(!shadow)legFloorDraw();leadDraw(p,shadow);}

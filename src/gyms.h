// The grounds of the eight gym leaders: what each one's floor and edge are made of, taken from the building and the type of the gym. Included by arena.h.
static float gymMoat(int who){return who>LEAD_EARTH?30.f:who==LEAD_WATER?1.3f:who==LEAD_FIRE?1.35f:0;}   // how wide the ring round the ground is that opens
struct GymWall{V3 from,to;int art=0;bool grown=false;float delay=0;};static std::vector<GymWall> walls;   // squares of wall that move to the edge (Koga's that nobody sees, Sabrina's that float)

// ---------- pieces ----------
static void gymLit(Mesh&o,V3 a,V3 b,V3 c,V3 d,V3 col){size_t f=o.size();quad(o,a,b,c,d,{.5f,.5f,.5f,.5f},12);for(;f<o.size();f++){o[f].c[0]=col.x;o[f].c[1]=col.y;o[f].c[2]=col.z;}}
static void gymLitBox(Mesh&o,float x0,float z0,float x1,float z1,float y0,float y1,V3 c){gymLit(o,{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},c*.8f);gymLit(o,{x0,y1,z1},{x1,y1,z1},{x1,y1,z0},{x0,y1,z0},c);gymLit(o,{x1,y0,z1},{x1,y0,z0},{x1,y1,z0},{x1,y1,z1},c*.7f);gymLit(o,{x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},c*.7f);}
static float gymPop(float k){return k<=0?0:k>=1?1:1-std::pow(1-k,3.f)*std::cos(k*7);}
static float gymNoise(float x,float z,float t){return .5f+.25f*std::sin(x*2.3f+t*1.1f+std::sin(z*1.7f-t*.7f))+.25f*std::sin(z*3.1f-t*.9f+std::sin(x*2.9f+t));}
static void eliteSky(Mesh&);static void eliteFloor(Mesh&);
struct GymRect{float x0,z0,x1,z1;};
static GymRect gymField(){return{ar.x0-.1f,ar.z0-.15f,ar.x1+.1f,ar.z1};}
static GymRect gymEdge(float m){const GymRect f=gymField();return{f.x0-m,f.z0-m,f.x1+m,f.z1+m};}
// the water of the pool: squares of four dots in its blues, with a few white ones that wander
static void gymWater(Mesh&m,float x0,float z0,float x1,float z1,float y){const float t=std::floor(rt.T*8)/8;for(float z=z0;z<z1-.01f;z+=.25f)for(float x=x0;x<x1-.01f;x+=.25f){const float n=gymNoise(x*1.1f,z*1.5f,t*1.3f);const V3 c=n>.93f?V3{.90f,.97f,1.f}:n>.58f?V3{.50f,.76f,.93f}:n>.32f?V3{.40f,.68f,.90f}:V3{.33f,.60f,.85f};arenaQuad(m,x,z,std::min(x+.25f,x1),std::min(z+.25f,z1),y,c);}}

// what lies in the ring round the ground: water, or lava with bubbles that come up, swell and burst
static void gymMoatDraw(Mesh&m,bool lava,float k){if(k<=.01f)return;const float M=ar.moat*k,deep=.55f,y=-.24f;const GymRect f=gymField(),e=gymEdge(M);const float t=std::floor(rt.T*10)/10;const V3 wall=lava?V3{.36f,.24f,.20f}:V3{.62f,.78f,.86f};
  auto face=[&](V3 a,V3 b,float shade,int s){const int n=std::max(1,(int)std::lround(std::max(std::fabs(b.x-a.x),std::fabs(b.z-a.z))*2));for(int i=0;i<n;i++)for(int r=0;r<2;r++){const float h=deep/2;const V3 p=mixv(a,b,i/(float)n),q=mixv(a,b,(i+1)/(float)n);const V3 c=wall*(shade*(.88f+.2f*rnd(i,r+s*7,92))*(1-.17f*r));flat(m,{p.x,-h*(r+1),p.z},{q.x,-h*(r+1),q.z},{q.x,-h*r,q.z},{p.x,-h*r,p.z},c);}};
  face({f.x0,0,f.z1},{f.x1,0,f.z1},.95f,0);face({e.x0,0,e.z0},{e.x1,0,e.z0},.85f,1);face({e.x0,0,e.z1},{e.x0,0,e.z0},.7f,2);face({e.x1,0,e.z0},{e.x1,0,e.z1},.7f,3);face({f.x1,0,f.z1},{f.x1,0,f.z0},.75f,4);face({f.x0,0,f.z0},{f.x0,0,f.z1},.75f,5);
  if(!lava){gymWater(m,e.x0,e.z0,e.x1,e.z1,y);return;}
  const float g=.25f;for(float z=e.z0;z<e.z1-.01f;z+=g)for(float x=e.x0;x<e.x1-.01f;x+=g){const float X=std::min(x+g,e.x1),Z=std::min(z+g,e.z1);if(x>=f.x0&&X<=f.x1&&z>=f.z0&&Z<=f.z1)continue;
    const float n=gymNoise(x*1.3f,z*1.3f,t)+.25f*(rnd((int)std::lround(x*4),(int)std::lround(z*4),93)-.5f);
    const V3 c=n>.62f?V3{1.9f,.95f,.16f}:n>.40f?V3{1.25f,.32f,.04f}:n>.24f?V3{.62f,.09f,.02f}:V3{.10f,.03f,.025f};gymLit(m,{x,y,Z},{X,y,Z},{X,y,z},{x,y,z},c);}
  for(int i=0;i<26;i++){const float q=rt.T*.7f+rnd(i,1,94)*9,ph=q-std::floor(q);const int c=(int)q;const float u=rnd(i,c,95),w=rnd(i,c,96);const float P=2*((f.x1-f.x0)+(f.z1-f.z0));float a=u*P;V3 p;const float W=f.x1-f.x0,H=f.z1-f.z0,off=M*(.2f+.6f*w);if(a<W)p={f.x0+a,0,f.z1+off};else if(a<2*W)p={f.x0+a-W,0,f.z0-off};else if(a<2*W+H)p={f.x0-off,0,f.z0+a-2*W};else p={f.x1+off,0,f.z0+a-2*W-H};
    const float r=.035f+.10f*ph;if(ph<=.9f)gymLitBox(m,p.x-r,p.z-r,p.x+r,p.z+r,y,y+r*1.4f,{1.9f,1.0f,.25f});}}

// ---------- the places round the ground ----------
static std::vector<V3> gymRound(float out,float step,bool front){const GymRect e=gymEdge(out);std::vector<V3> v;const int nz=(int)std::lround((e.z1-e.z0)/step),nx=(int)std::lround((e.x1-e.x0)/step);
  for(int i=0;i<nz;i++)v.push_back({e.x0,0,e.z1-(e.z1-e.z0)*i/nz});for(int i=0;i<nx;i++)v.push_back({e.x0+(e.x1-e.x0)*i/nx,0,e.z0});for(int i=0;i<nz;i++)v.push_back({e.x1,0,e.z0+(e.z1-e.z0)*i/nz});if(front)for(int i=0;i<nx;i++)v.push_back({e.x1-(e.x1-e.x0)*i/nx,0,e.z1});return v;}
static bool gymStone(int x,int y){return x>=0&&y>=0&&x<mapW&&y<mapH&&!cellFree(x,y)&&cellKind(x,y)!=2;}

static void gymPlan(){walls.clear();const GymRect f=gymField();const V3 mid{(f.x0+f.x1)/2,0,(f.z0+f.z1)/2};const int who=ar.who;
  if(who==LEAD_GRASS||who==LEAD_ROCK){   // the ring: every bush or stone goes to the nearest free place of the round, new ones grow where it has a gap
    std::vector<V3> S=gymRound(.45f,1.05f,false);for(float x:{f.x0+.6f,f.x0+1.65f,f.x1-1.65f,f.x1-.6f})S.push_back({x,0,f.z1+.45f});std::vector<int> L;for(size_t i=0;i<ar.things.size();i++){auto&t=ar.things[i];t.goal={0,-9,0};if(t.inside&&t.tall()>.55f&&t.tall()<1.9f&&t.hi.x-t.lo.x<1.7f)L.push_back((int)i);}
    ArenaThing bush;bool some=false;if(L.size()){bush=ar.things[L[0]];some=true;}for(size_t q=0;q<S.size();q++){int bi=-1;float bd=1e9f;for(int i:L){auto&t=ar.things[i];if(t.goal.y<0&&flat(t.mid(),S[q])<bd){bd=flat(t.mid(),S[q]);bi=i;}}const float d=.028f*q;if(bi>=0){ar.things[bi].goal=S[q];ar.things[bi].delay=d;}else if(some){ArenaThing t=bush;const V3 e=S[q]-t.mid();for(auto&v:t.m){v.p[0]+=e.x;v.p[2]+=e.z;}t.lo=t.lo+e;t.hi=t.hi+e;t.goal=S[q];t.copy=t.inside=true;t.delay=d;ar.things.push_back(t);}}}
  if(who==LEAD_GRASS||who==LEAD_POISON){auto use=arenaUse();for(int&a:arenaArts)if(use[a]<14)a=ar.art;}
  if(who==LEAD_POISON){   // walls nobody sees: squares that stop you although only floor is painted there
    std::vector<V3> S=gymRound(.05f,1.f,false);std::vector<bool> used(S.size());std::set<int> open;for(int y=0;y<mapH;y++)for(int x=0;x<mapW;x++)if(cellFree(x,y))open.insert(arenaArt(x,y));auto same=[&](int a){if(open.count(a))return true;for(int b:open){int n=0;for(int q=0;q<256;q+=5)n+=here->cellPx(a,q&15,q>>4)==here->cellPx(b,q&15,q>>4);if(n>=46)return true;}return false;};int n=0;
    for(int y=(int)f.z0-2;y<=(int)f.z1+2;y++)for(int x=(int)f.x0-2;x<=(int)f.x1+2;x++){if(x<0||y<0||x>=mapW||y>=mapH||cellFree(x,y)||!same(arenaArt(x,y)))continue;GymWall b;b.from={x+.5f,0,y+.5f};int bi=-1;float bd=1e9f;for(size_t q=0;q<S.size();q++)if(!used[q]&&flat(S[q],b.from)<bd){bd=flat(S[q],b.from);bi=(int)q;}if(bi<0)break;used[bi]=true;b.to=S[bi];n++;b.delay=.25f;walls.push_back(b);}
    for(size_t q=0;q<S.size();q++)if(!used[q]){GymWall b;b.from=mixv(S[q],mid,.25f);b.to=S[q];b.delay=.3f;b.grown=true;walls.push_back(b);}if(getenv("HD_RTDBG"))printf("gym: %d unseen walls, %d in the ring\n",n,(int)S.size());}
  if(who==LEAD_MIND){   // the walls themselves, square by square, with their own drawing
    int left=0,right=0,back=0;for(int y=(int)f.z0-1;y<=(int)f.z1;y++)for(int x=(int)f.x0-1;x<=(int)f.x1;x++){if(!gymStone(x,y))continue;const V3 c{x+.5f,0,y+.5f};const bool foot=gymStone(x,y)&&cellFree(x,y+1);if(!foot&&!gymStone(x,y+1))continue;GymWall b;b.from=c;b.art=arenaArt(x,y);
      if(c.z<rt.boss.z-.4f&&back<14){b.to={f.x0-1+back++%14+.5f,0,f.z0-.5f};}else if(c.x<mid.x){b.to={f.x0-.5f,0,f.z1-.5f-(left++%9)};}else b.to={f.x1+.5f,0,f.z1-.5f-(right++%9)};b.delay=.03f*flat(c,mid);walls.push_back(b);}
    while(back<14){GymWall b;b.to={f.x0-1+back+++.5f,0,f.z0-.5f};b.from={mid.x+(b.to.x-mid.x)*.6f,0,std::min(rt.boss.z-1.2f,b.to.z+1)};b.art=walls.empty()?ar.art:walls[back%walls.size()].art;b.delay=.1f;walls.push_back(b);}}}

// ---------- the floor and the edge, drawn anew while anything moves ----------
static void gymMarks(Mesh&m){const float k=arenaDone(.6f,.5f);if(k>0)arenaMarks(m,.018f,{.95f,.93f,.86f},k);}
// plain floor round the ground, where the scenery of a leader stands
static void gymApron(Mesh&m,float R){
  const GymRect f=gymField();const V3 mid{(f.x0+f.x1)/2,0,(f.z0+f.z1)/2};const float M=ar.apron,X0=f.x0-M,X1=f.x1+M,Z0=f.z0-M,Z1=f.z1+M*.35f;
  for(float z=f.z0-std::ceil(M);z<Z1;z++)for(float x=f.x0-std::ceil(M);x<X1;x++){
    if((x>=f.x0&&x<f.x1&&z>=f.z0&&z<f.z1)||std::hypot(x+.5f-mid.x,z+.5f-mid.z)>R)continue;
    const float a=std::max(x,X0),b=std::min(x+1,X1),c=std::max(z,Z0),d=std::min(z+1,Z1);if(a>=b||c>=d)continue;
    const UV t=cellUV(ar.art,0),u{t.u0+(t.u1-t.u0)*(a-x),t.v0+(t.v1-t.v0)*(c-z),t.u0+(t.u1-t.u0)*(b-x),t.v0+(t.v1-t.v0)*(d-z)};
    quad(m,{a,.008f,d},{b,.008f,d},{b,.008f,c},{a,.008f,c},u,here&&here->stream?7:0);}}
static void gymMesh(Mesh&m){const int who=ar.who;const float k=arenaOpen();if(ar.t<=0&&!ar.back)return;const GymRect f=gymField();const V3 mid{(f.x0+f.x1)/2,0,(f.z0+f.z1)/2};
  if(who==LEAD_WATER){gymMoatDraw(m,false,k);   // rafts come up out of the water and close to one floor
    for(int z=0;z<4;z++)for(int x=0;x<6;x++){const float X=f.x0+x*2,Z=f.z0+z*2;const float q=arenaDone(.075f*flat({X+1,0,Z+1},rt.start),.55f),y=-.75f*(1-gymPop(q));const float s=.95f+.07f*rnd(x,z,104);if(q<=0)continue;arenaBox(m,X+.04f,Z+.04f,X+1.96f,Z+1.96f,y-.24f,y-.10f,V3{.25f,.52f,.80f});arenaBox(m,X+.04f,Z+.04f,X+1.96f,Z+1.96f,y-.10f,y,V3{.80f,.76f,.64f}*s);for(int i=0;i<4;i++)arenaQuad(m,X+.10f,Z+.10f+i*.46f,X+1.90f,Z+.10f+i*.46f+.42f,y+.004f,V3{.95f,.92f,.82f}*(s*(.97f+.05f*rnd(x*4+i,z,105))));}
    if(k>.95f&&!ar.back)arenaMarks(m,.018f,{.35f,.62f,.86f},arenaDone(1.f,.5f));return;}
  if(who>LEAD_EARTH){eliteSky(m);eliteFloor(m);if(who==10)arenaMarks(m,.018f,{.95f,.93f,.86f},arenaDone(.9f,.5f));return;}
  if(who==LEAD_FIRE){gymMoatDraw(m,true,k);const float r=.13f;const V3 c{.42f,.30f,.26f};arenaFar(m,99);if(k>.6f){arenaQuad(m,f.x0,f.z0,f.x1,f.z0+r,.012f,c);arenaQuad(m,f.x0,f.z1-r,f.x1,f.z1,.012f,c);arenaQuad(m,f.x0,f.z0,f.x0+r,f.z1,.012f,c);arenaQuad(m,f.x1-r,f.z0,f.x1,f.z1,.012f,c);}}
  else{arenaFar(m,k*14);gymApron(m,k*14);}
  if(who==LEAD_EARTH&&k>0)for(int i=0;i<14;i++){   // cracks run from the edge into the ground
    float x=i<5?f.x0+1.2f+i*2.3f:i&1?f.x0:f.x1,z=i<5?(i&1?f.z0:f.z1-.06f):f.z0+1.5f+(i-5)*1.5f;const float a0=std::atan2(mid.z-z,mid.x-x);float a=a0;for(int s=0;s<30;s++){if(s%5==0)a=a0+(rnd(i,s,107)-.5f)*2.2f;x+=std::cos(a)/16;z+=std::sin(a)/16;const float X=std::floor(x*16)/16,Z=std::floor(z*16)/16,w=s<12?.125f:.0625f;if(std::hypot(X-mid.x,Z-mid.z)<k*10)arenaQuad(m,X,Z,X+w,Z+w,.013f,{.24f,.20f,.18f});}}
  if(who==LEAD_BOLT){   // the beams of the gym's own gate, lit one after the other round the whole ground
    const GymRect e=gymEdge(-.18f);std::vector<V3> P;for(int i=0;i<=3;i++)P.push_back({e.x0,0,e.z1+(e.z0-e.z1)*i/3.f});for(int i=1;i<=4;i++)P.push_back({e.x0+(e.x1-e.x0)*i/4.f,0,e.z0});for(int i=1;i<=3;i++)P.push_back({e.x1,0,e.z0+(e.z1-e.z0)*i/3.f});for(int i=1;i<4;i++)P.push_back({e.x1+(e.x0-e.x1)*i/4.f,0,e.z1});
    for(size_t i=0;i<P.size();i++){const bool front=i>10;const float q=arenaDone(.05f*i,.35f),h=(front?.42f:1.15f)*q;if(q<=0)continue;arenaBox(m,P[i].x-.15f,P[i].z-.15f,P[i].x+.15f,P[i].z+.15f,0,h,{.86f,.90f,.93f});gymLitBox(m,P[i].x-.10f,P[i].z-.10f,P[i].x+.10f,P[i].z+.10f,h,h+.10f,{.35f,1.5f,1.4f});
      if(arenaDone(.35f+.07f*i,.1f)<.5f)continue;const V3 a=P[i],b=P[(i+1)%P.size()];const bool lowb=front||i==10;for(int r=0;r<(lowb?1:3);r++){const float y=lowb?.26f:.28f+.32f*r;const float on=.75f+.25f*std::sin(rt.T*17+i*1.7f+r*2.1f);const V3 c=V3{.30f,1.45f,1.35f}*on;const float w=.035f;if(std::fabs(a.x-b.x)>.2f)gymLitBox(m,std::min(a.x,b.x)+.15f,a.z-w,std::max(a.x,b.x)-.15f,a.z+w,y-w,y+w,c);else gymLitBox(m,a.x-w,std::min(a.z,b.z)+.15f,a.x+w,std::max(a.z,b.z)-.15f,y-w,y+w,c);}}}
  if(who==LEAD_MIND)for(auto&b:walls){const float q=arenaDone(b.delay,1.f);const V3 p=mixv(b.from,b.to,q);const float y=.55f*std::sin(std::min(1.f,q*1.15f)*2.6f)+.10f*q+.05f*std::sin(rt.T*1.6f+b.to.x)*q;const float h=1.1f;const UV u=cellUV(b.art,0);quad(m,{p.x-.5f,y+h,p.z+.5f},{p.x+.5f,y+h,p.z+.5f},{p.x+.5f,y+h,p.z-.5f},{p.x-.5f,y+h,p.z-.5f},u,0);const V3 c{.72f,.55f,.80f};flat(m,{p.x-.5f,y,p.z+.5f},{p.x+.5f,y,p.z+.5f},{p.x+.5f,y+h,p.z+.5f},{p.x-.5f,y+h,p.z+.5f},c*.85f);flat(m,{p.x+.5f,y,p.z+.5f},{p.x+.5f,y,p.z-.5f},{p.x+.5f,y+h,p.z-.5f},{p.x+.5f,y+h,p.z+.5f},c*.62f);flat(m,{p.x-.5f,y,p.z-.5f},{p.x-.5f,y,p.z+.5f},{p.x-.5f,y+h,p.z+.5f},{p.x-.5f,y+h,p.z-.5f},c*.62f);if(q>.02f)gymLit(m,{p.x-.5f,y,p.z+.505f},{p.x+.5f,y,p.z+.505f},{p.x+.5f,y+.06f,p.z+.505f},{p.x-.5f,y+.06f,p.z+.505f},V3{1.1f,.4f,1.4f});}
  if(who!=LEAD_EARTH&&here&&!here->stream)gymMarks(m);}

// ---------- soft things ----------
static void gymFx(Mesh&o){if(ar.who!=LEAD_POISON||(ar.t<=0&&!ar.back))return;const GymRect f=gymField();   // panes of glass where Koga's walls stand
  for(auto&b:walls){const float show=ar.back?arenaDone(0,.6f):smooth01(ar.t/.25f),q=arenaDone(b.delay+.35f,.75f);const V3 p=mixv(b.from,b.to,q);const float glint=.5f+.5f*std::sin(rt.T*2.2f+p.x*.8f+p.z*.6f);if(b.grown&&q<=0)continue;const bool side=std::fabs(b.to.x-f.x0)<.2f||std::fabs(b.to.x-f.x1)<.2f;const float a=show*(ar.t<.9f&&!ar.back?.85f:.40f+.22f*glint);const float h=.62f;
      const V3 c{.65f,1.15f,1.35f};fxQuad(o,p+V3{0,h,0},side?V3{0,0,-.48f}:V3{.48f,0,0},{0,h,0},c,a,16,0,p.x*.31f+p.z*.23f);}}

// one sixtieth of a second
static void gymStep(){if(ar.t<=0&&!ar.back)return;const GymRect f=gymField();const int who=ar.who;const float k=arenaOpen();const bool still=!ar.back&&ar.t>=2.9f;
  auto edge=[&](float out){const std::vector<V3> P=gymRound(out,.5f,true);return P[(size_t)(fr01()*.999f*P.size())];};
  if(!still||who==LEAD_WATER||who==LEAD_BOLT||who==LEAD_MIND||who==LEAD_FIRE)ar.stale=true;if(!still)shAge=0;
  if(!ar.back&&ar.t<arenaLong()+.4f){if(who==LEAD_EARTH){rt.shake=std::max(rt.shake,.34f);for(int i=0;i<3;i++){const V3 p{f.x0+(f.x1-f.x0)*fr01(),0,f.z0+(f.z1-f.z0)*fr01()};puff(p,1,1.6f);}if(fr01()<.4f)part({f.x0+(f.x1-f.x0)*fr01(),3.2f,f.z0+(f.z1-f.z0)*fr01()},{0,-1,0},.9f,.10f,.07f,{.52f,.40f,.28f},{.40f,.30f,.20f},6,0,-9);}else if(who==LEAD_WATER)rt.shake=std::max(rt.shake,.10f);}
  if(who==LEAD_WATER&&(!still||fr01()<.10f)&&fr01()<.7f){const V3 p=edge(.6f);for(int i=0;i<3;i++)part(p+V3{0,.1f,0},{frr(-.6f,.6f),frr(1.2f,2.6f),frr(-.5f,.5f)},.55f,.07f,.03f,{.8f,1.3f,1.7f},{.5f,.8f,1.4f},0,.4f,-7);}
  if(who==LEAD_GRASS&&!still&&fr01()<.6f){const V3 p=edge(.2f);part(p+V3{0,.8f,0},{frr(-1,1),frr(.4f,1.4f),frr(-.4f,.4f)},.9f,.07f,.05f,{.42f,.75f,.28f},{.30f,.55f,.20f},6,0,-3,1);}
  if(who==LEAD_FIRE&&fr01()<.35f&&k>.5f){const V3 p=edge(.7f);part(p+V3{0,.2f,0},{frr(-.3f,.3f),frr(.9f,1.9f),0},1.1f,.05f,.02f,{2.6f,1.2f,.25f},{1.6f,.3f,.05f},0,1,0,.4f);}
  if(who==LEAD_MIND&&!still&&fr01()<.7f){const V3 p=edge(.2f);part(p+V3{0,.1f,0},{0,1.2f,0},.7f,.10f,.03f,{1.4f,.6f,1.9f},{.7f,.3f,1.4f},0,1);}}

// Walking freely: the hero goes wherever the stick points, on every slant. Included by engine.cpp after wild.h.
// The original still knows only squares. Its own hero walks unseen from square to square behind ours, quickly, always to the square our hero stands in, so that grass, doors, trainers, steps and stored games stay the original's business.
// off is where our hero stands beside the original's. While the original leads (talk, a jump down a ledge, floors that push) ours stands still as long as the original does, and otherwise comes back to it.
static const int FDX[4]={0,0,-1,1},FDY[4]={1,-1,0,0};static const u32 FKEY[4]={128,64,32,16};   // down, up, left, right: the order of the pictures
struct FCell{int x,y;bool operator==(const FCell&o)const{return x==o.x&&y==o.y;}bool operator!=(const FCell&o)const{return !(*this==o);}};
static struct Free{bool want=false,lead=false,run=false;float ix=0,iy=0,sx=0,sy=0;V3 p{0,0,0},off{0,0,0},g{0,0,0},soft{0,0,0};bool have=false,moving=false;int area=-1,dir=0,lv=0;float step=0,still=1;FCell c{0,0};std::deque<FCell> path;
  u32 was=0,pend=0,pass=0;int pendT=0,push=-1,pushT=0,rest=0,lag=0,hop=0;bool gap=false;int turn=-1;float turnT=0;int snags=0,pulls=0;}fr;
// Our own jump down a ledge. The original's takes 32 frames at half the running speed, straight down the middle of a square, and cannot be steered:
// after a free run that felt like getting stuck. So ours flies on with the speed it came with, and the original's does its jump unseen meanwhile.
static struct Leap{
  bool on=false;
  int d=0;              // direction, as in FDX
  FCell edge{0,0};      // the square with the ledge
  FCell land{0,0};      // the square behind it, where the original comes down
  float t=0,len=1;      // seconds so far, and in all
  float from=0,to=0;    // the way along the jump
  float side=0;         // speed across it, steered with the stick
  float high=0,y=0;
  int count=0,lost=0;   // for the checks: jumps so far, and pictures in the air without our hero
  int dust=0;           // for so many frames the original's own dust is not shown
}leap;
static u32 fObj(){return 0x02036E38+0x24*r8(0x02037078+5);}
static V3 gameAt(){return{(camX+120)/16,0,(camY+88)/16-.12f};}
static bool freeOn(){return fr.want&&fr.have;}
static V3 fSeen(){return fr.p+fr.soft;}   // soft: what is left of a small correction, so that nothing jumps
static V3 walkAt(){return freeOn()&&!rt.on?fSeen():gameAt();}
static FCell gCell(){u32 o=fObj();return{(int16_t)r16(o+0x10)-7,(int16_t)r16(o+0x12)-7};}
static bool gBusy(){return r8(0x02037078+3)==1;}   // on its way to the next square
static u16 fMap(int x,int y){if(x<-7||y<-7||x+7>=(int)r32(VMAP)||y+7>=(int)r32(VMAP+4))return 0x3ff|0xc00;u16 v=cellNow(x,y);return (v&0x3ff)==0x3ff?0x3ff|0xc00:v;}
static int fBeh(int x,int y){u16 v=fMap(x,y);return (v&0x3ff)==0x3ff?0:attrNow(v&0x3ff)&0x1ff;}
static int fWho(int x,int y){const int me=r8(0x02037078+5);for(int i=0;i<16;i++){u32 o=0x02036E38+0x24*i;if(i==me||!(r8(o)&1))continue;if(((int16_t)r16(o+0x10)-7==x&&(int16_t)r16(o+0x12)-7==y)||((int16_t)r16(o+0x14)-7==x&&(int16_t)r16(o+0x16)-7==y)){int a=r8(o+0xB)&15;if(!a||!fr.lv||a==15||a==fr.lv)return i;}}return -1;}
static bool fDeep(int h){return fr.lv&&h&&h!=15&&h!=fr.lv;}
static bool fOpen(int x,int y){u16 v=fMap(x,y);if(v>>10&3)return false;int b=fBeh(x,y);if(b>=0x38&&b<=0x3B)return false;return !fDeep(v>>12)&&fWho(x,y)<0;}
// a rail on one edge of a square: nobody passes that edge, from either side
static bool fEdge(FCell a,int d){static const int OUT[4][3]={{0x33,0x36,0x37},{0x32,0x34,0x35},{0x31,0x35,0x37},{0x30,0x34,0x36}};static const int BACK[4]={1,0,3,2};int b=fBeh(a.x,a.y),c=fBeh(a.x+FDX[d],a.y+FDY[d]);for(int q:OUT[d])if(b==q)return true;for(int q:OUT[BACK[d]])if(c==q)return true;return false;}
static bool fWarp(int x,int y);
static const float FR=.24f,FN=.30f,FS=.11f;   // down to .89: a railing or a wall below reaches a little up into the square, the original's hero stands at .88
// A doorway one enters from below: free to walk on for the original, but its front fills the square, and ours would stand there with the head behind it. So it is a door like the others: we stop before it, and the original goes in (fAsk).
static bool fDoor(int x,int y){const int b=fBeh(x,y);return b>=0x60&&b<=0x71&&!(b>=0x62&&b<=0x65)&&here&&here->bodies.shut(x,y,here->mapW)&&fWarp(x,y);}
// how much of the feet is on ground where they may not be
static int fHit(V3 p){int n=0;FCell seen[4];int m=0;for(int i=0;i<4;i++){FCell q{(int)std::floor(p.x+(i&1?FR:-FR)),(int)std::floor(p.z+(i&2?FS:-FN))};if(q==fr.c)continue;bool old=false;for(int k=0;k<m;k++)old|=seen[k]==q;if(old)continue;seen[m++]=q;int dx=q.x-fr.c.x,dy=q.y-fr.c.y;bool ok=fOpen(q.x,q.y)&&!(dy<0&&fDoor(q.x,q.y));if(ok&&abs(dx)+abs(dy)==1)ok=!fEdge(fr.c,dy>0?0:dy<0?1:dx<0?2:3);else if(ok&&dx&&dy&&abs(dx)<2&&abs(dy)<2){int h=dx<0?2:3,v=dy>0?0:1;ok=!fEdge(fr.c,h)&&!fEdge(fr.c,v)&&!fEdge(q,h^1)&&!fEdge(q,v^1);}
    if(!ok){float ox=dx?(dx>0?p.x+FR-q.x:q.x+1-(p.x-FR)):1,oz=dy?(dy>0?p.z+FS-q.y:q.y+1-(p.z-FN)):1;n+=1+(int)(100*std::max(0.f,std::min(ox,oz)));}}return n+(int)std::ceil(100*bodyIn(p,FR));}
// the middle of the free part of a row: where something reaches in from behind, it lies nearer to us
// ahead: also what reaches into the next square on that side (-1, 1), so the feet slide round the corner of a table instead of stopping at it
static float fRow(V3 p,int ahead=0){static const bool old=getenv("HD_CATCH");if(old)ahead=0;const auto far=[&](float x){return here->bodies.reach(x,fr.c.y,FR,here->mapW);};return fr.c.y+(here&&std::max(far(p.x),ahead?far(p.x+ahead*2*FR):0.f)>.6f?.88f:.72f);}
static bool fWarp(int x,int y){u32 e=r32(MAPHDR+4),q=e?r32(e+8):0;for(int i=0,n=e?r8(e+1):0;i<n;i++)if((int16_t)r16(q+8*i)==x&&(int16_t)r16(q+8*i+2)==y)return true;return false;}
// something in this direction that only the original can do: a ledge, a door, a boulder, the shore while swimming
static bool fAsk(int d){int x=fr.c.x+FDX[d],y=fr.c.y+FDY[d],b=fBeh(x,y);static const int LEDGE[4]={0x3B,0x3A,0x39,0x38};if(b==LEDGE[d])return true;if(d==1&&fWarp(x,y)&&(fMap(x,y)>>10&3||(b>=0x60&&b<=0x71)))return true;int w=fWho(x,y);if(w>=0&&r8(0x02036E38+0x24*w+5)==97)return true;if((r8(0x02037078)&8)&&!(fMap(x,y)>>10&3)&&w<0&&(fMap(x,y)>>12)==3)return true;return false;}
// mats and stairs one stands on: they lead out in one direction
static bool fOut(int d){int b=fBeh(fr.c.x,fr.c.y);if(!fWarp(fr.c.x,fr.c.y))return false;switch(b){case 0x62:return d==3;case 0x63:return d==2;case 0x64:return d==1;case 0x65:return d==0;case 0x6C:case 0x6E:return d==3;case 0x6D:case 0x6F:return d==2;}return false;}
static bool fUse(int x,int y,int d,bool strong){int w=fWho(x,y);if(w>=0)return true;int b=fBeh(x,y);if(b==0x80&&fWho(x+FDX[d],y+FDY[d])>=0)return true;u32 e=r32(MAPHDR+4),q=e?r32(e+0x10):0;for(int i=0,n=e?r8(e+3):0;i<n;i++){u32 s=q+12*i;if((int16_t)r16(s)!=x||(int16_t)r16(s+2)!=y)continue;int k=r8(s+5);static const int K[4]={2,1,4,3};if(k==0||k==K[d]||(k>=5&&strong))return true;}return strong&&b>=0x81&&b<=0xAF;}
static void fFace(int d){u32 o=fObj();fr.dir=d;if((int)(r8(o+0x18)&15)==d+1&&!gBusy()){u32 s=0x0202063C+0x44*(r8(o+4)&63);if((int)r8(s+0x2A)==d)return;}if(gBusy())return;w8(o+0x18,(d+1)*17);u32 s=0x0202063C+0x44*(r8(o+4)&63);w8(s+0x2A,d);w8(s+0x2B,0);w8(s+0x3F,(r8(s+0x3F)|4)&~16);}
static bool fIn(V3 p,FCell c,float m){float u=p.x-c.x,w=p.z-.1f-c.y;return u>-m&&w>-m&&u<1+m&&w<1+m;}
static void freeReset(){leap=Leap();bool w=fr.want;fr=Free();fr.want=w;}
void engineFree(bool on){if(on!=fr.want){freeReset();fr.want=on;}}
void engineStick(float x,float y){fr.ix=x;fr.iy=y;}   // nobody at the stick: the arrow keys are one with eight directions
bool engineFreeNow(){return fr.want&&fr.have&&!fr.lead&&!rt.on;}
static void fTurn(float x,float z,float dt){float ax=std::fabs(x),az=std::fabs(z);bool side=fr.dir>1;if(side?az>ax*1.45f:ax>az*1.45f)side=!side;if((side?ax:az)<.05f)side=!side;int w=side?(x>0?3:2):z>0?0:1;if(w==fr.dir){fr.turn=-1;return;}if(w!=fr.turn){fr.turn=w;fr.turnT=0;}fr.turnT+=dt;if(fr.still>.12f||fr.turnT>.045f){fr.dir=w;fr.turn=-1;}}
static float fTop(){const int f=r8(0x02037078);if(fBeh(fr.c.x,fr.c.y)==0x2A)return fr.run?3.75f:2.6f;if(f&6)return 10.f;if(f&8)return 7.5f;return fr.run&&(r8(MAPHDR+0x19)&2)&&engineShoes()?7.5f:3.75f;}
static bool fLedge(FCell c,int d){static const int KIND[4]={0x3B,0x3A,0x39,0x38};return fBeh(c.x,c.y)==KIND[d];}
static bool fLand(FCell c){return !(fMap(c.x,c.y)>>10&3)&&!(fBeh(c.x,c.y)>=0x38&&fBeh(c.x,c.y)<=0x3B)&&fWho(c.x,c.y)<0;}
static FCell fNext(FCell c,int d,int n=1){return{c.x+n*FDX[d],c.y+n*FDY[d]};}
// Whether one can fly over the ledge in the row or column beside it as well, and come down there.
static bool leapWide(int by){
  const bool up=leap.d<2;
  const FCell e{leap.edge.x+(up?by:0),leap.edge.y+(up?0:by)};
  return fLedge(e,leap.d)&&fLand(fNext(e,leap.d));}
// rest: what is left of the way of this frame, after the feet touched the edge
static bool leapStart(int d,float forward,float side,float rest){
  static const bool old=getenv("HD_NOLEAP");   // as up to build 33, for the check
  const FCell e=fNext(fr.c,d),l=fNext(e,d);
  if(old||!fLedge(e,d)||!fLand(l))return false;
  const int count=leap.count+1,lost=leap.lost;
  leap=Leap();leap.on=true;leap.count=count;leap.lost=lost;leap.d=d;leap.edge=e;leap.land=l;leap.side=side;
  const bool rocks=cellKind(e.x,e.y)==Area::CLIFF;   // ledges to the left and right are drawn as rocks as high as the hero: over them, not through them
  const float v=rocks?std::min(5.6f,std::max(forward,4.6f)):std::max(forward,4.6f),more=std::min(.30f,.08f*(v-3.75f));   // whoever runs flies further
  (d<2?fr.p.z:fr.p.x)+=(d==1||d==2?-1:1)*std::max(0.f,rest);
  leap.from=d<2?fr.p.z:fr.p.x;
  leap.to=d==0?l.y+.42f+more:d==1?l.y+.86f-more:d==3?l.x+.28f+more:l.x+.72f-more;
  const float frames=std::max(8.f,std::round(std::fabs(leap.to-leap.from)/v*60));   // whole ones, so that the last is as long as all others
  leap.len=frames/60;
  leap.to=leap.from+(d==1||d==2?-v:v)*leap.len;
  leap.high=rocks?1.25f:.32f+.6f*leap.len;
  fr.path.push_back(l);fr.c=l;fr.dir=d;fr.turn=-1;
  puff(fr.p,3,.6f);
  return true;}
static void leapStep(float dt){
  leap.t+=dt;
  const float u=std::min(1.f,leap.t/leap.len+1e-4f),l=std::sqrt(fr.sx*fr.sx+fr.sy*fr.sy);
  const bool up=leap.d<2;
  const float want=l<.16f?0:(up?fr.sx:fr.sy)/std::max(1.f,l)*fTop();
  leap.side+=(want-leap.side)*.15f;
  float a=up?fr.p.x:fr.p.z,b=a+leap.side*dt;
  // the feet stay over squares where one can come down
  const float before=up?FR:FN,after=up?FR:FS;
  const int home=up?leap.edge.x:leap.edge.y;
  const float lo=(leapWide(-1)?home-1+before+.01f:home+before+.01f),hi=(leapWide(1)?home+2-after-.01f:home+1-after-.01f);
  if(b<lo){b=std::min(lo,std::max(b,a)+2.5f*dt);leap.side=std::max(0.f,leap.side);}
  if(b>hi){b=std::max(hi,std::min(b,a)-2.5f*dt);leap.side=std::min(0.f,leap.side);}
  const float along=leap.from+(leap.to-leap.from)*u;
  const V3 was=fr.p;
  if(up)fr.p={b,0,along};else fr.p={along,0,b};
  leap.y=leap.high*leapArc(u,leap.high);
  fr.moving=true;fr.still=0;fr.step+=flat(was,fr.p)*.5f;
  if(u<1)return;
  leap.on=false;leap.y=0;leap.dust=24;
  fr.rest=0;
  const FCell q{(int)std::floor(fr.p.x),(int)std::floor(fr.p.z-.1f)};
  if(q!=fr.c){fr.path.push_back(q);fr.c=q;}
  const int h=fMap(q.x,q.y)>>12;if(h!=15)fr.lv=h;
  puff(fr.p,7,1);}
static void fWalk(float dt){float l=std::sqrt(fr.sx*fr.sx+fr.sy*fr.sy);fr.moving=false;if(l<.16f||fr.pend||fr.push>=0||meet.on>=0||(int)fr.path.size()>2){if(l<.16f||fr.pend)fr.still+=dt;return;}
  const float k=std::min(1.f,l),x=fr.sx/l,z=fr.sy/l,top=fTop();float v=top*(top>5?.35f+.65f*k:.45f+.55f*k)*dt;fTurn(x,z,dt);V3 b=fr.p;const int n=std::max(1,(int)std::ceil(v/.08f));int wall=-1,wallX=-1,wallZ=-1;
  for(int i=0;i<n;i++){const float s=v/n;const int in=fHit(fr.p);V3 a=fr.p;a.x+=x*s;bool hx=fHit(a)>in;if(!hx)fr.p.x=a.x;a=fr.p;a.z+=z*s;const int in2=fHit(fr.p);bool hz=fHit(a)>in2;if(!hz)fr.p.z=a.z;
    wallX=hx?(x>0?3:2):-1;wallZ=hz?(z>0?0:1):-1;
    const bool sd=std::fabs(x)>std::fabs(z);if(sd?hx:hz)wall=sd?(x>0?3:2):z>0?0:1;
    // a corner of the feet catches on the edge of an opening: slide into the middle of it
    if(wall>=0&&(sd?hx:hz)&&fOpen(fr.c.x+FDX[wall],fr.c.y+FDY[wall])&&!fEdge(fr.c,wall)){V3 q=fr.p;float want=sd?fRow(fr.p,x>0?1:-1)-fr.p.z:fr.c.x+.5f-fr.p.x,m=std::max(-s*.8f,std::min(s*.8f,want));(sd?q.z:q.x)+=m;if(fHit(q)<=fHit(fr.p))fr.p=q;}
    if(!fIn(fr.p,fr.c,.07f)){FCell q{(int)std::floor(fr.p.x),(int)std::floor(fr.p.z-.1f)};if(q.x!=fr.c.x&&q.y!=fr.c.y){FCell m{q.x,fr.c.y};if(!fOpen(m.x,m.y))m={fr.c.x,q.y};fr.path.push_back(m);}if(fr.path.size()>1&&fr.path[fr.path.size()-2]==q)fr.path.pop_back();else fr.path.push_back(q);fr.c=q;int h=fMap(q.x,q.y)>>12;if(h!=15)fr.lv=h;}}
  // a change of square can leave the feet a little over an edge: they are led back towards the middle
  if(int in=fHit(fr.p)){V3 q=fr.p;q.x+=std::max(-.03f,std::min(.03f,fr.c.x+.5f-q.x));if(fHit(q)<in)fr.p=q;q=fr.p;q.z+=std::max(-.03f,std::min(.03f,fRow(q)-q.z));if(fHit(q)<fHit(fr.p))fr.p=q;}
  float mv=flat(b,fr.p);fr.moving=mv>.004f;if(fr.moving){fr.step+=mv;fr.still=0;}else fr.still+=dt;
  // a ledge ahead: over it without a stop. Whoever only walks along it, or hardly touches the stick, stays above.
  for(int d:{wallZ,wallX})if(d>=0){
    const float part_=std::fabs(d<2?z:x);
    if(part_>.6f&&part_*k>.4f&&fLedge(fNext(fr.c,d),d)&&leapStart(d,part_*v/dt,(d<2?x:z)*v/dt,part_*v-std::fabs(d<2?fr.p.z-b.z:fr.p.x-b.x))){fr.moving=true;fr.still=0;return;}}
  const bool sd=std::fabs(x)>std::fabs(z);const int d=sd?(x>0?3:2):z>0?0:1;if(fr.rest>0)fr.rest--;else if(std::max(std::fabs(x),std::fabs(z))*k>.5f){bool go=wall==d&&fAsk(d);if(!go&&fOut(d)){float u=sd?(fr.p.x-fr.c.x-.5f)*(d==3?1:-1):(fr.p.z-fr.c.y-.80f)*(d==0?1:-1);go=wall==d||u>.10f;}if(go){fr.push=d;fr.pushT=0;}}}
// the unseen hero of the original takes its steps in four frames, however slowly ours goes
static bool fHasteJump(){
  const u32 s=0x0202063C+0x44*(r8(fObj()+4)&63);
  const int act=r8(fObj()+0x1C),d=(int16_t)r16(s+0x34),t=(int16_t)r16(s+0x3A);
  if(act<0x14||act>0x17)return false;
  if(d<1||d>4||t<1||t>31)return true;
  // never past the middle (there it changes its square) nor past the end, and it comes down when ours does
  const int most=(t<16?15:31)-t,want=leap.on?(int)std::ceil(32*leap.t/leap.len)-t:3,q=std::max(0,std::min({3,most,want}));
  w16(s+0x20,(int16_t)r16(s+0x20)+FDX[d-1]*q);
  w16(s+0x22,(int16_t)r16(s+0x22)+FDY[d-1]*q);
  w16(s+0x3A,t+q);
  return true;}
static void fHaste(){if(fHasteJump())return;u32 s=0x0202063C+0x44*(r8(fObj()+4)&63);int sp=(int16_t)r16(s+0x36),t=(int16_t)r16(s+0x38),d=(int16_t)r16(s+0x34),act=r8(fObj()+0x1C);if(d<1||d>4)return;if(act>=0xC&&act<=0xF){const int q=std::min(3,15-t);if(q>0){w16(s+0x20,(int16_t)r16(s+0x20)+FDX[d-1]*q);w16(s+0x22,(int16_t)r16(s+0x22)+FDY[d-1]*q);w16(s+0x38,t+q);}return;}   // the slow steps of stone stairs count dots, not frames
  static const bool say=getenv("HD_RTDBG");static std::set<int> met;if(say&&met.insert(act*8+sp).second)printf("free: step kind %x speed %d\n",act,sp);if(!((act>=0x10&&act<=0x13)||(act>=0x1D&&act<=0x20)||(act>=0x3D&&act<=0x40)))return;if((sp!=0&&sp!=1)||t<1||d<1||d>4)return;const int gone=t*(sp?2:1),k=(gone+3)/4;if(k>3)return;const int add=4*k-gone;w16(s+0x20,(int16_t)r16(s+0x20)+FDX[d-1]*add);w16(s+0x22,(int16_t)r16(s+0x22)+FDY[d-1]*add);w16(s+0x36,3);w16(s+0x38,k);}
// before every step of the game: what its own hero has to press
static uint32_t freeKeys(uint32_t k){const u32 ARR=0xF0,down=k&~fr.was;fr.was=k;if(!fr.want)return k;fr.run=k&2;fr.sx=fr.ix;fr.sy=fr.iy;if(!fr.ix&&!fr.iy){fr.sx=(k&16?1:0)-(k&32?1:0);fr.sy=(k&128?1:0)-(k&64?1:0);}
  const bool world=r32(CB2)==CB2_WORLD&&have&&fr.have&&!rt.on;const int fl=r8(0x02037078);bool can=world&&!wLocked()&&!(fl&0x40)&&!mapOpen;
  if(!can){fr.lead=true;fr.path.clear();fr.pend=fr.pass=0;fr.push=-1;fr.moving=false;return mapOpen?0:k;}
  if(fr.lead){if(leap.on||gBusy()||!fIn(fr.p,gCell(),.02f)){return k&~ARR;}FCell c=gCell();const int face=(r8(fObj()+0x18)&15)-1;fr.lead=false;fr.c=c;fr.path.clear();fr.lv=r8(fObj()+0xB)&15;if(face>=0&&face<4)fr.dir=face;fr.pass=k&~ARR;fr.lag=0;fr.rest=6;if(fHit(fr.p)){V3 mid=spotAt(0);mid.x+=c.x;mid.z+=c.y;fr.soft=fr.soft+fr.p-mid;fr.p=mid;}}
  // a button waits until the original's hero stands where ours does
  const u32 BT=1|4|8|256|512;if(meet.on<0&&(down&BT)&&!fr.pend&&fr.push<0){fr.pend=down&BT;fr.pendT=0;}fr.pass&=k;
  const FCell g=gCell();while(!fr.path.empty()&&fr.path.front()==g){fr.path.pop_front();fr.lag=0;/* it follows: whoever runs in zigzags is never quite caught up with, and was pulled back for that */}
  if(!fr.path.empty()){FCell t=fr.path.front();int d=t.y>g.y?0:t.y<g.y?1:t.x<g.x?2:3;const bool jumps=t==leap.land&&g==fNext(leap.land,leap.d,-2)&&fLedge(leap.edge,leap.d);if(jumps)d=leap.d;const bool far=!jumps&&abs(t.x-g.x)+abs(t.y-g.y)!=1;if(far&&++fr.lag<8)return 0;/* over a border the two numbers of a place change a frame apart */if(far||++fr.lag>40){if(getenv("HD_RTDBG"))printf("free: the original does not follow from %d,%d to %d,%d, picture at %.2f,%.2f\n",g.x,g.y,t.x,t.y,fr.p.x,fr.p.z);fr.snags++;fr.lead=true;fr.path.clear();fr.pend=0;return 0;}if(!gBusy()&&(r8(fObj()+0x18)&15)!=(u32)d+1)w8(0x02037078+2,2);return FKEY[d];}
  if(fr.hop>0){fr.hop--;if(g!=fr.c)return 0;}
  fr.lag=0;if(g!=fr.c){fr.lead=true;fr.push=-1;fr.pend=0;return k&~ARR;}   // something else moved it
  if(gBusy())return 0;
  if(fr.push>=0){const int d=fr.push;if(++fr.pushT>26){fr.push=-1;fr.rest=24;return 0;}if(fr.pushT==1){fFace(d);return 0;}return FKEY[d];}
  if(fr.pend){if(fr.pendT==0){fr.pendT=1;if(fr.pend&1){const float ax=std::fabs(fr.p.x-fr.c.x-.5f);(void)ax;int best=fr.dir;FCell at=fr.c;bool ok=fUse(fr.c.x+FDX[best],fr.c.y+FDY[best],best,true);
        for(int d=0;d<4&&!ok;d++){if(d==(fr.dir^1))continue;const bool near=d==3?fr.p.x+FR>fr.c.x+.86f:d==2?fr.p.x-FR<fr.c.x+.14f:d==0?fr.p.z+FS>fr.c.y+.86f:fr.p.z<fr.c.y+std::max(FN+.22f,(here?here->bodies.reach(fr.p.x,fr.c.y,FR,here->mapW):0)+.2f);if(near&&fUse(fr.c.x+FDX[d],fr.c.y+FDY[d],d,false)){best=d;ok=true;}}   // beside it, touching it, but looking past it
        if(!ok){const int d=fr.dir;for(int s:{0,1}){const int e=d<2?2+s:s;/* the squares left and right of the way one looks */const bool lean=e==3?fr.p.x>fr.c.x+.60f:e==2?fr.p.x<fr.c.x+.40f:e==0?fr.p.z>fr.c.y+.80f:fr.p.z<fr.c.y+.55f;FCell q{fr.c.x+FDX[e],fr.c.y+FDY[e]};if(!ok&&lean&&fOpen(q.x,q.y)&&!fEdge(fr.c,e)&&fUse(q.x+FDX[d],q.y+FDY[d],d,false)){at=q;ok=true;}}}
        if(at!=fr.c){fr.c=at;fr.path.push_back(at);fr.pendT=0;/* the picture follows */fr.pulls++;const V3 was=fr.p;fr.p.x=std::max(at.x+.02f,std::min(at.x+.98f,fr.p.x));fr.p.z=std::max(at.y+.32f,std::min(at.y+1.f,fr.p.z));fr.soft=fr.soft+was-fr.p;return 0;}
        fr.dir=best;}fFace(fr.dir);return 0;}
    const u32 q=fr.pend;if(++fr.pendT>4){fr.pend=0;fr.pass=k&~ARR&~2u;}return q;}
  if((r8(fObj()+0x18)&15)!=(u32)fr.dir+1&&!fr.moving)fFace(fr.dir);return fr.pass;}
// Over a border: by how much the numbers of the squares change. The camera of the original is a whole square off in that one frame, so the list of neighbours of the area says it.
static bool fHop(int from,int to,V3&s){if(getenv("HD_NOHOP"))return false;/* the fault of the first day, for the check */auto head=[](int id){return r32(r32(0x083526A8+4*(id>>8))+4*(id&255));};const u32 a=head(from),b=head(to),l=r32(a+0xC);if(!l)return false;for(int i=0,n=(int)r32(l);i<n&&i<8;i++){const u32 q=r32(l+4)+12*i;if((r8(q+8)<<8|r8(q+9))!=to)continue;const float off=(float)(int32_t)r32(q+4);const u32 A=r32(a),B=r32(b);switch(r8(q)){case 1:s={-off,0,-(float)r32(A+4)};return true;case 2:s={-off,0,(float)r32(B+4)};return true;case 3:s={(float)r32(B),0,-off};return true;case 4:s={-(float)r32(A),0,-off};return true;}}return false;}
// after every step of the game
static void freeAfter(){if(!fr.want)return;{static const bool tr=getenv("HD_FTRACE");if(tr&&have){u32 o=fObj(),q=0x0202063C+0x44*(r8(o+4)&63);FCell c=gCell();printf("F cam %.0f,%.0f cell %d,%d tts %d run %d flags %x dir %x act %x spr %d,%d data %d %d %d %d key %x lead %d path %d p %.2f,%.2f y %.2f fd %d mv %d\n",camX,camY,c.x,c.y,r8(0x02037078+3),r8(0x02037078+2),r8(0x02037078),r8(o+0x18),r8(o+0x1C),(int16_t)r16(q+0x20),(int16_t)r16(q+0x22),(int16_t)r16(q+0x32),(int16_t)r16(q+0x34),(int16_t)r16(q+0x36),(int16_t)r16(q+0x38),fr.was,fr.lead,(int)fr.path.size(),fr.p.x,fr.p.z,leap.y,fr.dir,fr.moving);}}const float dt=1/60.f;if(r32(CB2)!=CB2_WORLD||!have){fr.have=false;return;}V3 g=gameAt();const int id=r8(r32(SB1)+4)<<8|r8(r32(SB1)+5);
  if(!fr.have||rt.on){fr.have=true;fr.area=id;fr.g=fr.p=g;fr.off=fr.soft={0,0,0};fr.lead=true;fr.path.clear();leap=Leap();int f=(r8(fObj()+0x18)&15)-1;if(f>=0&&f<4)fr.dir=f;return;}
  if(leap.dust>0)leap.dust--;
  if(id!=fr.area){V3 s{std::round(g.x-fr.g.x),0,std::round(g.z-fr.g.z)};fHop(fr.area,id,s);fr.area=id;fr.hop=6;fr.p=fr.p+s;fr.g=fr.g+s;const int x=(int)s.x,y=(int)s.z;fr.c.x+=x;fr.c.y+=y;for(auto&q:fr.path){q.x+=x;q.y+=y;}for(FCell*q:{&leap.edge,&leap.land}){q->x+=x;q->y+=y;}for(float*q:{&leap.from,&leap.to})*q+=leap.d<2?s.z:s.x;if(flat(fr.p,g)>3.2f){fr.p=g;fr.lead=true;fr.path.clear();}}
  {float l=std::sqrt(fr.soft.x*fr.soft.x+fr.soft.z*fr.soft.z);fr.soft=l<.004f?V3{0,0,0}:fr.soft*std::max(0.f,1-std::max(.12f,.02f/l));}const V3 mv=g-fr.g;const bool went=std::fabs(mv.x)+std::fabs(mv.z)>.001f;fr.g=g;
  if(leap.on){if(gBusy())fHaste();leapStep(dt);fr.off=fr.p-g;}   // nothing stops a jump in the air
  else if(fr.lead){V3 o=fr.off+(fr.p-g-fr.off)*0.f;fr.p=g+o;float l=std::sqrt(o.x*o.x+o.z*o.z);if(l>0&&(went||gBusy()||!fIn(fr.p,gCell(),0))){float m=std::max(0.f,l-6.5f*dt);o=o*(m/l);fr.p=g+o;}fr.off=o;const int f=(r8(fObj()+0x18)&15)-1;if(f>=0&&f<4)fr.dir=f;}
  else{if(gBusy())fHaste();if(!wLocked())fWalk(dt);fr.off=fr.p-g;}}
// our hero in place of the original's: its place, and the picture for the way it goes
static bool heroJumps(){const int act=r8(fObj()+0x1C);return freeOn()&&!rt.on&&(leap.on||(!fr.lead&&gBusy()&&act>=0x14&&act<=0x17));}
static void freeSprites(){if(!freeOn()||rt.on)return;
  // the original's own dust: under the ground with it, ours is thrown up where ours comes down. It stays in the list: a place in there is also a place in the texture
  if(leap.on||leap.dust>0)for(auto&s:sprs)if(s.who<0&&s.id>=0&&gspr[s.id].tpl==0x083a5648)s.sink=99;
  const int me=r8(0x02037078+5);const V3 d=fSeen()-gameAt();const float X=d.x*16,Y=d.z*16;Spr*h=nullptr;for(auto&s:sprs)if(s.who==me&&s.cls==S_CHAR)h=&s;if(!h){leap.lost+=leap.on;return;}for(auto&s:sprs)if(&s==h||(s.who<0&&(s.cls==S_MIRROR||s.cls==S_STAND||s.cls==S_BUBBLE)&&std::abs(s.x+s.w/2-h->x-h->w/2)<=4&&std::abs(s.y+s.h/2-h->y-h->h/2)<40)){s.dx=X;s.dy=Y;}
  if(heroJumps()){h->x=112;h->y=56;h->base=0;h->hop=0;}   // the middle of the original's screen, where its hero stands: the hurried one trembles by a dot or two
  if(leap.on||!fr.lead){h->y+=h->hop;h->hop=0;h->sink=-leap.y;}   // the height is ours, not that of the original, which jumps a little earlier or later
  if(fr.lead&&!leap.on)return;const u32 o=fObj(),info=folkInfo(r8(o+5));if(!info||r16(info+8)!=h->w||r16(info+10)!=h->h)return;const bool still=r8(info+0xC)>>6&1,run=fr.moving&&fTop()>5&&(r8(0x02037078)&1);bool flip=false;const int a=(still||!fr.moving?0:run?20:4)+fr.dir,f=folkFrame(info,a,fr.moving?(int)(fr.step*(run?8:16)):0,flip);const u32 im=r32(r32(info+0x1C)+8*f);if(im>>25!=4)return;
  const u32*c=pal+256+(r16(0x0202063C+0x44*(r8(o+4)&63)+4)>>12)*16;u32*q=&sprites[(h->slot/8)*64*512+(h->slot%8)*64];for(int y=0;y<h->h;y++)std::fill(q+y*512,q+y*512+h->w,0);for(int ty=0;ty<h->h/8;ty++)for(int tx=0;tx<h->w/8;tx++)tile8(q+ty*8*512+(flip?h->w/8-1-tx:tx)*8,512,here->rom_+((im+32*(ty*(h->w/8)+tx))&0xffffff),c,flip,false);
  folkCover(q,h->w,h->h,(int)std::lround(camX+h->x+X),(int)std::lround(camY+h->y+Y));}
std::string engineFreeLine(){char b[200];FCell g=gCell();snprintf(b,200,"free lead %d at %.2f,%.2f cell %d,%d original %d,%d path %d dir %d level %d push %d snags %d",fr.lead,fr.p.x,fr.p.z,fr.c.x,fr.c.y,g.x,g.y,(int)fr.path.size(),fr.dir,fr.lv,fr.push,fr.snags);return b;}
static bool freeCalm(){return !freeOn()||(!leap.on&&fr.path.empty()&&!gBusy());}
static int heroLooks(){return freeOn()?fr.dir+1:r8(fObj()+0x18)&15;}
static V3 stoodAt(){return freeOn()?fSeen():gameAt();}   // where a fight begins
// tests: anything that must never be ("" = all is well)
std::string engineFreeFault(){if(!freeOn()||rt.on||fr.lead||leap.on||r32(CB2)!=CB2_WORLD)return "";char b[160];const u16 v=fMap(fr.c.x,fr.c.y);if((v>>10&3)&&gCell()!=fr.c){snprintf(b,160,"stands in something solid at %.2f,%.2f",fr.p.x,fr.p.z);return b;}if(!fIn(fr.p,fr.c,.08f)){snprintf(b,160,"at %.2f,%.2f but counted in %d,%d",fr.p.x,fr.p.z,fr.c.x,fr.c.y);return b;}if(fr.path.size()>4){/* two may be waiting when a step over a corner adds two more */snprintf(b,160,"the original is %d squares behind",(int)fr.path.size());return b;}
  for(int i=0;i<4;i++){int x=(int)std::floor(fr.p.x+(i&1?FR:-FR)),y=(int)std::floor(fr.p.z+(i&2?FS:-FN));if((fMap(x,y)>>10&3)&&fHit(fr.p)>12){snprintf(b,160,"the feet are in something solid at %.2f,%.2f (%d)",fr.p.x,fr.p.z,fHit(fr.p));return b;}}return "";}
void engineFreeAt(float o[4]){o[0]=fSeen().x;o[1]=fSeen().z;o[2]=fr.moving;o[3]=fr.lead||rt.on||!fr.have;}
// test: our hero alone, the game itself does not move: from the middle of a square they walk as far as they can in one direction without leaving it
bool engineTestLean(int x,int y,float sx,float sy){
  if(!freeOn())return false;
  fr.lead=false;fr.path.clear();fr.pend=0;fr.push=-1;fr.soft={0,0,0};
  fr.c={x,y};fr.p={x+.5f,0,y+.88f};
  const int h=fMap(x,y)>>12;if(h&&h!=15)fr.lv=h;
  if(fHit(fr.p)>0||!fOpen(x,y))return false;
  fr.sx=sx;fr.sy=sy;
  for(int i=0;i<40&&(sx||sy);i++){
    const V3 was=fr.p;const int dir=fr.dir;
    fWalk(1/60.f);
    if(fr.c!=FCell{x,y}){fr.c={x,y};fr.p=was;fr.dir=dir;break;}}
  fr.path.clear();fr.push=-1;fr.moving=false;fr.sx=fr.sy=0;
  return true;}

// test: the squares of this area as letters: # solid, v ^ < > a ledge one jumps down that way
std::string engineTestLedges(){
  std::string o;
  const int w=(int)r32(VMAP)-15,h=(int)r32(VMAP+4)-14;
  for(int y=0;y<h;y++){
    char b[16];snprintf(b,16,"%3d ",y);o+=b;
    for(int x=0;x<w;x++){
      const int k=fBeh(x,y);
      o+=k>=0x38&&k<=0x3B?"><^v"[k-0x38]:fMap(x,y)>>10&3?'#':'.';}
    o+='\n';}
  return o;}
// test: how many jumps down ledges so far, and how often the hero was not found in the original's picture meanwhile
void engineTestLeaps(int o[2]){o[0]=leap.count;o[1]=leap.lost;}

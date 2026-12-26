// Creatures that can be seen living where the original only rolls dice, and the first of the team walking along.
// Who lives where, how often and at which level comes from the game's own lists, and so does where they may be: tall grass, the floor of a cave, open water. They come out there, walk there and chase only there; only the fight itself goes anywhere.
// Touching one starts the game's own encounter with exactly that creature, so catching, winning and losing stay the original's business.
enum{W_OUT,W_STAND,W_HOP,W_SEE,W_FLEE,W_CHASE,W_PUZZLED,W_DIVE};enum{M_CALM,M_SHY,M_ANGRY};enum{K_NONE,K_ALERT,K_ASK,K_HEART,K_DROP,K_NOTE};
static bool stHidesMate();static void stFeet(const std::function<void(V3,float)>&);static bool wildOn=false,palOn=false;
static const int ROAMERS=18,ROAM_SLOT=64,MOST_ANGRY=3;   // places on the sheet for creatures in the wild: two pictures each, from ROAM_SLOT on (slotTop); how many of them may be of the kind that attacks
struct Roam{RtMon m;int slot=0,area=0,kind=1,lv=1,st=W_OUT,mood=M_CALM,mark=K_NONE;float t=0,wait=1,len=.3f,hop=.2f,markT=0,life=0,size=1/38.f;V3 to,look{0,0,1},home;bool seen=false,gone=false,in=false,beast=false;u32 pid=0;};   // kind: 1 grass and caves, 2 water. pid: the number that decides its colour, its shape and its nature. beast: the one that roams the whole country. area: where it lives; its place is counted from the area the hero is in
static std::vector<Roam> waiters;   // the legendary creature that waits in one place, if there is one here (legends.h)
enum{H_PLAIN,H_CAUGHT,H_CHARGE};static std::vector<Roam> roam;static struct{int on=-1;float t=0;int how=H_PLAIN;bool go=false;} meet;   // on: which creature the hero has touched; go: the game has started the encounter
static struct{RtMon m;bool in=false;int mi=-1;u32 who=0;float size=1/38.f,still=0,step=0,wait=2,markT=0,act=0,hidden=0,back=0;bool front=false;int mark=K_NONE;V3 look{0,0,1},off{0,0,0};float side=1;std::deque<V3> trail;
  bool air=false;V3 airA{0,0,0},airB{0,0,0};float airT=0,airLen=1,airHigh=0;   // in one jump over a ledge
} mate;
static V3 wHero;static float wSpeed=0,wQuiet=0,wSec=0;static bool wHidden=false,wHave=false,wNear=false,wSurf=false;static int wArea=-1;static u32 wLand=0,wWater=0;
static_assert(ROAM_SLOT+2*ROAMERS<=100,"the fields of the walking ones end at 1408 (slotTop)");
static float drawSize(const RtMon&m,float most=9){return std::min(m.full,most/std::max(8,m.bx[0].y1-m.bx[0].y0));}
static float airOf(const RtMon&m){return floats(m.sp)?.24f+.05f*std::sin(rt.T*3.3f+m.slot):0;}   // the ones that never touch the ground
// ---------- where they live ----------
// The next area lies beside this one in the same count of squares. nullptr: there is none
static const Area* areaAt(int& x,int& y){
  for(auto& s:stand){const Area& a=*s.a;if(&a==here.get()||!a.ready||x<s.x||y<s.y||x>=s.x+a.mapW||y>=s.y+a.mapH)continue;x-=s.x;y-=s.y;return &a;}
  return nullptr;
}
// What the game lets appear on a square: 1 grass and caves, 2 water, 0 nothing
static int lives(int x,int y){
  if(!here)return 0;
  if(x<0||y<0||x>=mapW||y>=mapH){
    const Area* a=areaAt(x,y);if(!a)return 0;
    const u16 c=a->cells[(size_t)y*a->mapW+x];if(c>>10&3)return 0;
    const int m=c&0x3ff;return r32(r32((m<640?a->curTs1:a->curTs2)+0x14)+4*(m<640?m:m-640))>>24&7;
  }
  const size_t j=(size_t)(y+EXT)*(mapW+2*EXT)+x+EXT;if(j>=grid.size()||(grid[j]>>10&3))return 0;
  return here->attr(grid[j]&0x3ff)>>24&7;
}
static bool unmanned(int x,int y){for(int i=0;i<16;i++){u32 o=0x02036E38+0x24*i;if((r8(o)&1)&&i!=r8(0x02037078+5)&&(int16_t)r16(o+0x10)-7==x&&(int16_t)r16(o+0x12)-7==y)return false;}return true;}
static bool walkable(int x,int y,int lv){if(x<0||y<0||x>=mapW||y>=mapH)return false;int W=mapW+2*EXT;size_t j=(size_t)(y+EXT)*W+x+EXT;if(j>=grid.size()||j>=lastKind.size()||(grid[j]>>10&3))return false;int k=lastKind[j],h=grid[j]>>12&15;if(k==1||k==2||k==8||k==17)return false;if(lv&&h&&h!=15&&h!=lv)return false;return unmanned(x,y);}
static bool ledgeAt(V3 p){int x=(int)std::floor(p.x),y=(int)std::floor(p.z-.1f),W=mapW+2*EXT;size_t j=(size_t)(y+EXT)*W+x+EXT;if(x<-EXT||y<-EXT||j>=grid.size()||!here)return false;int b=here->attr(grid[j]&0x3ff)&0x1ff;return b>=0x38&&b<=0x3b;}
static int levelAt(V3 p){int W=mapW+2*EXT;size_t j=(size_t)((int)std::floor(p.z-.1f)+EXT)*W+(int)std::floor(p.x)+EXT;int h=j<grid.size()?grid[j]>>12&15:0;return h==15?0:h;}
static bool freeAt(V3 p,int lv){return walkable((int)std::floor(p.x),(int)std::floor(p.z-.1f),lv);}
static int kindUnder(V3 p){return lives((int)std::floor(p.x),(int)std::floor(p.z-.1f));}
// Room for a creature: all of its feet on squares where the game lets its kind appear
static bool roomAt(V3 p,int kind,int lv){for(float x:{-.24f,.24f})for(float z:{-.10f,.02f})if(lives((int)std::floor(p.x+x),(int)std::floor(p.z+z))!=kind)return false;int x=(int)std::floor(p.x),y=(int)std::floor(p.z-.1f);return kind==2||x<0||y<0||x>=mapW||y>=mapH?unmanned(x,y):walkable(x,y,lv);}
static void readLists(){int g=r8(r32(SB1)+4),n=r8(r32(SB1)+5);wLand=wWater=0;for(u32 a=0x083C9CB8;r8(a)!=0xff;a+=20)if(r8(a)==g&&r8(a+1)==n){wLand=r32(a+4);wWater=r32(a+8);break;}if(wLand||wWater){callGame(0x0807F6CC,g,n);if(callRet&0xff)wLand=wWater=0;}}   // ghosts nobody can see through stay unseen: the game keeps its dice there
static bool repelled(int lv){callGame(0x0808310C,lv);return !(callRet&0xff);}
static int moodOf(int sp){u32 b=0x08254784+28*sp;int hp=r8(b),at=r8(b+1),df=r8(b+2),se=r8(b+3),t=r8(b+6),t2=r8(b+7);auto wild=[](int q){return q==1||q==3||q==16||q==17;};int shy=se-at,cross=at-(df+hp)/2+(wild(t)||wild(t2)?15:0);return se>=55&&shy>=30?M_SHY:cross>=12?M_ANGRY:se>=55&&shy>=10?M_SHY:M_CALM;}
static void leaves(V3 p,int n){int k=tallAt(p)?0:kindUnder(p)==2?1:2;static const V3 A[]={{.45f,.72f,.25f},{.75f,.92f,1.15f},{.8f,.74f,.6f}},B[]={{.3f,.5f,.2f},{.4f,.65f,.95f},{.6f,.55f,.45f}};for(int i=0;i<n;i++)part(p+V3{frr(-.35f,.35f),.2f,frr(-.15f,.15f)},{frr(-1.4f,1.4f),frr(1.2f,2.7f),0},.55f,.08f,.05f,A[k],B[k],k==0?6:8,0,k<2?-6.f:0.f,k<2?0.f:2.5f);}
struct Legend{int number,species,level,area,x,y;bool sea,league,roams;int first[2];};   // legends.h
static const Legend*legendRoams();static u32 legendNumber(const Legend&);
#include "meadow.h"
// ---------- what they do ----------
static void turnBody(RtMon&m,V3 look){m.face=look;if(std::fabs(look.x)>.18f)m.dir=look.x>0?1:-1;if(look.z<-.55f)m.away=true;else if(look.z>-.25f)m.away=false;}
static bool hopTo(Roam&r,V3 to,float len,float high){r.to=to;r.m.from=r.m.p;r.len=len;r.hop=high;r.look=dirTo(r.m.p,to);r.t=0;return true;}
static bool nextHop(Roam&r,V3 way,float step,float len,float high,bool closer=false){int lv=levelAt(r.m.p);for(int i=0;i<9;i++){float a=(i+1)/2*.45f*(i&1?1:-1);V3 d{way.x*std::cos(a)-way.z*std::sin(a),0,way.x*std::sin(a)+way.z*std::cos(a)},q=r.m.p+d*step;bool ok=roomAt(q,r.kind,lv);for(int k=1;k<10&&ok;k++)ok=kindUnder(mixv(r.m.p,q,k*.1f))==r.kind;if(!ok||(closer&&flat(q,wHero)>flat(r.m.p,wHero)-.12f))continue;hopTo(r,q,len,high);return true;}return false;}   // false: no way on without leaving the grass
static void mark(Roam&r,int k,float t){r.mark=k;r.markT=t;}
static int calm_=0;static void touch(int i,int how){if(meet.on>=0)return;calm_=0;if(getenv("HD_RTDBG"))printf("touched %d, %s\n",roam[i].m.sp,how==H_CAUGHT?"from behind":how==H_CHARGE?"it charged":"face to face");meet.on=i;meet.t=0;meet.how=how;meet.go=false;}
static void stepRoam(int i,float dt,bool calm){Roam&r=roam[i];RtMon&m=r.m;r.t+=dt;r.life-=dt;r.markT-=dt;m.t+=dt;m.sq=std::max(0.f,m.sq-dt*1.6f);float d=flat(m.p,wHero);V3 to=dirTo(m.p,wHero);const bool in=d<16&&kindUnder(wHero)==r.kind&&wSurf==(r.kind==2);   // in: the hero stands where the game lets an encounter happen
  if(r.st!=W_DIVE&&kindUnder(m.p)!=r.kind){r.st=W_DIVE;r.t=0;}   // the area changed under it (the squares of the new one can arrive a frame after its name)
  auto fly=[&]{float q=cl01(r.t/r.len);m.p=mixv(m.from,r.to,q);m.p.y=0;const bool steps=strides(m)&&flat(m.from,r.to)>.2f;m.y=steps?0:std::sin(q*3.14159f)*r.hop*heft(m.sp);if(q>=1){m.y=0;if(!steps)m.sq=std::max(m.sq,.12f);if(tallAt(m.p)||r.kind==2)leaves(m.p,2);return true;}return false;};
  // Seeing: the front half of the world, close by. Hearing: whoever runs, from any side.
  bool sees=!calm&&(d<(r.beast?6.f:4.1f)&&(r.look.x*to.x+r.look.z*to.z)>.25f),hears=!calm&&wSpeed>5.2f&&d<3.4f;
  if(!r.seen&&(sees||hears)&&(r.st==W_STAND||r.st==W_HOP)&&m.y<.06f){r.seen=true;if(r.mood!=M_CALM||fr01()<.5f){r.st=W_SEE;r.t=0;m.y=0;r.look=to;mark(r,r.mood==M_CALM?K_ASK:K_ALERT,.8f);}}
  if(r.seen&&r.st==W_STAND&&(d>7.5f||(in&&!r.in)))r.seen=false;r.in=in;   // whoever steps into the grass is news again
  switch(r.st){
  case W_OUT:m.alpha=ease(r.t/.22f);m.y=std::sin(cl01(r.t/.42f)*3.14159f)*.55f;if(r.t>.42f){m.alpha=1;m.y=0;m.sq=.25f;r.st=W_STAND;r.t=0;leaves(m.p,3);}break;
  case W_STAND:if((r.wait-=dt)<=0){float x=fr01();if(x<.30f){r.look={m.dir*-1.f,0,frr(-.2f,.8f)};r.wait=frr(.5f,1.3f);}else if(x<.42f){r.to=m.from=m.p;r.len=.26f;r.hop=.16f;r.t=0;r.st=W_HOP;}else{V3 w=flat(m.p,r.home)>2.6f?dirTo(m.p,r.home):norm(V3{frr(-1,1),0,frr(-.8f,.8f)});const bool feet=strides(m);if(nextHop(r,w,frr(.55f,.95f),feet?.62f:.34f,.24f))r.st=W_HOP;else r.wait=frr(.4f,1.f);}}break;
  case W_HOP:if(fly()){r.st=W_STAND;r.t=0;r.wait=fr01()<.55f?(strides(m)?0:.10f):frr(.7f,2.2f);/* whoever walks takes the next step at once */}break;
  case W_SEE:{float h=.5f;m.y=r.t<.26f?std::sin(r.t/.26f*3.14159f)*.30f:0;r.look=to;if(r.t>h){r.t=0;if(r.mood==M_SHY){r.wait=r.beast?2:4;r.st=nextHop(r,to*-1.f,.85f,.17f,.22f)?W_FLEE:W_DIVE;}else if(r.mood==M_ANGRY){bool alone=true;for(auto&o:roam)alone&=o.st!=W_CHASE;/* one at a time, however many live here */r.wait=4.6f;if(alone&&nextHop(r,to,.62f,.145f,.13f,true)){r.st=W_CHASE;callGame(0x08071E3C,m.sp,(u32)0,90);}else{r.st=W_STAND;r.wait=1.1f;}}else{r.st=W_STAND;r.wait=.9f;}}}break;
  case W_FLEE:if(fly()){r.wait-=1;if(r.wait<=0||!nextHop(r,to*-1.f,.85f,.17f,.22f)){r.st=W_DIVE;r.t=0;}}break;
  case W_CHASE:r.wait-=dt;if(fly()&&(r.wait<=0||d>7.5f||calm||!nextHop(r,to,.62f,.145f,.13f,true))){r.st=W_PUZZLED;r.t=0;r.look=to;mark(r,K_ASK,1.1f);}break;   // the edge of the grass is as far as it goes
  case W_PUZZLED:if(r.t>1.2f){r.st=W_STAND;r.t=0;r.wait=.8f;}break;
  case W_DIVE:if(r.t<dt*1.5f)leaves(m.p,10);m.y=std::sin(cl01(r.t/.3f)*3.14159f)*.35f;m.alpha=1-ease((r.t-.08f)/.24f);if(r.t>.36f)r.gone=true;break;}
  turnBody(m,r.look);
  if(in&&r.area==wArea&&!calm&&meet.on<0&&r.st!=W_OUT&&r.st!=W_DIVE&&d<(r.st==W_CHASE?.80f:.72f))touch(i,!r.seen?H_CAUGHT:r.st==W_CHASE?H_CHARGE:H_PLAIN);
  if(m.shiny&&m.alpha>.9f&&fr01()<.05f)part(m.p+V3{frr(-.4f,.4f),frr(.2f,.9f),.1f},{0,.5f,0},.5f,.10f,.01f,{3.2f,3.f,1.8f},{2.f,1.6f,.6f},2);
}
// ---------- the one that walks along ----------
static const bool oldMate=getenv("HD_MATE")&&!atoi(getenv("HD_MATE")),lostMate=getenv("HD_LOST");   // tests: as it was; the companion loses the hero in every fight and finds no side free
static int mateNear=0;static void mateTalk(){mate.act=.001f;mate.look=dirTo(mate.m.p,wHero);float f=mate.m.hp/std::max(1,mate.m.maxhp);callGame(0x08071E3C,mate.m.sp,(u32)0,f<.3f?70:110);mate.mark=f<.3f?K_DROP:K_HEART;mate.markT=1.7f;mate.still=0;}
static bool healMate();   // heal.h: it is in its ball, or on the way
// The arc of a jump, 0..1..0. Over rocks it is rounder, so that the feet are up before the rocks begin.
static float leapArc(float u,float high){const float a=4*u*(1-u);return high>1?1-(1-a)*(1-a):a;}
// The companion at a ledge: it does not walk through it but waits above until the hero is down and out of the way, and then jumps after them in one leap.
// Whoever stays right below it gets company beside them after a moment. true: this frame is done.
static bool mateLeap(float dt,V3 next,size_t j){
  RtMon&m=mate.m;
  if(!mate.air){
    if(ledgeAt(m.p)||!ledgeAt(next))return false;
    size_t i=j;
    while(i<mate.trail.size()&&!ledgeAt(mate.trail[i]))i++;
    while(i<mate.trail.size()&&ledgeAt(mate.trail[i]))i++;
    // a little further than the first free place: there the feet would still touch the bank
    size_t to=i;
    while(to+1<mate.trail.size()&&flat(mate.trail[i],mate.trail[to])<.30f)to++;
    bool there=to<mate.trail.size()&&freeAt(mate.trail[to],0)&&flat(mate.trail[to],wHero)>.62f;
    V3 land=there?mate.trail[to]:V3{0,0,0};
    if(there&&freeAt(land+mate.off,0))land=land+mate.off;
    if(!there&&mate.still>.35f&&i<mate.trail.size())for(float far:{1.05f,.8f})for(float q:{mate.side,-mate.side}){
      const V3 d=dirTo(m.p,wHero),w=std::fabs(d.z)>std::fabs(d.x)?V3{q*far,0,0}:V3{0,0,q*far};
      if(!there&&freeAt(wHero+w,0)&&freeAt(wHero+w*.5f,0)){land=wHero+w;there=true;}}
    if(!there){m.y*=.78f;mate.look=dirTo(m.p,wHero);turnBody(m,mate.look);return true;}
    mate.air=true;mate.airA=m.p;mate.airB=land;mate.airT=0;
    mate.airLen=std::max(.20f,std::min(.42f,flat(m.p,land)/std::max(4.6f,wSpeed*1.1f)));
    const V3 mid=mixv(m.p,land,.5f);
    mate.airHigh=cellKind((int)std::floor(mid.x),(int)std::floor(mid.z-.1f))==Area::CLIFF?1.25f:.32f+.6f*mate.airLen;
    puff(m.p,3,.6f);}
  mate.airT+=dt;
  const float u=std::min(1.f,mate.airT/mate.airLen);
  m.p=mixv(mate.airA,mate.airB,u);m.y=mate.airHigh*leapArc(u,mate.airHigh);
  mate.step+=dt*4;mate.look=dirTo(mate.airA,mate.airB);
  if(u>=1){mate.air=false;m.y=0;m.sq=.12f;puff(m.p,6,.9f);}
  turnBody(m,mate.look);
  return true;}
static void mateStep(float dt,bool foot,bool quiet){if(!mate.in||healMate())mate.air=false;if(healMate())return;int mi=nextAble(-1);bool want=palOn&&foot&&mi>=0;RtMon&m=mate.m;m.t+=dt;mate.markT-=dt;m.sq=std::max(0.f,m.sq-dt*1.6f);
  if(want){u32 a=PARTY+100*mi,who=r32(a)^r16(a+0x58)<<8^r8(a+0x54)<<24;if((who!=mate.who||mi!=mate.mi)&&whole(a)){int sp=dec(a,sub(a,0))&0xffff;bool same=mate.in&&sp==m.sp&&mi==mate.mi;V3 p=m.p;if(sp>0&&sp<412){RtMon n;setMon(n,48,a,0,0,{});n.p=p;n.alpha=same?1:0;n.dir=m.dir;n.away=m.away;m=n;if(!same)mate.size=drawSize(m);mate.who=who;mate.mi=mi;if(!same)mate.in=false;}}m.hp=r16(a+0x56);float s=drawSize(m,r8(MAPHDR+0x17)==8?2.5f:9.f);mate.size+=(s-mate.size)*.10f;m.px=mate.size;}   // in a room nobody is as big as outside
  if(!want||mate.who==0){m.alpha=std::max(0.f,m.alpha-dt*5);if(m.alpha<=0)mate.in=false;mate.trail.clear();return;}
  if(mate.trail.empty()||flat(mate.trail.back(),wHero)>.008f){if(!mate.trail.empty()&&flat(mate.trail.back(),wHero)>.7f){mate.trail.clear();mate.in=false;m.alpha=0;}mate.trail.push_back(wHero);mate.still=0;}else mate.still+=dt;
  const float gap=std::max({1.05f,.62f+(m.bx[0].x1-m.bx[0].x0)*mate.size*.42f,mate.front?1.15f*(m.bx[0].y1-m.bx[0].y0)*mate.size:0});if(!mate.in&&mateNear>0)for(V3 q:{V3{-gap,0,0},V3{gap,0,0},V3{0,0,gap},V3{0,0,-gap}}){bool ok=true;for(int i=1;i<=6&&ok;i++)ok=freeAt(wHero+q*(i/6.f),0);if(!ok)continue;mate.trail.clear();for(int i=12;i>=0;i--)mate.trail.push_back(wHero+q*(1.01f*i/12.f));break;}   // back from the game's own screens (a catch): it stands beside the hero at once, not only after the first steps
  if(mateNear>0&&(mate.in||oldMate))mateNear--;   // where no side is free it is tried again after every step
  float L=0;size_t k=mate.trail.size()-1;V3 at=mate.trail.back();while(k>0&&L<gap){float s=flat(mate.trail[k],mate.trail[k-1]);if(L+s>=gap){at=mixv(mate.trail[k],mate.trail[k-1],(gap-L)/std::max(s,1e-5f));L=gap;break;}L+=s;k--;at=mate.trail[k];}size_t j=0;{float best=1e9f;for(size_t i=0;i<=k;i++){float q=flat(mate.trail[i],m.p);if(q<best-1e-4f){best=q;j=i;}}if(!mate.in)j=k;}while(j>24){mate.trail.pop_front();k--;j--;}   // steps are forgotten only once it has passed them: after a fight elsewhere it still needs the whole way back
  const bool oneStep=!oldMate&&mate.still>.5f&&L>.9f;   // the hero took one step and stands: a whole square is room enough to come out
  if(!mate.in){if(L<gap*.98f&&!oneStep){m.alpha=0;return;}mate.in=true;m.p=at;m.st=S_IDLE;m.t=0;mate.act=0;mate.look=dirTo(at,wHero);V3 c=m.p+V3{0,.5f,.1f};if(!mateNear){part(c,{0,0,0},.32f,.2f,.9f,{1.9f,1.9f,2.3f},{.6f,.8f,1.6f},1);for(int i=0;i<10;i++)part(c,rv(1.8f),.4f,.07f,.02f,{3.f,3.f,3.4f},{.8f,1.f,2.f},0,1,0,2);mate.hidden=0;if(!quiet)rtSE(15);}mate.hidden=0;}
  {V3 w=dirTo(at,wHero);float up=std::fabs(w.z)>.8f?1.f:0.f;if(wSpeed>.5f)mate.front=false;if(up&&L>=gap*.9f){for(float s:{mate.side,-mate.side}){V3 q=at+V3{s*std::max(.58f,.36f+.46f*(m.bx[0].x1-m.bx[0].x0)*mate.size),0,w.z*.28f};if(freeAt(q,0)&&freeAt(q+V3{s*.2f,0,0},0)){if(s!=mate.side)mate.side=s;mate.off=mate.off+(q-at-mate.off)*.10f;up=2;break;}}}if(up<2){mate.off=mate.off*.90f;if(up>0&&w.z<0&&wSpeed>.5f)mate.front=true;}if(!freeAt(at+mate.off,0))mate.off=mate.off*.5f;if(freeAt(at+mate.off,0))at=at+mate.off;}   // walking up or down the screen it keeps to one side, or one would hide the other; where there is no room beside, a big one stays further back
  m.alpha=std::min(1.f,m.alpha+dt*5);float d=flat(m.p,at);
  if(mate.air&&mateLeap(dt,m.p,j))return;
  if(mate.act>0){mate.act+=dt;m.y=mate.markT>0&&mate.mark==K_HEART?std::fabs(std::sin(mate.act*7.5f))*.34f*(mate.act<.84f?1:0):m.y*.8f;mate.look=dirTo(m.p,wHero);if(mate.act>1.2f||wSpeed>.5f)mate.act=0;turnBody(m,mate.look);return;}
  // never straight through a corner: if something solid is in between it follows the steps of the hero, and if even those are cut off (a fight ended elsewhere) it goes into its ball and comes out again
  auto ok=[&](V3 q){if(freeAt(q,0)||ledgeAt(q))return true;for(auto&p:mate.trail)if(flat(p,q)<.22f)return true;return false;};
  if(!ok(m.p)){if(flat(m.p,wHero)>3){puff(m.p,6,.5f);mate.in=false;m.alpha=0;return;}V3 w=dirTo(m.p,mate.trail[std::min(j,mate.trail.size()-1)]);m.p=m.p+w*(dt*3.4f);mate.step+=dt*12;m.y=std::fabs(std::sin(mate.step))*.30f;mate.look=w;turnBody(m,mate.look);return;}   // the fight ended on a rock: it hops down to the way back
  if(d>.02f&&L>=gap*.98f){auto clear=[&](V3 a,V3 b){int n=(int)std::ceil(flat(a,b)/.12f);for(int i=1;i<=n;i++)if(!ok(mixv(a,b,i/(float)n)))return false;return true;};
    if(!clear(m.p,at)){bool found=false;for(size_t i=std::min(k,mate.trail.size()-1)+1;i-->0;)if(flat(m.p,mate.trail[i])>.03f&&clear(m.p,mate.trail[i])){at=mate.trail[i];d=flat(m.p,at);found=true;break;}if(!found){puff(m.p,6,.5f);mate.in=false;m.alpha=0;return;}}}
  if(d>.02f&&L>=gap*.98f){float sp=std::max(wSpeed*1.02f,2.4f)*(d>.5f?1.5f:1);V3 b=m.p;if(!oldMate&&mateLeap(dt,m.p+dirTo(m.p,at)*std::min(d,sp*dt+.18f),j))return;m.p=m.p+dirTo(m.p,at)*std::min(d,sp*dt);m.p.y=0;float mv=flat(b,m.p);mate.step+=mv*3.5f;mate.look=mate.look*.80f+dirTo(b,m.p)*.20f;mate.wait=frr(1.6f,3.2f);
    m.y=strides(m)?0:std::fabs(std::sin(mate.step))*(m.hp<m.maxhp*.3f?.05f:.13f);if(ledgeAt(m.p)||cellKind((int)std::floor(m.p.x),(int)std::floor(m.p.z-.1f))==17)m.y=std::max(m.y,.45f);if(tallAt(m.p)&&fr01()<.10f)leaves(m.p,1);}
  else{m.y*=.78f;mate.wait-=dt;if(mate.wait<=0){float x=fr01();if(x<.45f)mate.look=dirTo(m.p,wHero);else if(x<.8f)mate.look={m.dir*-1.f,0,.6f};else{m.y=.16f;m.sq=.1f;}mate.wait=frr(1.4f,3.6f);}}
  // whoever turns round and walks through it: it steps aside for a moment
  {float n=flat(m.p,wHero);if(n<.62f&&wSpeed>.5f){V3 e=dirTo(wHero,m.p),s{e.z,0,-e.x};V3 q=m.p+s*(dt*2.6f);if(freeAt(q,0))m.p=q;}}
  turnBody(m,mate.look);}
static V3 landing(V3 at,V3 best);static bool wLocked();
#include "rest.h"
#include "legends.h"
// ---------- every sixtieth of a second ----------
static bool freeCalm();static int heroLooks();static bool wLocked(){return r8(0x03000F9C)!=0;}
static void wildClear(){roam.clear();waiters.clear();livings.clear();meadowNew();meet.on=-1;mate.in=false;mate.trail.clear();mate.m.alpha=0;wHave=false;wQuiet=0;}
// The dice in the grass rest while creatures can be seen there. The switch is the game's own, and it is put back after every frame, so that no stored game ever carries it.
static bool wReplay(){return r8(0x020386DC)==1;}   // the game shows what happened last time: no encounters
static bool wDice(){if(!wildOn||!(wLand||wWater)||r32(CB2)!=CB2_WORLD||wReplay())return false;C->busWrite8(C,0x020386DC,1);return true;}
static void wDiceBack(){C->busWrite8(C,0x020386DC,0);}
// The button in front of the companion is for the companion, unless the game itself has something there: a person, a sign.
static uint32_t wildKeys(uint32_t k){static uint32_t was=0;static bool eat=false;uint32_t down=k&~was;was=k;if(meet.on>=0||legend.touched)return 0;if(!(k&1))eat=false;
  if((down&1)&&!waiters.empty()&&!rt.on&&r32(CB2)==CB2_WORLD&&!wLocked()&&wSpeed<.3f){const int d=heroLooks();const V3 f=d==1?V3{0,0,1}:d==2?V3{0,0,-1}:d==3?V3{-1,0,0}:V3{1,0,0};if(freeAt(wHero+f,0)&&legendTalk(f)){eat=true;return k&~1u;}}
  if((down&1)&&palOn&&mate.in&&!rt.on&&r32(CB2)==CB2_WORLD&&!wLocked()&&wSpeed<.3f&&mate.act<=0){int d=heroLooks();V3 f=d==1?V3{0,0,1}:d==2?V3{0,0,-1}:d==3?V3{-1,0,0}:V3{1,0,0},e=dirTo(wHero,mate.m.p);if(flat(wHero,mate.m.p)<1.8f&&e.x*f.x+e.z*f.z>.35f&&freeAt(wHero+f,0)){mateTalk();eat=true;}}return eat?k&~1u:k;}
static void newcomerStep(){   // the game's own dice know the newcomers as well, whether creatures can be seen or not
  if(r32(CB2)!=CB2_WORLD){listsRestore();return;}   // the Pokédex shows from these lists who lives where
  if(!r32(SB1)||rt.on)return;
  newcomerDeal(r8(r32(SB1)+4)<<8|r8(r32(SB1)+5),!wLocked()&&meet.on<0);}
static void wildStep(){const float dt=1/60.f;clockTick(clockMode==TOD_CLOCK&&begun&&r32(CB2)==CB2_WORLD&&!wLocked()&&!rt.on);if(!nightFixed)isNight=clockPart()>=2;newcomerStep();if(r32(CB2)==CB2_WORLD)restStep();if(mapOpen&&!rt.on)return;   /* nobody comes running while the map is read */if(!wildOn&&!palOn&&legend.which<0&&legend.area==(r8(r32(SB1)+4)<<8|r8(r32(SB1)+5))){if(!roam.empty()||mate.in)wildClear();return;}
  if(rt.on){   // a fight needs the ground: they are not seen meanwhile, and are where they were when it is over
    for(auto&r:waiters)r.m.alpha=std::max(0.f,r.m.alpha-dt*4);wHidden=true;for(auto&r:roam){r.m.alpha=std::max(0.f,r.m.alpha-dt*4);r.markT=0;}
    wHave=false;return;}
  if(r32(CB2)!=CB2_WORLD||!have){if(meet.on>=0){if(meet.go){roam.clear();meadowNew();}meet.on=-1;}wNear=false;wQuiet=1.2f;return;}   // the game's own screens
  int id=r8(r32(SB1)+4)<<8|r8(r32(SB1)+5);V3 h=walkAt();bool fresh=id!=wArea;
  if(fresh){V3 j=h-wHero;bool on=wNear&&wHave;wArea=id;listsOpen(id);readLists();if(on){V3 s{std::round(j.x),0,std::round(j.z)};for(auto&r:roam){r.m.p=r.m.p+s;r.to=r.to+s;r.m.from=r.m.from+s;r.m.was=r.m.was+s;r.home=r.home+s;}mate.m.p=mate.m.p+s;for(auto&p:mate.trail)p=p+s;for(auto&p:rt.parts)p.p=p.p+s;wHero=wHero+s;}else wildClear();livings.erase(id);legendArea(id);}   // walked across: everything keeps its place in the world. Through a door: a new start
  wNear=true;float mv=wHave?flat(h,wHero):0;wSpeed+=(std::min(9.f,mv*60)-wSpeed)*.35f;wHero=h;wHave=true;rt.T+=rt.tail>0?0:dt;if(!rt.parts.empty()&&here){rt.tail=std::max(rt.tail,.3f);rt.where=here->id;}
  wSurf=(r8(0x02037078)&8)!=0;wQuiet-=dt;bool foot=(r8(0x02037078)&1)!=0,busy=wLocked()||wReplay();
  if(wildOn){
    const unsigned luck=(unsigned)rand();   // how many live nearby, and how soon the next area was built, must not change the luck of a fight: the checks play the same one again
    if(wHidden){   // back from a fight: whoever stands where the hero is now has made room
      wHidden=false;for(auto&r:roam){r.seen=false;r.st=W_STAND;r.wait=frr(.6f,2);r.m.y=0;}
      roam.erase(std::remove_if(roam.begin(),roam.end(),[](Roam&r){return flat(r.m.p,wHero)<2.6f;}),roam.end());}
    if((wSec-=dt)<=0){wSec=1;if(!busy)for(auto&r:roam)if(r.st!=W_DIVE&&r.st!=W_OUT&&meet.on<0&&repelled(r.lv)){r.st=W_DIVE;r.t=0;}}
    if(here&&here->id==wArea)for(size_t i=0;i<roam.size();i++){Roam&r=roam[i];if(r.st!=W_OUT&&r.st!=W_DIVE)r.m.alpha=std::min(1.f,r.m.alpha+dt*4);stepRoam((int)i,dt,busy||wQuiet>0||nextAble(-1)<0);}   // over a border the squares arrive a picture later than the name of the area
    meadowStep(dt,busy);srand(luck);}
  else if(!roam.empty()){roam.clear();meet.on=-1;}
  if(meet.on>=0){meet.t+=dt;auto whole_=[](float v){return std::fabs(v-std::round(v))<.01f;};calm_=mv<.001f?calm_+1:0;bool still=calm_>=3&&freeCalm()&&whole_(camX/16)&&whole_((camY+88)/16)&&r8(0x02037078+3)!=1;Roam&r=roam[meet.on];
    if(meet.go){if(meet.t>4)meet.on=-1;}else if(meet.t>1.2f&&!still)meet.on=-1;else if(still&&!busy){if(kindUnder(wHero)!=r.kind)meet.on=-1;   // stepped out of the grass at the last moment
      else{const int cap=callCap;callCap=6000000;if(r.beast)callGame(0x08141EF8,0);else{callGame(0x0803DA34,0);callMore={32,1,r.pid,0,0};callGame(0x0803DA54,FOEP,r.m.sp,r.lv);}callCap=cap;   // six million: a creature of a high level goes through a long list of moves
        if(whole(FOEP)&&r8(FOEP+0x54)==r.lv)callGame(r.beast?0x0807F78C:0x0807F704,0);if(gameStartsBattle()){meet.go=true;meet.t=0;}else meet.on=-1;}}}
  {static int calm=0;calm=mv<.001f?calm+1:0;auto whole_=[](float v){return std::fabs(v-std::round(v))<.01f;};legendStep(dt,busy,calm>=3&&freeCalm()&&meet.on<0&&whole_(camX/16)&&whole_((camY+88)/16)&&r8(0x02037078+3)!=1);}
  mateStep(dt,foot,false);}
// where a creature that already stands somewhere jumps to when the fight begins: open ground in its own direction, with nothing between it and the hero
static V3 landing(V3 at,V3 best){const V3 c=dirTo(rt.hero,at);float bs=-1;for(int i=0;i<13;i++)for(float len:{3.f,2.5f,2.1f,1.6f,1.f}){float a=(i+1)/2*.28f*(i&1?1:-1);V3 d{c.x*std::cos(a)-c.z*std::sin(a),0,c.x*std::sin(a)+c.z*std::cos(a)},q=rt.hero+d*len;bool ok=q.x>1&&q.z>1&&q.x<mapW-1&&q.z<mapH-1&&!blocked(q,.35f,false);for(int s=1;s<8&&ok;s++)ok=!blocked(mixv(rt.hero,q,s/8.f),.2f,true);float sc=2-std::fabs(a)*.6f+len*.15f-(d.z>.6f?.3f:0)-(len<2?1.4f:0);/* close by only in a narrow place: better than behind a wall, where neither can reach the other */if(ok&&sc>bs){bs=sc;best=q;}}
  return best;}
// A fight begins: the one that was touched is the one that fights, from where it stands, and the companion jumps in from where it walks.
static void wildEnter(){RtMon&f=rt.foe;bool touchd=meet.on>=0&&meet.on<(int)roam.size()&&!rt.trainer&&roam[meet.on].m.sp==f.sp;
  if(touchd){Roam&r=roam[meet.on];const V3 best=landing(r.m.p,f.p);
    f.from=r.m.p;f.p=r.m.p;f.aim=best;f.st=S_LEAP;f.t=0;f.hold=meet.how==H_CAUGHT?.35f:.05f;f.y0=airOf(r.m);f.len=.42f;f.alpha=1;f.px0=r.size;f.dir=r.m.dir;f.away=r.m.away;rt.parts.clear();rt.lead=meet.how==H_CAUGHT?1:meet.how==H_CHARGE?-1:0;
    if(meet.how==H_CAUGHT){f.para=2.8f;f.think=2.6f;rtSE(16);say("You surprised wild "+f.name+"!",1.8f);}else if(meet.how==H_CHARGE){f.think=.05f;say("Wild "+f.name+" jumps at you!",1.8f);}else{f.think=.7f;say("Wild "+f.name+"!",1.6f);}V3 d=dirTo(rt.hero,best);rt.hdir=std::fabs(d.x)>std::fabs(d.z)?(d.x>0?3:2):d.z>0?0:1;rt.me.p=rt.hero+d*1.35f;if(blocked(rt.me.p,.25f,true))rt.me.p=rt.hero;roam.erase(roam.begin()+meet.on);}
  meet.on=-1;
  if(palOn&&mate.in&&mate.m.alpha>.5f&&rt.mi==mate.mi&&flat(mate.m.p,rt.hero)<3.5f){RtMon&m=rt.me;V3 c=rt.trainer?dirTo(rt.hero,rt.boss):dirTo(rt.hero,rt.foe.st==S_LEAP?rt.foe.aim:rt.foe.p),to=rt.hero;for(int i=0;i<15&&flat(to,rt.hero)<.1f;i++)for(float len:{1.35f,1.05f}){float a=(i+1)/2*.36f*(i&1?1:-1);V3 q=rt.hero+V3{c.x*std::cos(a)-c.z*std::sin(a),0,c.x*std::sin(a)+c.z*std::cos(a)}*len;if(!blocked(q,.25f,true)&&!blocked(mixv(rt.hero,q,.5f),.2f,true)){to=q;break;}}m.from=m.p=mate.m.p;m.aim=to;m.st=S_LEAP;m.t=0;m.hold=rt.trainer?1e6f:.30f;m.len=.46f;m.alpha=1;m.px0=mate.size;m.y0=airOf(mate.m);m.dir=mate.m.dir;m.away=mate.m.away;rt.walkIn=true;if(!rt.trainer)callGame(0x08071E3C,m.sp,(u32)0,110);}}
// Snorlax on the road, a legendary bird on its rock: the creature the hero spoke to is the one that fights. It comes from its own place, and its figure on the map is not drawn a second time meanwhile.
// "Who was spoken to" is the game's own number of the person or thing (as for a trainer in rtBegin); the figure comes back, or not, with what the script does after the fight.
static void standEnter(){
  leg=LegendShow();if(legendEnter())return;
  int who=r8(0x03005074)&15;V3 at{0,0,0};
  if(!who)for(auto&s:sprs)if(s.who>0&&s.w>=32&&s.h>=32&&flat(standsAt(s),rt.start)<4){who=s.who;at=standsAt(s);}   // Ho-Oh and Lugia come by themselves: nobody was spoken to, and the number still says the hero
  const u32 o=0x02036E38+0x24*who;if(!who)return;
  if(at.z==0){if(!(r8(o)&1))return;at={(int16_t)r16(o+0x10)-6.5f,0,(int16_t)r16(o+0x12)-6.12f};}
  if(flat(at,rt.start)>4)return;
  for(size_t i=0;i<rt.npc.size();)if(flat(rt.npc[i],at)<.6f)rt.npc.erase(rt.npc.begin()+i);else i++;
  for(size_t i=0;i<sprs.size();)if(sprs[i].who==who)sprs.erase(sprs.begin()+i);else i++;
  legRoom(at);RtMon&f=rt.foe;f.aim=landing(at,f.p);f.from=f.p=at;f.st=S_LEAP;f.t=0;f.hold=.35f;f.len=.5f;f.alpha=1;f.px0=f.full;f.think=.9f;rt.parts.clear();
  const V3 d=dirTo(rt.hero,f.aim);rt.hdir=std::fabs(d.x)>std::fabs(d.z)?(d.x>0?3:2):d.z>0?0:1;rt.me.p=rt.hero+d*1.35f;if(blocked(rt.me.p,.25f,true))rt.me.p=rt.hero;}
// The way on foot from one spot to another: straight if nothing is in between, else from square to square (nothing: there is none nearby)
static std::deque<V3> wayTo(V3 a,V3 b){std::deque<V3> w;bool ok=true;for(int i=0;i<=12&&ok;i++)ok=i==12||freeAt(mixv(a,b,i/12.f),0);if(ok){for(int i=0;i<=12;i++)w.push_back(mixv(a,b,i/12.f));return w;}
  auto K=[](int x,int y){return y*1024+x;};int s=K((int)std::floor(b.x),(int)std::floor(b.z-.1f)),e=K((int)std::floor(a.x),(int)std::floor(a.z-.1f));std::map<int,int> from{{s,-1}};std::deque<int> q{s};while(!q.empty()&&from.size()<400&&!from.count(e)){int c=q.front();q.pop_front();for(int d=0;d<4;d++){int x=(c&1023)+(d==0)-(d==1),y=(c>>10)+(d==2)-(d==3);if(from.count(K(x,y))||(!walkable(x,y,0)&&K(x,y)!=e))continue;from[K(x,y)]=c;q.push_back(K(x,y));}}
  if(!from.count(e))return w;w.push_back(a);for(int c=from[e];c>=0&&c!=s;c=from[c])w.push_back({(c&1023)+.5f,0,(c>>10)+.88f});w.push_back(b);std::deque<V3> f;for(size_t i=0;i+1<w.size();i++)for(int k=0;k<8;k++)f.push_back(mixv(w[i],w[i+1],k/8.f));f.push_back(b);return f;}
static bool inWall(V3 p){const int x=(int)std::floor(p.x),y=(int)std::floor(p.z-.1f),W=mapW+2*EXT;const size_t j=(size_t)(y+EXT)*W+x+EXT;return x>=0&&y>=0&&x<mapW&&y<mapH&&j<grid.size()&&(grid[j]>>10&3)&&cellKind(x,y)!=17;}
static void wildLeave(){if(!lostMate&&(rt.walkIn||rt.won)&&rt.mi==mate.mi&&rt.me.hp>0&&palOn){mate.m.p=rt.me.p;mate.m.p.y=0;mate.m.alpha=1;mate.in=true;mate.m.dir=rt.me.dir;mate.m.away=rt.me.away;mate.size=rt.me.px;V3 h{(camX+120)/16,0,(camY+88)/16-.12f};for(int i=0;i<12&&inWall(mate.m.p)&&flat(mate.m.p,h)>.1f;i++)mate.m.p=mate.m.p+dirTo(mate.m.p,h)*.1f;/* a fight may end with a foot in the wall */mate.trail=wayTo(mate.m.p,h);if(mate.trail.empty()){mate.in=false;mateNear=60;}/* no way back to him: it comes out at his side */mate.look=dirTo(mate.m.p,h);mate.still=0;}else{mate.in=false;mate.m.alpha=0;mate.trail.clear();mateNear=lostMate?0:60;}}
// ---------- drawing ----------
static void wDraw(Mesh&o,RtMon&m,float size,float hurt,bool swims=false){float keep=m.px,t=m.t,y=m.y;m.y+=airOf(m)+(swims&&!floats(m.sp)?.03f*std::sin(rt.T*2.6f+m.slot)-.10f:0);m.px=size;m.t=std::max(.01f,m.t);if(hurt<.3f)m.sq=std::max(m.sq,.16f+.05f*std::sin(rt.T*2.2f));rtDrawMon(o,m);m.px=keep;m.t=t;m.y=y;}
static void wildDraw(Mesh&o){if(!wildOn&&!palOn&&waiters.empty())return;for(auto&r:roam)if(onScreen(r.m.p,1.5f))wDraw(o,r.m,r.size,1,r.kind==2);for(auto&r:waiters)wDraw(o,r.m,r.size,1,r.kind==2);if(!rt.on&&palOn&&mate.in&&!stHidesMate()){RtMon&m=mate.m;float w=(m.bx[0].x1-m.bx[0].x0)*mate.size,in=.30f+w*.42f,want=std::fabs(m.p.x-wHero.x)<in&&std::fabs(m.p.z-wHero.z)<.75f?std::min(0.f,wHero.z-.42f-m.p.z):0;mate.back+=(want-mate.back)*.16f;V3 p=m.p;m.p.z+=mate.back;wDraw(o,m,mate.size,m.hp/std::max(1,m.maxhp));m.p=p;}}   // where the two cross, it passes behind the hero
// What the grass does around them. In a fight it is pressed down so that both are seen; otherwise it hides whoever is smaller than it is, and only its stirring gives them away (a negative strength).
static std::vector<const Roam*> nearFirst(){   // those on the screen, the nearest to the hero first
  std::vector<const Roam*> v;for(auto&r:roam)if(r.m.alpha>.02f&&onScreen(r.m.p,1.5f))v.push_back(&r);
  std::sort(v.begin(),v.end(),[](const Roam*a,const Roam*b){return flat(a->m.p,wHero)<flat(b->m.p,wHero);});return v;
}
static bool ctLies();static V3 ctBallAt();
static int wildLow(float*o,int most){int n=0;if(rt.on&&ctLies()){const V3 b=ctBallAt();o[0]=b.x;o[1]=b.z+.22f;o[2]=.95f;o[3]=cl01(1.2f-b.y);n=1;}   /* the ball lies free */auto add=[&](const RtMon&m,float size,float stir){if(n>=most||m.alpha<.3f||m.st==S_FAINT)return;float h=(m.bx[0].y1-m.bx[0].y0)*size,w=(m.bx[0].x1-m.bx[0].x0)*size;o[4*n]=m.p.x;o[4*n+1]=m.p.z+(stir>0?0:.22f);o[4*n+2]=stir>0?std::max(.45f,w*.5f+.25f):std::max(.72f,w*.5f+.42f);o[4*n+3]=stir>0?-stir*m.alpha:cl01(1.1f-h*.5f)*ease(m.alpha);n++;};
  if(rt.on){add(rt.me,rt.me.px,0);add(rt.foe,rt.foe.px,0);return n;}
  // the companion first, then those next to the hero: there are fewer places than creatures
  if(palOn&&mate.in)add(mate.m,mate.size,wSpeed>.5f?.8f:.12f);
  for(auto&r:waiters)if(r.kind==1)add(r.m,r.size,.12f);
  for(const Roam*r:nearFirst())if(r->kind==1)add(r->m,r->size,r->st==W_STAND||r->st==W_SEE||r->st==W_PUZZLED?.22f:1.f);
  return n;}
static void wildFeet(const std::function<void(V3,float)>&add){
  auto foot=[&](const RtMon&m,float size){if(m.alpha>.5f)add(m.p,(m.bx[0].x1-m.bx[0].x0)*size*.55f*(1-std::min(.5f,m.y)));};
  for(auto&r:waiters)foot(r.m,r.size);
  stFeet(add);if(!rt.on&&palOn&&mate.in&&!stHidesMate())foot(mate.m,mate.size);
  int most=6;for(const Roam*r:nearFirst())if(most-->0)foot(r->m,r->size);   // the people need places as well
}
// Little signs over their heads, built from dots like the game's own.
static void sign(float x,float y,float s,int k,float a){struct Pic{int w,h;const char*d;};static const Pic q[]={{0,0,""},{2,7,"##########..##"},{5,7,".###.#...#....#...#...#.........#.."},{7,6,".##.##.###############.#####...###.....#..."},{5,6,"..#....#...###.#####.###......"},{5,6,"...#....#....#..###.####..##.."}};static const V3 col[]={{0,0,0},{.93f,.22f,.17f},{.25f,.42f,.85f},{.95f,.27f,.38f},{.32f,.60f,.95f},{.3f,.7f,.4f}};const Pic&p=q[k];float w=p.w*s,h=p.h*s,b=s*2.2f;ui.box(x-w/2-b-1.2f,y-h-b-1.2f,w+2*b+2.4f,h+2*b+2.4f,b*1.6f,{.10f,.11f,.16f},.8f*a);ui.box(x-w/2-b,y-h-b,w+2*b,h+2*b,b*1.5f,{1,.99f,.95f},a);for(int j=0;j<p.h;j++)for(int i=0;i<p.w;i++)if(p.d[j*p.w+i]=='#')ui.rect(x-w/2+i*s,y-h+j*s,x-w/2+(i+1)*s+.15f,y-h+(j+1)*s+.15f,col[k],a,0,0,1);}
static void wildUi(const M4&vp,GLuint fin,int W,int H){bool any=mate.markT>0&&mate.mark&&mate.in&&palOn;for(auto&r:roam)any|=r.markT>0&&r.mark;if(!any)return;ui.o.clear();ui.W=W;ui.H=H;ui.k=std::min(W/951.f,H/669.f);ui.k=std::max(ui.k,std::min(W/466.f,H/678.f)*.92f*(W<H?1.f:0.f));float w=W/ui.k,h=H/ui.k;auto show=[&](const RtMon&m,float size,int k,float t,float full){V3 p=m.p+V3{0,m.y+airOf(m)+(m.bx[0].y1-m.bx[0].y0)*size+.22f,0};float q[4];for(int r=0;r<4;r++)q[r]=vp.m[r]*p.x+vp.m[4+r]*p.y+vp.m[8+r]*p.z+vp.m[12+r];float x=(q[0]/q[3]*.5f+.5f)*w,y=(.5f-q[1]/q[3]*.5f)*h,in=ease((full-t)/.12f);sign(x,y+6*(1-in),2.5f*(.6f+.4f*in),k,ease(t/.2f)*in);};
  for(auto&r:roam)if(r.markT>0&&r.mark)show(r.m,r.size,r.mark,r.markT,r.mark==K_ASK?1.1f:.8f);if(mate.markT>0&&mate.mark&&mate.in&&palOn)show(mate.m,mate.size,mate.mark,mate.markT,1.7f);uiFlush(fin,W,H);}
#if !TARGET_OS_IPHONE
// test: the keys that lead towards the nearest creature in sight, by the shortest way over squares one can walk on (0: nobody there)
uint32_t engineTestHunt(){if(rt.on||r32(CB2)!=CB2_WORLD||!wHave)return 0;int hx=(int)std::floor(wHero.x),hy=(int)std::floor(wHero.z-.1f);std::map<int,int> from;std::deque<int> q;auto K=[](int x,int y){return y*1024+x;};q.push_back(K(hx,hy));from[K(hx,hy)]=-1;int goal=-1;std::set<int> want;for(auto&r:roam)if(r.area==wArea&&r.st!=W_DIVE&&r.st!=W_OUT)want.insert(K((int)std::floor(r.m.p.x),(int)std::floor(r.m.p.z-.1f)));if(want.empty())return 0;
  while(!q.empty()&&goal<0&&from.size()<900){int c=q.front();q.pop_front();if(want.count(c)&&c!=K(hx,hy)){goal=c;break;}int x=c&1023,y=c>>10;const int D[4][2]={{1,0},{-1,0},{0,-1},{0,1}};for(auto&d:D){int X=x+d[0],Y=y+d[1];if(from.count(K(X,Y))||!(wSurf?lives(X,Y)==2&&unmanned(X,Y):walkable(X,Y,levelAt(wHero))))continue;from[K(X,Y)]=c;q.push_back(K(X,Y));}}
  if(goal<0)return 0;while(from[goal]!=K(hx,hy)&&from[goal]>=0)goal=from[goal];int dx=(goal&1023)-hx,dy=(goal>>10)-hy;return dx>0?16:dx<0?32:dy<0?64:128;}
uint32_t engineTestTalk(){if(!mate.in)return 0;V3 e=mate.m.p-wHero;return std::fabs(e.x)>std::fabs(e.z)?(e.x>0?16:32):e.z>0?128:64;}   // test: the key that turns the hero towards the companion
std::string engineWildLine(){std::string s;char b[200];static const char*N[]={"out","stands","hops","sees","flees","charges","puzzled","dives"};for(auto&r:roam){snprintf(b,96," %d/%d %s %.1f,%.1f%s;",r.m.sp,r.lv,N[r.st],r.m.p.x,r.m.p.z,r.seen?" saw":"");s+=b;}snprintf(b,200," mate %d %.2f,%.2f %.1f off %.2f,%.2f trail %.1f,%.1f (%d); hero %.1f,%.1f touched %d",mate.in?mate.m.sp:0,mate.m.p.x,mate.m.p.z,mate.m.alpha,mate.off.x,mate.off.z,mate.trail.empty()?0:mate.trail.front().x,mate.trail.empty()?0:mate.trail.front().z,(int)mate.trail.size(),wHero.x,wHero.z,meet.on);return s+b;}
// test: anything that breaks the rules: a creature outside its grass, or one that does not live here ("" = all is well)
std::string engineWildFault(){char b[120];for(auto&r:roam){if(r.st==W_DIVE)continue;auto near=[&]{for(float x:{-.06f,.06f})for(float z:{-.06f,.06f})if(kindUnder(r.m.p+V3{x,0,z})==r.kind)return true;return false;};if(!near()){snprintf(b,120,"creature %d stands outside its place at %.1f,%.1f",r.m.sp,r.m.p.x,r.m.p.z);return b;}const int L=r.kind==2?N_SURF:N_LAND;bool ok=r.beast;for(auto&l:legends)ok|=l.roams&&l.species==r.m.sp&&l.level==r.m.lv;auto fits=[&](int sp,int a,int b){ok|=sp==r.m.sp&&r.m.lv>=std::min(a,b)&&r.m.lv<=std::max(a,b);};
for(auto&s:livingIn(r.area,0).own[r.kind-1])fits(s.species,s.lowest,s.highest);for(auto&n:newcomersOf[r.area])if(n.where==L)fits(n.species,n.lowest,n.highest);if(!ok){snprintf(b,120,"creature %d level %d does not live here",r.m.sp,r.m.lv);return b;}}
  if(palOn&&mate.in&&!rt.on&&mate.m.alpha>.5f&&here){int x=(int)std::floor(mate.m.p.x),y=(int)std::floor(mate.m.p.z-.1f),k=cellKind(x,y),W=mapW+2*EXT;size_t j=(size_t)(y+EXT)*W+x+EXT;float u=mate.m.p.x-x,v=mate.m.p.z-.1f-y;if(u>.12f&&u<.88f&&v>.12f&&v<.88f&&k>=0&&x>=0&&y>=0&&x<mapW&&y<mapH&&j<grid.size()&&(grid[j]>>10&3)&&k!=17&&!ledgeAt(mate.m.p)&&![&]{u32 e=r32(MAPHDR+4),q=e?r32(e+8):0;for(int i=0,n=e?r8(e+1):0;i<n;i++)if((int16_t)r16(q+8*i)==x&&(int16_t)r16(q+8*i+2)==y)return true;return false;}()/* it comes out of the door behind the hero */){snprintf(b,120,"the companion stands in something solid at %.1f,%.1f",mate.m.p.x,mate.m.p.z);return b;}}return "";}
int engineMonSize(int sp,float o[3]){RtMon m;setMon(m,48,0,sp,5,{});rtPend.clear();o[0]=tall(m)/(19/16.f);o[1]=dexTall(sp);o[2]=dexKilo(sp);return r16(0x08251FEEu +2*(sp-1));}
void engineWildCount(int o[4]){o[0]=(int)roam.size();o[1]=meet.on>=0;o[2]=mate.in;o[3]=wSurf?wWater!=0:wLand!=0;}
// test, once a frame: whoever is in the picture and was nowhere before has popped in; whoever was in it and is nowhere now has popped out
void engineTestLife(int o[3]){
  static std::map<u32,bool> was;static int area=-1,pops=0;static float light=0;
  std::map<u32,bool> now;o[0]=o[1]=0;
  for(auto&r:roam)if(r.m.alpha>.3f){now[r.pid^r.slot]=onScreen(r.m.p,-.3f)&&r.st!=W_DIVE;o[0]+=onScreen(r.m.p,0);o[1]++;}
  const bool shown=light>.4f&&lightNow>.4f&&!rt.on&&!wHidden&&r32(CB2)==CB2_WORLD&&meet.on<0&&!meadowDealt;meadowDealt=false;
  if(shown&&area==wArea&&seenArea==wArea){{
    static const bool tell=getenv("HD_LIFEDBG");
    for(auto&q:now)if(q.second&&!was.count(q.first)){pops++;if(tell)printf("  popped in at hero %.2f,%.2f:%s\n",wHero.x,wHero.z,engineWildLine().c_str());}
    for(auto&q:was)if(q.second&&!now.count(q.first)){pops++;if(tell)printf("  popped out at hero %.2f,%.2f:%s\n",wHero.x,wHero.z,engineWildLine().c_str());}
  }}
  was=now;area=wArea;light=lightNow;o[2]=pops;if(o[2])pops=0;
}
int engineTestBadge(){const int n=bdLast.landed?bdLast.n+1:0;bdLast.n=-1;bdLast.landed=false;return n;}
std::string engineTestPrize(){std::string s=prizeFault;prizeFault="none";return s;}
// For the checks: -1 no companion is out, 0 it is out but its picture is empty (it walks along unseen), 1 it can be seen
int engineTestGround(){return ar.on&&!ar.back;}
// test: is there room for the companion on any side of the hero? A fight may end between a house and a fence; there it comes out after his next step
bool engineTestRoom(){
  const RtMon& m=mate.m;const float gap=std::max({1.05f,.62f+(m.bx[0].x1-m.bx[0].x0)*mate.size*.42f,mate.front?1.15f*(m.bx[0].y1-m.bx[0].y0)*mate.size:0});   // as in mateStep
  for(V3 q:{V3{-gap,0,0},V3{gap,0,0},V3{0,0,gap},V3{0,0,-gap}}){bool ok=true;for(int i=1;i<=6&&ok;i++)ok=freeAt(wHero+q*(i/6.f),0);if(ok)return true;}
  return false;
}
int engineTestMate(){if(!palOn||!mate.in||mate.m.alpha<.9f)return -1;static GLuint f=0;GLint was;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&was);if(!f)f=fbo(spriteTex,0);glBindFramebuffer(GL_FRAMEBUFFER,f);if(strides(mate.m)){const int c=cellOf(mate.m.slot);std::vector<u32> a(CELL*CELL);glReadPixels(c%4*CELL,512+c/4*CELL,CELL,CELL,GL_RGBA,GL_UNSIGNED_BYTE,a.data());glBindFramebuffer(GL_FRAMEBUFFER,was);return cellPicture(movesOf(mate.m.sp,mate.m.form),mate.m.pic,mate.m.shiny)==a;}std::vector<u32> a(4096);const int n=mate.m.slot;glReadPixels(n%8*64,n/8*64,64,64,GL_RGBA,GL_UNSIGNED_BYTE,a.data());glBindFramebuffer(GL_FRAMEBUFFER,was);auto k=slotKept.find(n);return k!=slotKept.end()&&k->second==a;}
#endif

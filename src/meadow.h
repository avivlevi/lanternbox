// Who lives in the grass, in caves and on the water, and where. Included by wild.h.
//
// The world is lived in before the hero comes: every meadow the camera sees, and a strip around the picture, has its creatures, also
// those of the next area. They arrive and leave only outside the picture, or while it is dark after a door. Towns stay without wild ones.
static Ground seenGround{0,0,0,0};   // the piece of ground on the screen, and the area it was drawn in (engineRender)
static int seenArea=-1;
static bool onScreen(V3 p,float more){return p.x>seenGround.x0-more&&p.x<seenGround.x1+more&&p.z>seenGround.z0-more&&p.z<seenGround.z1+more+1.6f;}   // below the lower edge a head could still look in

enum{MOST_LAND=12,MOST_SEA=6};
static const float AROUND=7,LEAVE=10;   // squares round the picture: how far out they live, and where they are forgotten
static_assert(MOST_LAND+MOST_SEA<=ROAMERS,"the sheet has a place for each of them");

struct Living{bool wild=false;int rate[2]={0,0};std::vector<WildSlot> own[2];};   // [0] grass and caves, [1] water; rate: how often the game itself lets somebody appear
static std::map<int,Living> livings;
static bool isTown(u32 hdr){const int type=r8(hdr+0x17);return type==1||type==2;}

// The game's own lists of an area. Those of the present one may be dealt anew at the moment (newcomers.h), so the kept originals count.
static const Living& livingIn(int area,u32 hdr){
  auto known=livings.find(area);if(known!=livings.end())return known->second;
  Living l;
  if(!isTown(hdr))for(u32 h=0x083C9CB8;r8(h)!=0xff;h+=20){
    if((r8(h)<<8|r8(h+1))!=area)continue;
    for(int k=0;k<2;k++)if(const u32 info=r32(h+4+4*k)){
      l.rate[k]=r8(info);
      if(lists.area==area&&!lists.own[k].empty())l.own[k]=lists.own[k];
      else for(int i=0;i<SLOTS[k];i++){const u32 a=r32(info+4)+4*i;l.own[k].push_back({r8(a),r8(a+1),r16(a+2)});}
      l.wild|=l.rate[k]>0;
    }
    break;
  }
  return livings[area]=l;
}

struct Spot2{V3 at;const Area* area;u32 hdr;};
// all squares near the picture where somebody of this kind may live
static void livingSquares(int kind,const Ground& g,std::vector<Spot2>& out){
  for(auto& s:stand){
    const Area& a=*s.a;if(!a.ready&&&a!=here.get())continue;
    const bool own=&a==here.get();const u32 hdr=own?(u32)MAPHDR:a.hdr;
    if(own&&!(kind==2?wWater:wLand))continue;   // ghosts nobody can see through: the game keeps its dice there
    const Living& l=livingIn(a.id,hdr);if(!l.rate[kind-1])continue;
    const int x0=std::max(0,(int)std::ceil(g.x0)-s.x),x1=std::min(a.mapW-1,(int)std::floor(g.x1)-s.x);
    const int y0=std::max(0,(int)std::ceil(g.z0)-s.y),y1=std::min(a.mapH-1,(int)std::floor(g.z1)-s.y);
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
      const V3 p{x+s.x+.5f,0,y+s.y+.88f};
      if(roomAt(p,kind,0))out.push_back({p,&a,hdr});
    }
  }
}

// ---------- who comes ----------
static bool settle(const Spot2& where,int kind,bool onView){
  static const int odds[2][12]={{20,40,50,60,70,80,85,90,94,98,99,100},{60,90,95,99,100,100,100,100,100,100,100,100}};
  bool used[ROAMERS]={},beast=false;int angry=0;
  for(auto& o:roam){used[(o.slot-ROAM_SLOT)/2]=true;beast|=o.beast;angry+=o.mood==M_ANGRY;}
  int k=0;while(k<ROAMERS&&used[k])k++;if(k==ROAMERS)return false;
  const int area=where.area->id,bank=area>>8,number=area&255,list=kind==2?N_SURF:N_LAND;const bool own=area==wArea;
  const Living& l=livingIn(area,where.hdr);
  Roam r;r.kind=kind;r.area=area;r.slot=ROAM_SLOT+2*k;
  // What can be seen of it is decided now, its colour too; the game makes the creature itself when somebody touches it.
  auto die=[]{return (u32)(rand()>>4&0xffff)<<16|(rand()>>4&0xffff);};
  int sp=0;const u32 owner=r32(r32(0x0300500C)+0xA);
  // The few that roam the whole country. More creatures are out at a time than before, so each of them is one of these less often.
  const Legend* rare=own&&rand()%4==0?legendRoams():nullptr;
  if(own&&!rare&&!beast&&rand()%40==0){callGame(0x08141EB8,bank,number);r.beast=(callRet&0xff)==1;}
  if(r.beast){const u32 b=r32(SB1)+0x30D0;r.lv=r8(b+0xC);sp=r16(b+8);r.pid=r32(b+4);}
  else if(rare){sp=rare->species;r.lv=rare->level;r.pid=legendNumber(*rare);}
  else{
    const Newcomer* n=newcomerAt(area,list);int row=0;
    if(!n){
      auto dice=[&]{int d=rand()%100,q=0;while(d>=odds[kind-1][q])q++;return q;};
      row=dice();
      if((isNight?dayOnes:nightOnes).count(l.own[kind-1][row].species)&&rand()%2)row=dice();   // one that sleeps at this time gives way to a second throw, half of the time
    }
    const WildSlot w=n?WildSlot{n->lowest,n->highest,n->species}:l.own[kind-1][row];
    sp=w.species;r.lv=std::min(w.lowest,w.highest)+rand()%(std::abs(w.highest-w.lowest)+1);r.pid=die();
    if(sp==201){const int want=r8(0x083CA71C+12*(number-27)+row);for(int i=0;i<4000&&letterOf(r.pid)!=want;i++)r.pid=die();}
  }
  if(sp<1||sp>411||repelled(r.lv))return false;
  setMon(r.m,r.slot,0,sp,r.lv,{},r.pid,owner);
  r.size=r.m.px=drawSize(r.m);
  r.mood=moodOf(sp);if(fr01()<.18f||angry>=MOST_ANGRY)r.mood=M_CALM;
  {const int first=nextAble(-1);if(first>=0&&r.mood==M_ANGRY&&r8(PARTY+100*first+0x54)>=r.lv+12)r.mood=M_SHY;}   // the weak do not pick a fight with someone far stronger
  if(r.beast||rare)r.mood=M_SHY;
  r.m.p=r.home=r.m.was=where.at;r.m.dir=fr01()<.5f?-1:1;r.look={(float)r.m.dir,0,frr(-.4f,.9f)};r.wait=frr(.2f,2.4f);r.life=frr(60,140);
  if(onView){r.m.alpha=0;r.st=W_OUT;leaves(r.m.p,10);}else{r.m.alpha=1;r.st=W_STAND;}
  roam.push_back(r);return true;
}
static bool few[2]={false,false};   // land, water: less than half of those who belong here are out
// One more, if there are fewer than belong here. fresh: the picture is dark, so everywhere; onView: out of the grass before everybody's eyes
static bool oneMore(int kind,bool fresh,bool onView){
  static std::vector<Spot2> all,free_;all.clear();free_.clear();few[kind-1]=false;
  livingSquares(kind,seenGround.grow(AROUND),all);if(all.empty())return false;
  float busy=0;for(auto& s:all){const int rate=livingIn(s.area->id,s.hdr).rate[kind-1];busy+=kind==2?1/28.f:here->indoor||r8(MAPHDR+0x17)==4?1/34.f:rate>=14?1/9.f:rate>=5?1/15.f:1/26.f;}   // a busy meadow and a quiet cave are the game's own numbers
  int out=0;for(auto& r:roam)out+=r.kind==kind&&r.st!=W_DIVE;
  const int most=kind==2?MOST_SEA:MOST_LAND,want=std::max(1,std::min(most,(int)std::lround(busy)));
  few[kind-1]=out*2<want;
  if(out>=want||(onView&&!few[kind-1]))return false;
  const float apart=std::max(2.2f,std::min(6.f,.75f*std::sqrt((float)all.size()/want)));
  static const bool anywhere=getenv("HD_POP");   // the fault on purpose, for the check
  for(auto& s:all){
    const float d=flat(s.at,wHero);
    if(d<(onView?5.f:3.2f)||(!fresh&&!anywhere&&onScreen(s.at,.8f)!=onView))continue;
    bool near=false;for(auto& r:roam)near|=flat(r.m.p,s.at)<apart;
    if(!near)free_.push_back(s);
  }
  return !free_.empty()&&settle(free_[rand()%free_.size()],kind,onView);
}

// ---------- every sixtieth of a second ----------
static int meadowFresh=2;static float meadowNext=0,meadowEmpty[2]={0,0};   // fresh: pictures of a new place until it is filled at once
static bool meadowDealt=false;   // for the check: they have just been dealt out, all at once
static void meadowNew(){meadowFresh=2;meadowNext=0;meadowEmpty[0]=meadowEmpty[1]=0;}
static void meadowStep(float dt,bool busy){
  static int blind=0;
  if(!here||here->id!=wArea)return;
  if(seenArea!=wArea){if(++blind<20)return;/* nobody draws (tests) */seenGround={wHero.x-13,wHero.z-10,wHero.x+13,wHero.z+8};}else blind=0;
  if(meadowFresh>0){
    if(--meadowFresh)return;
    meadowDealt=true;
    for(int kind=1;kind<3;kind++)for(int i=0,misses=0;i<MOST_LAND&&misses<3;i++)if(!oneMore(kind,true,false))misses++;
    return;
  }
  if(meet.on<0)roam.erase(std::remove_if(roam.begin(),roam.end(),[](Roam& r){
    return r.gone||(!onScreen(r.m.p,1.5f)&&(r.life<=0||!onScreen(r.m.p,LEAVE)));}),roam.end());
  if(busy||(meadowNext-=dt)>0)return;
  meadowNext=.12f;
  static int turn=0;const int kind=++turn%3?1:2;
  float& empty=meadowEmpty[kind-1];
  if(oneMore(kind,false,false)){empty=0;return;}
  meadowNext=.24f;
  // A small meadow that is wholly in the picture: after a while somebody comes out of the grass, as long as few are there
  if(!few[kind-1])empty=0;   // the time counts only while few are there, or one would come out at once after a long stay in a full meadow
  else if((empty+=kind==2?.72f:.36f)>6&&oneMore(kind,false,true))empty=0;   // the land has two turns of three, the water one
}

// Creatures the original knows (pictures, moves, cries, places in the saved game) but never lets anybody meet.
// assets/newcomers.txt says where they live. The person's file is never written to: only the copy in memory that is being played.
//
// Creatures one can see (wild.h) are chosen by us: newcomerAt() decides first, and only if it names nobody, the game's own list does.
// Where the game throws its own dice (rod, rocks, a sweet scent, or when visible creatures are switched off) it reads a list with fixed
// odds. For our odds the whole list is one newcomer for a moment, or it is the original; newcomerDeal() deals anew all the time,
// but never while the hero is busy, so that a throw always sees one whole list.
enum{N_LAND,N_SURF,N_ROCK,N_ROD,N_KINDS};
enum{N_ALWAYS,N_DAY,N_NIGHT};
struct Newcomer{int species,where,lowest,highest,odds,when;};
struct WildSlot{int lowest,highest,species;};

static std::map<int,std::vector<Newcomer>> newcomersOf;   // by bank<<8|number of the area
static std::set<int> dayOnes,nightOnes;                   // originals that come out more often at one time (internal numbers)
static const int SLOTS[N_KINDS]={12,5,5,10};
static bool newcomersOnly=false,nightFixed=false;          // tests
static bool isNight=false;                                // evening and night

static void patchRom(u32 a,u16 v){if(r16(a)!=v)C->rawWrite16(C,a,-1,v);}

// Number inside the game for a number of the public list (the two differ from Hoenn on)
static int speciesOf(int national){
  static std::map<int,int> of;
  if(of.empty())for(int s=1;s<412;s++)of.emplace(r16(0x08251FEEu+2*(s-1)),s);
  auto f=of.find(national);return f==of.end()?0:f->second;
}

// Called once, before anything keeps an address inside the game's memory: the first change gives the core a copy of its own.
static void newcomersInit(const std::string& path){
  // Without the full Pokédex the scene of an evolution stops halfway for everybody after number 151. Only this one question
  // ("does he have the full Pokédex?", asked by that scene) is answered with yes; the story and the Pokédex itself stay as they are.
  if(r16(0x080CE904)==0xF79F&&r16(0x080CE906)==0xFCAA){patchRom(0x080CE904,0x2001);patchRom(0x080CE906,0x46C0);}
  newcomersOf.clear();dayOnes.clear();nightOnes.clear();
  FILE* f=fopen(path.c_str(),"r");if(!f)return;
  std::vector<int> areas;char line[400];
  while(fgets(line,sizeof line,f)){
    if(line[0]=='@'){
      areas.clear();const char* q=strchr(line,'|');int bank,number,used;
      while(q&&sscanf(++q," %d.%d%n",&bank,&number,&used)==2){areas.push_back(bank<<8|number);q+=used-1;}
      continue;
    }
    const bool day=!strncmp(line,"day ",4),night=!strncmp(line,"night ",6);
    if(day||night){
      char* q=strchr(line,' ');for(char* end;;q=end){const long n=strtol(q,&end,10);if(end==q)break;(day?dayOnes:nightOnes).insert(speciesOf((int)n));}
      continue;
    }
    int number;char name[40],where[8],when[8];Newcomer n;
    if(sscanf(line,"%d %39s %7s %d-%d %d %7s",&number,name,where,&n.lowest,&n.highest,&n.odds,when)!=7)continue;
    n.species=speciesOf(number);
    n.where=!strcmp(where,"land")?N_LAND:!strcmp(where,"surf")?N_SURF:!strcmp(where,"rock")?N_ROCK:N_ROD;
    n.when=!strcmp(when,"day")?N_DAY:!strcmp(when,"night")?N_NIGHT:N_ALWAYS;
    for(int a:areas)newcomersOf[a].push_back(n);
  }
  fclose(f);
}

static bool newcomerOut(const Newcomer& n){return n.when==N_ALWAYS||(n.when==N_NIGHT)==isNight;}

// One throw of a hundred: which newcomer comes, or nullptr for one of those who always lived here
static const Newcomer* newcomerAt(int area,int where){
  auto f=newcomersOf.find(area);if(f==newcomersOf.end())return nullptr;
  int d=rand()%100;
  if(newcomersOnly){   // test: nobody but newcomers, their odds among each other as written
    int sum=0;for(const Newcomer& n:f->second)if(n.where==where&&newcomerOut(n))sum+=n.odds;if(sum)d=rand()%sum;}
  for(const Newcomer& n:f->second)if(n.where==where&&newcomerOut(n)&&(d-=n.odds)<0)return &n;
  return nullptr;
}

// ---------- the lists the game itself reads ----------
static struct{int area=-1;u32 at[N_KINDS]={};std::vector<WildSlot> own[N_KINDS],dealt[N_KINDS];bool shown=false;} lists;

static void listWrite(int kind,int slot,const WildSlot& s){
  const u32 a=lists.at[kind]+4*slot;
  patchRom(a,(u16)(s.lowest|s.highest<<8));patchRom(a+2,(u16)s.species);
}
static void listsShow(const std::vector<WildSlot>* what){for(int k=0;k<N_KINDS;k++)for(size_t i=0;i<what[k].size();i++)listWrite(k,(int)i,what[k][i]);}
// The original lists again, for the game's own screens; back on the map (a rod taken out of the bag is thrown at once) what was dealt returns
static void listsRestore(){if(lists.shown)listsShow(lists.own);lists.shown=false;}
static void listsReturn(){if(!lists.shown&&lists.area>=0)listsShow(lists.dealt);lists.shown=true;}
static void listsOpen(int area){
  listsRestore();lists=decltype(lists)();lists.area=area;
  for(u32 h=0x083C9CB8;r8(h)!=0xff;h+=20){
    if((r8(h)<<8|r8(h+1))!=area)continue;
    for(int k=0;k<N_KINDS;k++)if(const u32 info=r32(h+4+4*k)){
      lists.at[k]=r32(info+4);
      for(int i=0;i<SLOTS[k];i++){const u32 a=lists.at[k]+4*i;lists.own[k].push_back({r8(a),r8(a+1),r16(a+2)});}
      lists.dealt[k]=lists.own[k];
    }
    return;
  }
}
// Slots first..last become the newcomer if the levels fit (an old rod brings up nothing big), or the original again
static void dealSlots(int kind,int first,int last){
  if(lists.own[kind].empty())return;
  const Newcomer* n=newcomerAt(lists.area,kind);
  int low=100,high=0;for(int i=first;i<=last;i++){low=std::min(low,lists.own[kind][i].lowest);high=std::max(high,lists.own[kind][i].highest);}
  if(n&&kind==N_ROD){low=std::max(low,n->lowest);high=std::min(high,n->highest);if(low>high)n=nullptr;}
  else if(n){low=n->lowest;high=n->highest;}
  for(int i=first;i<=last;i++){lists.dealt[kind][i]=n?WildSlot{low,high,n->species}:lists.own[kind][i];listWrite(kind,i,lists.dealt[kind][i]);}
  lists.shown=true;
}
// calm: nobody is talking, fishing or fighting
static void newcomerDeal(int area,bool calm){
  if(area!=lists.area)listsOpen(area);
  listsReturn();
  static int frames=0,since=-1;const bool fresh=since!=area;   // a new area is dealt at once
  if(!calm||(++frames%20&&!fresh))return;
  since=area;
  dealSlots(N_LAND,0,11);dealSlots(N_SURF,0,4);dealSlots(N_ROCK,0,4);
  dealSlots(N_ROD,0,1);dealSlots(N_ROD,2,4);dealSlots(N_ROD,5,9);   // old, good and super rod
}

// Those who always lived here: one that sleeps at this time gives way to a second throw, half of the time
static int ownRow(int kind,int(*row)()){
  int r=row();const int sp=lists.own[kind][r].species;
  if((isNight?dayOnes:nightOnes).count(sp)&&rand()%2)r=row();
  return r;
}

#if !TARGET_OS_IPHONE
void engineTestNight(bool night,bool onlyNewcomers){isNight=night;nightFixed=true;newcomersOnly=onlyNewcomers;}
// Checks assets/newcomers.txt against the game: does every creature exist, does the place have such a list, do the originals stay the
// majority, does our dice really throw the written odds, and are the game's own lists whole again afterwards? Returns how much is wrong.
int engineTestNewcomers(){
  int wrong=0,lines=0,areas=0;std::set<int> kinds;
  auto fault=[&](int area,const char* what,int a,int b){printf("WRONG %d.%d: %s (%d, %d)\n",area>>8,area&255,what,a,b);wrong++;};
  const bool wasNight=isNight;const int wasArea=lists.area;
  std::set<int> housed,homeless;
  if(newcomersOf.empty()){puts("WRONG, no newcomers were read");return 1;}
  for(auto& [area,all]:newcomersOf){
    areas++;listsOpen(area);auto before=lists;
    for(auto& n:all){
      lines++;kinds.insert(n.species);
      if(n.species<1||n.species>411||(n.species>251&&n.species<277))fault(area,"no such creature",n.species,0);
      if(n.lowest<2||n.highest<n.lowest||n.highest>75)fault(area,"levels",n.lowest,n.highest);
      (lists.own[n.where].empty()?homeless:housed).insert(n.species*8+n.where);   // not every floor of a cave has water
    }
    for(bool night:{false,true})for(int where=0;where<N_KINDS;where++){
      isNight=night;std::map<int,int> want,got;int sum=0;
      for(auto& n:all)if(n.where==where&&newcomerOut(n)){want[n.species]+=n.odds;sum+=n.odds;}
      if(!sum)continue;
      if(sum>33)fault(area,"too many newcomers",sum,where);
      const int throws=20000;for(int i=0;i<throws;i++)if(auto n=newcomerAt(area,where))got[n->species]++;
      for(auto& [s,o]:want)if(std::abs(got[s]*100.f/throws-o)>1)fault(area,"thrown too often or not often enough",s,got[s]);
      for(auto& [s,o]:got)if(!want.count(s))fault(area,"out at the wrong time",s,o);
    }
    // for a moment every list must really hold a newcomer, or this check looks at nothing
    newcomersOnly=true;isNight=false;for(int k=0;k<3;k++){
      bool any=false;for(auto& n:all)any|=n.where==k&&newcomerOut(n);
      if(!any||lists.own[k].empty())continue;
      dealSlots(k,0,SLOTS[k]-1);const int s=r16(lists.at[k]+2);bool ok=false;for(auto& n:all)ok|=n.where==k&&n.species==s;
      if(!ok)fault(area,"the list was not dealt",k,s);
    }
    newcomersOnly=false;
    for(int i=0;i<40;i++){for(int k=0;k<3;k++)dealSlots(k,0,SLOTS[k]-1);dealSlots(N_ROD,0,1);dealSlots(N_ROD,2,4);dealSlots(N_ROD,5,9);}
    listsRestore();listsOpen(area);
    for(int k=0;k<N_KINDS;k++)for(size_t i=0;i<before.own[k].size();i++){
      auto&a=before.own[k][i],&b=lists.own[k][i];
      if(a.species!=b.species||a.lowest!=b.lowest||a.highest!=b.highest)fault(area,"the original list is not whole again",k,(int)i);
    }
  }
  for(int h:homeless)if(!housed.count(h))fault(0,"nowhere a place of this kind",h/8,h%8);
  isNight=wasNight;listsOpen(wasArea);
  printf("newcomers  %d areas, %d lines, %d different creatures, wrong: %d\n",areas,lines,(int)kinds.size(),wrong);return wrong;
}
#endif

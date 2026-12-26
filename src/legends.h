// The legendary creatures the original never shows (assets/legends.txt). One that waits in a place is drawn like the
// creatures in the grass, but stays there. Touching it or pressing A runs a small script of our own in the game's own machine, the same as that of the
// legendary birds, so the fight, the music and the catch are the game's. Whether it is still there is read from the Pokédex in the saved
// game ("caught"), so nothing new is ever stored.
static std::vector<Legend> legends;
static const u32 L_FIGHT=0x08F00400,L_TICKETS=0x08F00440,L_HARBOUR=0x08F004A0,L_TEXT=0x08F00500;   // empty parts of the game's memory
static const int VAR_SHIP=0x407E,VAR_GUARD=0x4053,VAR_FERRY=0x4076,FLAG_LEAGUE=0x82C,FLAG_NAVEL=0x84A,FLAG_BIRTH=0x84B;
static struct{int area=-1,which=-1;bool open=false,touched=false;float t=0;V3 at;bool fights=false;} legend;

static bool gameFlag(int f){callGame(0x0806E6D0,f);return callRet&0xff;}
static bool caught(int number){callGame(0x08088E74,number,1);return callRet&0xff;}
static int gameVar(int v){return r16(r32(SB1)+0x1000+2*(v-0x4000));}
static void runScript(u32 at){callGame(0x08069AE4,at);}

// A script of the game's, written byte by byte
struct Script{
  std::vector<u8> s;
  Script& op(std::initializer_list<int> b){for(int x:b)s.push_back((u8)x);return *this;}
  Script& address(u32 v){for(int i=0;i<4;i++)s.push_back(v>>8*i&255);return *this;}
  Script& say(u32 text){op({0x67});address(text);return op({0x66,0x6D});}   // message, wait for its end, wait for a button
  void put(u32 at)const{for(size_t i=0;i<s.size();i++)romByte(at+(u32)i,s[i]);}
};
// '\n' the next line, '|' a new page
static u32 gameText(u32 at,const char* q){
  for(;*q;q++)romByte(at++,*q>='a'&&*q<='z'?*q-'a'+0xD5:*q>='A'&&*q<='Z'?*q-'A'+0xBB:*q=='\n'?0xFE:*q=='|'?0xFB:*q=='.'?0xAD:*q=='!'?0xAB:*q==','?0xB8:*q=='\''?0xB4:0);
  romByte(at++,0xFF);return at;
}

static void legendsInit(const std::string& path){
  legends.clear();
  if(r32(L_FIGHT)!=0xFFFFFFFF||r32(L_TEXT)!=0xFFFFFFFF)return;
  if(FILE* f=fopen(path.c_str(),"r")){
    char line[300];
    while(fgets(line,sizeof line,f)){
      Legend l{};char name[40],where[12],on[8],when[8];int bank,number;
      if(line[0]=='#'||sscanf(line,"%d %39s %d %11s",&l.number,name,&l.level,where)!=4)continue;
      l.species=speciesOf(l.number);l.roams=!strcmp(where,"roams");l.league=true;
      if(!l.roams){
        if(sscanf(line,"%*d %*s %*d %d.%d %d,%d %7s %7s %d %d",&bank,&number,&l.x,&l.y,on,when,&l.first[0],&l.first[1])<6)continue;
        l.area=bank<<8|number;l.sea=!strcmp(on,"sea");l.league=!strcmp(when,"league");
      }
      legends.push_back(l);
    }
    fclose(f);
  }
  // Once the ship has sailed, the man in front of the harbour sends everybody away for ever. Now he lets the hero through to the quay.
  u32 text=gameText(L_TEXT,"The ship set sail.|The harbor is quiet now.\nYou may look around, if you like.");
  Script().say(L_TEXT).op({0x68, 0x16,VAR_GUARD&255,VAR_GUARD>>8,1,0, 0x6B,0x02}).put(L_HARBOUR);
  const u32 jump=0x08166BB8;   // "if the ship is gone: go to ..."
  if(r8(jump)==0x06&&r8(jump+1)==1&&oddWord(jump+2)==0x08166BED)romWord(jump+2,L_HARBOUR);
  // The two tickets for the ferry to Navel Rock and Birth Island, which one could only get at events. The ferry takes them from whoever
  // already travels to all the islands (VAR_FERRY 5, the Rainbow Pass), so nobody gets them earlier.
  gameText(text,"A sailor hands over an envelope.|For the new Champion! Two old\ntickets for the ferry, it says.");
  Script().op({0x69}).say(text).op({0x1A,0,0x80,0x72,0x01, 0x1A,1,0x80,1,0, 0x09,0, 0x1A,0,0x80,0x73,0x01, 0x1A,1,0x80,1,0, 0x09,0,
    0x29,FLAG_NAVEL&255,FLAG_NAVEL>>8, 0x29,FLAG_BIRTH&255,FLAG_BIRTH>>8, 0x6B,0x02}).put(L_TICKETS);
}

static bool legendOut(const Legend& l){
  if(caught(l.number)||(l.league&&!gameFlag(FLAG_LEAGUE)))return false;
  for(int n:l.first)if(n&&!caught(n))return false;
  return true;
}
// One that roams, for the grass of Kanto: now and then, always the same one
static const Legend* legendRoams(){
  if(wArea<(3<<8|19)||wArea>(3<<8|43)||rand()%40)return nullptr;
  std::vector<const Legend*> all;for(auto& l:legends)if(l.roams&&legendOut(l))all.push_back(&l);
  return all.empty()?nullptr:all[rand()%all.size()];
}
static u32 legendNumber(const Legend& l){const u32 owner=r32(r32(0x0300500C)+0xA);return (owner^l.number*2654435761u)*1103515245u+12345;}

static void legendArea(int area){
  waiters.clear();
  legend=decltype(legend)();legend.area=area;
  for(size_t i=0;i<legends.size();i++)if(!legends[i].roams&&legends[i].area==area&&legendOut(legends[i]))legend.which=(int)i;
}
static void legendAppears(){
  const Legend& l=legends[legend.which];legend.open=true;
  Roam r;r.slot=50;r.kind=l.sea?2:1;r.lv=l.level;r.pid=legendNumber(l);
  setMon(r.m,r.slot,0,l.species,l.level,{},r.pid,r32(r32(0x0300500C)+0xA));
  r.size=r.m.px=drawSize(r.m,3.2f*16);r.st=W_STAND;r.m.p=r.home=legend.at={l.x+.5f,0,l.y+.88f};r.m.alpha=1;r.look={0,0,1};
  waiters.push_back(r);
  // the same words as at the legendary birds: its cry, its music, a legendary fight; what becomes of it the Pokédex knows
  Script().op({0x69, 0xB6,l.species&255,l.species>>8,l.level,0,0, 0x30, 0xA1,l.species&255,l.species>>8,2,0, 0xC5, 0x28,20,0, 0x33,0x56,1,0,
    0x29,7,8, 0x25,0x38,1, 0x27, 0x2A,7,8, 0x6B,0x02}).put(L_FIGHT);
}
static Roam* legendHere(){return waiters.empty()?nullptr:&waiters[0];}
static void legendTouched(){if(!legend.touched&&!legend.fights){legend.touched=true;legend.t=0;}}
// the button A in front of it
static bool legendTalk(V3 ahead){
  Roam* r=legendHere();if(!r||flat(wHero,r->m.p)>=2.6f)return false;
  const V3 e=dirTo(wHero,r->m.p);if(e.x*ahead.x+e.z*ahead.z<=.45f)return false;
  legendTouched();return true;
}

// still: the hero stands on a whole square and nobody talks
static void legendStep(float dt,bool busy,bool still){
  if(legend.which>=0&&!legend.open&&here&&here->id==legend.area)legendAppears();
  if(legend.area==(3<<8|5)&&!busy&&still&&gameVar(VAR_FERRY)>=5&&gameFlag(FLAG_LEAGUE)&&!gameFlag(FLAG_NAVEL)&&r8(L_TICKETS)==0x69){runScript(L_TICKETS);return;}
  if(legend.area==(1<<8|4)&&r32(SB1)){   // the way into a ship that is not there any more
    const u32 e=r32(MAPHDR+4),w=e?r32(e+8):0;
    if(w>>25==4&&r8(e+1)>=4&&r16(w+16)==32&&r16(w+24)==33){const bool gone=gameVar(VAR_SHIP)==3;patchRom(w+16+2,gone?31:14);patchRom(w+24+2,gone?31:15);}   // its two doors lie in the sea meanwhile
  }
  Roam* s=legendHere();if(!s)return;
  Roam& r=*s;RtMon& m=r.m;m.t+=dt;r.markT-=dt;const float d=flat(m.p,wHero);
  if(d<5){r.look=dirTo(m.p,wHero);turnBody(m,r.look);}
  if(legend.fights){if(!busy&&r32(CB2)==CB2_WORLD)waiters.clear();return;}   // after the fight it is gone until the next visit
  if(!busy&&d<1.15f&&!legend.touched&&nextAble(-1)>=0)legendTouched();
  if(!legend.touched)return;
  legend.t+=dt;
  if(legend.t>2){legend.touched=false;return;}
  if(still&&!busy){legend.touched=false;legend.fights=true;runScript(L_FIGHT);}
}
// The fight begins: it leaps in from where it waited
static bool legendEnter(){
  Roam* s=legendHere();if(!legend.fights||!s)return false;
  RtMon& f=rt.foe;const V3 at=s->m.p;
  legRoom(at);f.aim=landing(at,f.p);f.from=f.p=at;f.st=S_LEAP;f.t=0;f.hold=.35f;f.len=.5f;f.alpha=1;f.px0=s->size;f.y0=airOf(s->m);f.think=.9f;rt.parts.clear();
  const V3 d=dirTo(rt.hero,f.aim);rt.hdir=std::fabs(d.x)>std::fabs(d.z)?(d.x>0?3:2):d.z>0?0:1;
  rt.me.p=rt.hero+d*1.35f;if(blocked(rt.me.p,.25f,true))rt.me.p=rt.hero;
  waiters.clear();return true;
}
#if !TARGET_OS_IPHONE
std::string engineTestLegend(bool touch){
  Roam* s=legendHere();if(!s)return "-";
  char b[120];const Legend& l=legends[legend.which];snprintf(b,120,"%d level %d at %.1f,%.1f size %.2f, reachable square: %s",l.number,l.level,s->m.p.x,s->m.p.z,(s->m.bx[0].y1-s->m.bx[0].y0)*s->size,(l.sea?lives(l.x,l.y)==2:walkable(l.x,l.y,0))?"yes":"NO");
  if(touch)legendTouched();return b;
}
#endif

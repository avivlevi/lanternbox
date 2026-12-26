// The nurse in a Pokémon Center: heal, or change the time of day. While time is passing (clock.h) she asks how she may help, and the hero chooses:
// heal the team, rest until the evening (or the morning), or nothing. Each is a talk of its own (his wish, 2026-12-25; before that she asked about the rest
// after every healing). Her question is a small script of our own for the game's own machine, so its window, the list and the dark picture are the game's.
// It lives in an empty part of the game's memory; the person's file is never written to. With a fixed time she asks only what she always asked.
static const u32 REST_ASK=0x081A6586,REST_WELCOME=0x081A5483;          // her script: "show the words of welcome", and these words
static const u32 REST_HEAL=0x081A65B8,REST_BYE=0x081A6663;             // where it goes on after a yes, and after a no
static const u32 REST_OLD=0x08F00000,REST_HOME=0x08F00100;             // the script of builds 30 to 33; the one of today
static const u32 REST_TEXT=REST_HOME+0x60,REST_WORDS=REST_HOME+0xC0,REST_STAY=REST_HOME+0xE0,REST_NONE=REST_HOME+0x100,REST_LIST=REST_HOME+0x120;
// The game's lists to choose from: a table of 65, each a place and a number of lines. Ours is number 65 of a copy, and the game is told to look there.
static const u32 LISTS_OLD=0x083E04B0,LISTS_NEW=0x08F01000,LISTS_USED[2]={0x0809CB58,0x0809CFD4};static const int LISTS=65;
static u32 restFrom=0,restTo=0;                               // while her script is between these two it is dark: the time changes

static void romByte(u32 a,u8 v){const u16 old=r16(a&~1u);patchRom(a&~1u,a&1?(u16)((old&0xff)|v<<8):(u16)((old&0xff00)|v));}
static void romWord(u32 a,u32 v){for(int i=0;i<4;i++)romByte(a+i,v>>8*i&255);}

static u32 oddWord(u32 a){return r8(a)|r8(a+1)<<8|r8(a+2)<<16|(u32)r8(a+3)<<24;}   // scripts are not laid out in fours

// The game's own letters: '#' stands for the small e with its accent
static void restWrite(u32 a,const char* q){
  for(;*q;q++)romByte(a++,*q==' '?0:*q=='\n'?0xFE:*q=='#'?0x1B:*q=='!'?0xAB:*q=='?'?0xAC:*q=='.'?0xAD:*q>='a'?*q-'a'+0xD5:*q-'A'+0xBB);
  romByte(a,0xFF);
}
static void restText(bool night){
  static int shown=-1;if(shown==night&&r8(REST_STAY)!=0xFF)return;shown=night;
  restWrite(REST_STAY,night?"REST UNTIL MORNING":"REST UNTIL EVENING");
}
static void restInit(){
  if(r8(REST_ASK)!=0x67||oddWord(REST_ASK+1)!=REST_WELCOME||r32(REST_OLD)!=0xFFFFFFFF)return;   // not the script we know: it stays as it is
  for(u32 a:LISTS_USED)if(r32(a)!=LISTS_OLD)return;
  std::vector<u8> s;auto add=[&](std::initializer_list<int> b){for(int x:b)s.push_back((u8)x);};
  auto word=[&](u32 v){for(int i=0;i<4;i++)s.push_back(v>>8*i&255);};
  auto lay=[&](u32 at){for(size_t i=0;i<s.size();i++)romByte(at+(u32)i,s[i]);s.clear();};
  add({0x67});word(REST_TEXT);add({0x66});                       // her question
  add({0x6F,0x0C,0x06,LISTS,0x02});                              // the list
  add({0x21,0x0D,0x80,0x00,0x00, 0x06,0x01});word(REST_HEAL);    // the first: her own script goes on as after a yes
  add({0x21,0x0D,0x80,0x01,0x00, 0x06,0x05});word(REST_BYE);     // neither the first nor the second: the farewell
  add({0x68, 0x97,0x01});                                        // the window closes, the picture goes dark
  restFrom=REST_HOME+(u32)s.size();add({0x28,0x3C,0x00});restTo=REST_HOME+(u32)s.size();
  add({0x97,0x00, 0x05});word(REST_BYE);
  lay(REST_HOME);
  // Whoever closed the app in the middle of the old question comes back to it: whatever they answer, the picture is bright and she says goodbye
  s.assign(0x30,0x00);add({0x97,0x00, 0x05});word(REST_BYE);lay(REST_OLD);
  restWrite(REST_TEXT,"Welcome to our POK#MON CENTER!\nHow may I help you?");
  restWrite(REST_WORDS,"HEAL POK#MON");restWrite(REST_NONE,"CANCEL");restText(false);
  const u32 lines[3]={REST_WORDS,REST_STAY,REST_NONE};
  for(int i=0;i<3;i++){romWord(REST_LIST+8*i,lines[i]);romWord(REST_LIST+8*i+4,0);}
  for(u32 i=0;i<8*LISTS;i+=4)romWord(LISTS_NEW+i,r32(LISTS_OLD+i));
  romWord(LISTS_NEW+8*LISTS,REST_LIST);romWord(LISTS_NEW+8*LISTS+4,3);
  for(u32 a:LISTS_USED)romWord(a,LISTS_NEW);
}
// Every frame on the map
static void restStep(){
  if(!restFrom)return;
  const bool runs=clockMode==TOD_CLOCK,asks=r8(REST_ASK)==0x05;
  if(!wLocked()){
    if(runs!=asks){romByte(REST_ASK,runs?0x05:0x67);romWord(REST_ASK+1,runs?REST_HOME:REST_WELCOME);}
    if(runs)restText(clockPart()>=2);
    return;
  }
  static bool slept=false;const u32 at=r32(0x03000EB0+8);
  const bool dark=runs&&at>restFrom&&at<=restTo;
  if(dark&&!slept)clockSet(clockPart()>=2?1:37.5f);
  slept=dark;
}

// "Main screen" in the app's menu: straight to the game's own list with Continue and New Game, and back again without losing anything.
// What was not saved in the game lives only in the machine itself, so the place is kept first: the whole machine (PATH) and the cartridge's
// own saved game (PATH.sav). Both, because the game numbers its saves: an old machine with a newer cartridge would, after the next save,
// open the other game.
enum{CB2_TITLE=0x08078B9D,CB2_MENU=0x0800C2D5};
static bool begun=false;   // a game is being played: the hero has stood in the world since the last main screen
// the opening pictures, the title, the list and the professor's speech: nothing there is worth keeping
static bool beforeGame(u32 cb2){const u32 p=cb2>>12;return p==0x80EC||p==0x8078||p==0x800C||p==0x812E||p==0x812F||p==0x8130;}
bool engineBegun(){return begun;}
static void freshView(){have=false;seenLayout=0;engineRtStop();freeReset();}
// 2: the list; 1: only the title, because the cartridge holds no saved game (the original has no list then and would begin a new game at once); 0: neither came
int engineTitle(){
  static int16_t dump[8192];
  auto run=[&](u32 k){C->setKeys(C,k);C->runFrame(C);while(engineAudio(dump,4096)==4096);return (u32)r32(CB2);};
  auto open=[&](bool list){C->reset(C);for(int i=0;i<3000;i++){const u32 at=run(i%16<3?1:0);if(!list&&at==CB2_TITLE)return true;if(at==CB2_MENU)return true;}return false;};
  freshView();begun=false;
  if(!open(true))return 0;
  for(int i=0;i<40;i++)if(run(0)!=CB2_MENU){if(!open(false))return 0;for(int k=0;k<60;k++)run(0);return 1;}
  return 2;
}
static bool writeAll(const std::string& p,const void* d,size_t n){FILE* f=fopen(p.c_str(),"wb");if(!f)return false;const bool ok=fwrite(d,1,n,f)==n;return fclose(f)==0&&ok;}
// first beside, then in its place: whatever happens in between, one whole copy is there
bool engineKeep(const char* path){
  const std::string p=path,t=p+".new";void* s=nullptr;const size_t n=C->savedataClone(C,&s);
  const bool ok=engineState(t.c_str(),true)&&(!n||writeAll(t+".sav",s,n));free(s);
  if(!ok){remove(t.c_str());remove((t+".sav").c_str());return false;}
  if(n)putInPlace((t+".sav").c_str(),(p+".sav").c_str());else remove((p+".sav").c_str());
  return putInPlace(t.c_str(),p.c_str());
}
// back to the kept place. A game played in the meantime takes its place, so that pressing again leads back to that one
bool engineBack(const char* path){
  const std::string p=path,t=p+".other";const bool other=begun;if(other&&!engineKeep(t.c_str()))return false;
  std::vector<u8> s;if(FILE* f=fopen((p+".sav").c_str(),"rb")){u8 b[4096];size_t n;while((n=fread(b,1,sizeof b,f))>0)s.insert(s.end(),b,b+n);fclose(f);}
  if(!engineState(path,false)){if(other)engineState(t.c_str(),false);remove(t.c_str());remove((t+".sav").c_str());return false;}
  if(s.size())C->savedataRestore(C,s.data(),s.size(),true);
  if(other){putInPlace((t+".sav").c_str(),(p+".sav").c_str());putInPlace(t.c_str(),p.c_str());}
  return true;
}

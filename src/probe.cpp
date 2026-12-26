// Headless probe: runs the user's own game file, feeds scripted keys, dumps frames and engine state.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <fcntl.h>
#include <string>
#include <vector>
extern "C" {
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <mgba/core/serialize.h>
#include <mgba-util/vfs.h>
}
static void quiet(struct mLogger*, int, enum mLogLevel, const char*, va_list) {}
static mLogger logger;
static std::vector<color_t> fb(240*160);
static void bmp(const std::string& p){
  FILE* f=fopen(p.c_str(),"wb"); if(!f) return;
  int w=240,h=160,sz=w*h*4; uint8_t H[54]={0}; H[0]='B';H[1]='M';
  auto p32=[&](int o,uint32_t v){memcpy(H+o,&v,4);};
  p32(2,54+sz);p32(10,54);p32(14,40);p32(18,w);p32(22,(uint32_t)-h);H[26]=1;H[28]=32;p32(34,sz);
  fwrite(H,1,54,f);
  for(int i=0;i<w*h;i++){uint32_t c=fb[i];uint8_t o[4]={(uint8_t)(c>>16),(uint8_t)(c>>8),(uint8_t)c,255};fwrite(o,1,4,f);}
  fclose(f);
}
static void state(mCore* c,int fr){
  auto r8=[&](uint32_t a){return c->busRead8(c,a);};
  auto r16=[&](uint32_t a){return (int16_t)c->busRead16(c,a);};
  auto r32=[&](uint32_t a){return c->busRead32(c,a);};
  uint32_t sb1=r32(0x03005008);
  printf("f=%d cb1=%08x cb2=%08x sb1=%08x",fr,r32(0x030030F0),r32(0x030030F4),sb1);
  if((sb1>>24)==2) printf(" pos=%d,%d map=%d.%d",r16(sb1),r16(sb1+2),(int8_t)r8(sb1+4),(int8_t)r8(sb1+5));
  printf(" vmap=%dx%d@%08x hdrLayout=%08x dispcnt=%04x\n",(int)r32(0x03005040),(int)r32(0x03005044),r32(0x03005048),r32(0x02036DFC),(uint16_t)c->busRead16(c,0x04000000));
}

#include <queue>
#include <algorithm>
static mCore* C; static int F=0,EV=0; static std::string OUT;
static uint32_t r32(uint32_t a){return C->busRead32(C,a);} static int r16(uint32_t a){return (int16_t)C->busRead16(C,a);} static int r8(uint32_t a){return C->busRead8(C,a);}
static void step(uint32_t k,int n=1){ while(n-->0){ C->setKeys(C,k); C->runFrame(C); if(EV&&++F%EV==0){char b[32];snprintf(b,32,"_%06d.bmp",F);bmp(OUT+b);} } }
struct Pos{int x,y,m;}; static Pos pos(){uint32_t s=r32(0x03005008);return{r16(s),r16(s+2),r8(s+4)<<8|r8(s+5)};}
static int cell(int x,int y){int W=r32(0x03005040),H=r32(0x03005044);x+=7;y+=7;if(x<0||y<0||x>=W||y>=H)return 0xC00;return (uint16_t)r16(r32(0x03005048)+2*(y*W+x));}
// walk to a tile over passable ground; the goal itself may be solid (a door)
static bool go(int gx,int gy){
  int m0=pos().m,stuck=0;
  for(int it=0;it<600;it++){
    Pos p=pos(); if(p.m!=m0)return true; if(p.x==gx&&p.y==gy)return true;
    int W=(int)r32(0x03005040)-14,H=(int)r32(0x03005044)-14; if(W<=0||W>400||H<=0||H>400){step(0,30);continue;}
    std::vector<int> from(W*H,-1); std::queue<int> q; int S=p.y*W+p.x,G=gy*W+gx; from[S]=S;q.push(S);
    const int dx[4]={1,-1,0,0},dy[4]={0,0,-1,1};
    while(!q.empty()&&from[G]<0){int c=q.front();q.pop();for(int d=0;d<4;d++){int x=c%W+dx[d],y=c/W+dy[d];if(x<0||y<0||x>=W||y>=H)continue;int t=y*W+x;if(from[t]>=0)continue;if(t!=G&&(cell(x,y)>>10&3))continue;from[t]=c;q.push(t);}}
    if(from[G]<0){printf("no path %d,%d -> %d,%d\n",p.x,p.y,gx,gy);return false;}
    int c=G; while(from[c]!=S)c=from[c];
    int d=c==S+1?0:c==S-1?1:c==S-W?2:3; step(1u<<(4+d),16); step(0,2);
    Pos k=pos(); if(k.x==p.x&&k.y==p.y&&k.m==p.m){ if(++stuck>3){step(2,4);step(0,20);} if(stuck>25){printf("stuck at %d,%d\n",p.x,p.y);return false;} } else stuck=0;
  }
  return false;
}
static bool warp(int i){ // take the i-th exit listed in the current map
  uint32_t e=r32(0x02036DFC+4); int nw=r8(e+1); if(i>=nw)return false; uint32_t w=r32(e+8)+8*i; int x=r16(w),y=r16(w+2),m0=pos().m;
  printf("exit %d/%d at %d,%d -> map %d.%d\n",i,nw,x,y,r8(w+7),r8(w+6)); go(x,y);
  for(int d=0;d<4&&pos().m==m0;d++){static const int o[4]={5,4,7,6};Pos p=pos();if(p.x!=x||p.y!=y)go(x,y);if(pos().m!=m0)break;step(1u<<o[d],24);step(0,60);} step(0,150); return pos().m!=m0;
}
int main(int n,char**v){
  // probe game out shotEvery "commands" [loadstate|-] [savestate|-] [dumpdir]
  if(n<5){puts("args");return 1;}
  memset(&logger,0,sizeof logger); logger.log=quiet; mLogSetDefaultLogger(&logger);
  mCore* c=C=mCoreCreate(mPLATFORM_GBA); if(!c||!c->init(c)){puts("init failed");return 1;}
  mCoreInitConfig(c,nullptr); c->setVideoBuffer(c,fb.data(),240);
  if(!mCoreLoadFile(c,v[1])){puts("load failed");return 1;} c->reset(c);
  OUT=v[2]; EV=atoi(v[3]);
  if(n>5&&strcmp(v[5],"-")){VFile* f=VFileOpen(v[5],O_RDONLY);printf("loadstate %d\n",f&&mCoreLoadStateNamed(c,f,0));if(f)f->close(f);}
  std::string in=std::string(v[4])+" ",t;
  for(char ch:in){ if(ch!=' '){t+=ch;continue;} if(t.empty())continue;
    int a=0,b=0;
    if(t[0]=='@'){sscanf(t.c_str(),"@%d,%d",&a,&b);printf("go %d,%d: %d\n",a,b,go(a,b));}
    else if(t[0]=='M'){for(int i=0,n=atoi(t.c_str()+1);i<n;i++)step(i%24<4?1:(i%24>=12&&i%24<16&&(i/24)%6==5)?8:0);}
    else if(t[0]=='T'){int g=0,m=0,w=0;sscanf(t.c_str(),"T%d.%d.%d",&g,&m,&w);uint32_t e=r32(0x02036DFC+4);int nw=r8(e+1),m0=pos().m;
      for(int i=0;i<nw&&pos().m==m0;i++){uint32_t a=r32(e+8)+8*i;uint8_t o[3]={(uint8_t)r8(a+5),(uint8_t)r8(a+6),(uint8_t)r8(a+7)};c->rawWrite8(c,a+5,-1,w);c->rawWrite8(c,a+6,-1,m);c->rawWrite8(c,a+7,-1,g);warp(i);for(int j=0;j<3;j++)c->rawWrite8(c,a+5+j,-1,o[j]);}
      printf("jump to %d.%d: %s\n",g,m,pos().m==(g<<8|m)?"ok":"FAILED");}
    else if(t[0]=='X'){int g=-1,m=-1;sscanf(t.c_str(),"X%d.%d",&g,&m);uint32_t e=r32(0x02036DFC+4);int nw=r8(e+1),m0=pos().m;
      for(int i=0;i<nw&&pos().m==m0;i++){uint32_t w=r32(e+8)+8*i;if(g>=0&&(r8(w+7)!=g||r8(w+6)!=m))continue;warp(i);} printf("exit: %d\n",pos().m!=m0);}
    else if(t[0]=='W'){printf("warp: %d\n",warp(atoi(t.c_str()+1)));}
    else {const char* names="ABsSRLUDrl"; const char* q=strchr(names,t[0]); step(q?1u<<(q-names):0,atoi(t.c_str()+1));}
    t.clear(); state(c,F); }
  bmp(OUT+"_end.bmp");
  if(n>6&&strcmp(v[6],"-")){VFile* f=VFileOpen(v[6],O_CREAT|O_TRUNC|O_RDWR);printf("savestate %d\n",f&&mCoreSaveStateNamed(c,f,0));if(f)f->close(f);}
  if(n>7){auto dump=[&](const char* nm,uint32_t a,uint32_t len){FILE* f=fopen((std::string(v[7])+"/"+nm).c_str(),"wb");for(uint32_t i=0;i<len;i+=2){uint16_t x=c->busRead16(c,a+i);fwrite(&x,2,1,f);}fclose(f);};
    dump("io",0x04000000,0x60);dump("pal",0x05000000,0x400);dump("vram",0x06000000,0x18000);dump("oam",0x07000000,0x400);dump("ewram",0x02000000,0x40000);dump("iwram",0x03000000,0x8000);bmp(std::string(v[7])+"/frame.bmp");}
  c->deinit(c); return 0;
}

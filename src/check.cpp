// The self-check (Mac only): plays the game by itself, looks at every frame and writes down what is wrong. Driven by tools/check.py.
//   hd2d --check walk --areas 3.19,5.4 --out dir --frames 2400     one JSON line per finding, with a picture of the first time it happened
#define GL_SILENCE_DEPRECATION
#include "engine.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <queue>
#include <set>
#include <string>
#include <vector>
#include <ctime>
#include <cstdarg>
#include <unistd.h>
#include <mach/mach.h>
typedef uint32_t u32;typedef uint8_t u8;
static u32 R1(u32 a){return engineRead(a,1);}static u32 R2(u32 a){return engineRead(a,2);}static u32 R4(u32 a){return engineRead(a,4);}static int S2(u32 a){return (int16_t)engineRead(a,2);}
static const u32 SB=0x03005008,VM=0x03005040,HDR=0x02036DFC,CB=0x030030F4,WORLD=0x080565B5,AV=0x02037078,OBJ=0x02036E38;
static double ms(){timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static GLuint TF,TT,BF_,BT;static int CW=480,CH=338,BW=960,BH=676;static std::string OUT;static int TOD=0;
static void target(GLuint&t,GLuint&f,int w,int h){glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,0);glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);}
static void bmp(const std::string&p,int w,int h,const u8*bgra){FILE*o=fopen(p.c_str(),"wb");if(!o)return;u8 H[54]={'B','M'};auto q=[&](int a,u32 x){memcpy(H+a,&x,4);};q(2,54+w*h*4);q(10,54);q(14,40);q(18,w);q(22,h);H[26]=1;H[28]=32;q(34,w*h*4);fwrite(H,1,54,o);fwrite(bgra,1,w*h*4,o);fclose(o);}
// our picture (large) with the original one beside it
static void freed(EngineView&v){float q[4];const char*e=getenv("HD_FREE");if(e&&sscanf(e,"%f,%f,%f,%f",q,q+1,q+2,q+3)==4){v.l=q[0]*v.w;v.t=q[1]*v.h;v.r=q[2]*v.w;v.b=q[3]*v.h;}}   // the part the thumbs leave free, as in the app: left, top, right, bottom, in parts of the picture
// For checks that only ask the engine where things are and never look at the picture: seven of eight pictures are worked out in full but not painted (HD_PAINT=1 paints all).
// Every photo of a finding is painted anew.
static EngineInfo sketch(GLuint t,const EngineView&v){static const bool all=getenv("HD_PAINT");static int n=0;const bool off=!all&&n++%8;if(off)glEnable(GL_RASTERIZER_DISCARD);EngineInfo e=engineRender(t,v,TOD,1,false);if(off)glDisable(GL_RASTERIZER_DISCARD);return e;}
static int PHOTO=0;static std::function<void(const std::string&,float,float)> OWNPHOTO;static void photo(const std::string&name,float mx=-1,float my=-1){if(OWNPHOTO){OWNPHOTO(name,mx,my);return;}PHOTO=6;static const int fold=getenv("HD_FOLD")?atoi(getenv("HD_FOLD")):0;/* plain rows under the picture, as half folded */static const float dots=getenv("HD_K")?atof(getenv("HD_K")):1.5f;EngineView v{BW,BH-fold,0,0,(float)BW,(float)BH-fold,dots,fold};freed(v);engineRender(BF_,v,TOD,1,false);std::vector<u8> a(BW*BH*4),o((BW+480)*BH*4,24);glBindFramebuffer(GL_FRAMEBUFFER,BF_);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,BW,BH,GL_BGRA,GL_UNSIGNED_BYTE,a.data());int W=BW+480;for(int y=0;y<BH;y++)memcpy(&o[y*W*4],&a[y*BW*4],BW*4);const u32*g=enginePicture();for(int y=0;y<320;y++)for(int x=0;x<480;x++){u32 c=g[y/2*256+x/2];u8*d=&o[((BH-1-y)*W+BW+x)*4];d[0]=c>>16;d[1]=c>>8;d[2]=c;}
  if(mx>=0){int cx=mx*BW,cy=(1-my)*BH;for(int i=-26;i<=26;i++)for(int t=0;t<3;t++)for(int s=0;s<4;s++){int x=s<2?cx+i:cx+(s==2?-26-t:26+t),y=s<2?cy+(s?26+t:-26-t):cy+i;if(x>=0&&y>=0&&x<BW&&y<BH){u8*d=&o[(y*W+x)*4];d[0]=40;d[1]=40;d[2]=255;}}}
  bmp(OUT+"/"+name+".bmp",W,BH,o.data());}
static std::vector<std::pair<int,int>> parseAreas(const std::string&s){std::vector<std::pair<int,int>> v;const char*q=s.c_str();while(*q){int a,b;if(sscanf(q,"%d.%d",&a,&b)==2)v.push_back({a,b});q=strchr(q,',');if(!q)break;q++;}return v;}
static int area(){u32 s=R4(SB);return (int)R1(s+4)<<8|R1(s+5);}
static bool worldOn(){return R4(CB)==WORLD;}
static bool locked(){return R1(0x03000f9c);}
static u32 heroObj(){return OBJ+0x24*R1(AV+5);}
static int LOUD=0;   // the loudest the game got (measured, never played)
bool recOpen(const char*,int,int);void recFrame(const uint8_t*,const int16_t*,int);void recClose();
// scene command "rec": every frame goes into a film, with the game's own sound in the file (nothing is played aloud)
static struct{bool on=false;float nearA=1,nearB=1;int nearN=1,nearI=1;int w=0,h=0;GLuint t=0,f=0;std::vector<uint8_t> im;}REC;static void recStep(const int16_t*pcm,int n);
static void step(u32 k,int n=1){while(n-->0){engineStep(k);if(getenv("HD_TALKS")){static bool was=false;static int f=0;f++;bool t=engineTalks();if(t!=was)printf("frame %d: %s\n",f,t?"words":"no words");was=t;}int16_t a[4096];int c=engineAudio(a,2048);for(int j=0;j<c*2;j++)LOUD=std::max(LOUD,std::abs((int)a[j]));if(REC.on)recStep(a,c);}}
// go straight to any place in the game: exit number, or a square when that is -1
static bool jump(int g,int n,int warp,int x=-1,int y=-1){for(int i=0;i<300&&!worldOn();i++)step(i%8<2);u32 d=0x02031dbc;engineWrite(d,1,g);engineWrite(d+1,1,n);engineWrite(d+2,1,warp&255);engineWrite(d+4,2,x&0xffff);engineWrite(d+6,2,y&0xffff);engineCall(0x08055378);engineCall(0x08000544,0x0805671c|1);
  for(int i=0;i<400;i++){step(0);if(i>40&&worldOn()&&area()==(g<<8|n)&&engineRead(0x02037ab8+7,1)<128)break;}engineWrite(0x020386dc,1,1);return worldOn()&&area()==(g<<8|n);}
static void free_(int most=900){int still=0;for(int i=0;i<most&&still<20;i++){bool b=worldOn()&&!locked();still=b?still+1:0;step(b?0:i%16<3?(i/16%5==4?2:1):0);}}
struct Nav{int w,h;std::vector<int> cell,beh;std::set<int> bad;};static Nav nav;
static u32 attrOf(int m){u32 l=R4(HDR);return m<640?R4(R4(R4(l+0x10)+0x14)+4*m):R4(R4(R4(l+0x14)+0x14)+4*(m-640));}
static void readNav(){nav=Nav();nav.w=(int)R4(VM)-15;nav.h=(int)R4(VM+4)-14;if(nav.w<1||nav.h<1||nav.w>400||nav.h>400){nav.w=nav.h=0;return;}u32 p=R4(VM+8);for(int y=0;y<nav.h;y++)for(int x=0;x<nav.w;x++){int c=R2(p+2*((y+7)*(nav.w+15)+x+7));nav.cell.push_back(c);nav.beh.push_back(attrOf(c&1023)&0x1ff);}
  u32 ev=R4(HDR+4);if(ev){int n=R1(ev+1);u32 q=R4(ev+8);for(int i=0;i<n;i++){int x=S2(q+8*i),y=S2(q+8*i+2);if(x>=0&&y>=0&&x<nav.w&&y<nav.h)nav.bad.insert(y*nav.w+x);}}}
static const int DX[4]={1,-1,0,0},DY[4]={0,0,-1,1};static const u32 KEY[4]={16,32,64,128};
static int ledgeDir(int b){return b==0x38?0:b==0x39?1:b==0x3a?2:b==0x3b?3:-1;}
static bool pass(int x,int y,int d,const std::set<int>&npc){int X=x+DX[d],Y=y+DY[d];if(X<0||Y<0||X>=nav.w||Y>=nav.h)return false;int j=Y*nav.w+X,i=y*nav.w+x;if(nav.bad.count(j)||npc.count(j)||nav.bad.count(1000000+i*4+d))return false;int l=ledgeDir(nav.beh[j]);if(l>=0){if(l!=d)return false;int X2=X+DX[d],Y2=Y+DY[d];return X2>=0&&Y2>=0&&X2<nav.w&&Y2<nav.h&&!(nav.cell[Y2*nav.w+X2]>>10&3);}
  if(nav.cell[j]>>10&3)return false;int ea=nav.cell[i]>>12,eb=nav.cell[j]>>12;int b=nav.beh[j];if(b==0x10||b==0x11||b==0x12||b==0x15||b==0x13||(b>=0x50&&b<=0x53))return false;return ea==eb||!ea||!eb||ea==15||eb==15;}
static std::vector<int> distTo(int goal,const std::set<int>&npc){std::vector<int> D(nav.w*nav.h,-1);if(goal<0||goal>=(int)D.size())return D;/* 3.51 is one square big and he does not stand on it */D[goal]=0;std::queue<int> q;q.push(goal);std::vector<std::vector<int>> none;while(!q.empty()){int c=q.front();q.pop();int x=c%nav.w,y=c/nav.w;for(int d=0;d<4;d++){int px=x-DX[d],py=y-DY[d];if(px<0||py<0||px>=nav.w||py>=nav.h)continue;int p=py*nav.w+px;if(D[p]<0&&!(nav.cell[p]>>10&3)&&pass(px,py,d,npc)&&ledgeDir(nav.beh[c])<0){D[p]=D[c]+1;q.push(p);}
      int qx=x-2*DX[d],qy=y-2*DY[d];if(qx<0||qy<0||qx>=nav.w||qy>=nav.h)continue;int m=(y-DY[d])*nav.w+x-DX[d];if(ledgeDir(nav.beh[m])==d){int s=qy*nav.w+qx;if(D[s]<0&&!(nav.cell[s]>>10&3)){D[s]=D[c]+1;q.push(s);}}}}return D;}
static std::set<int> npcs(){std::set<int> s;for(int i=0;i<16;i++){u32 o=OBJ+0x24*i;if(!(R1(o)&1)||o==heroObj())continue;for(int k:{0x10,0x14}){int x=S2(o+k)-7,y=S2(o+k+2)-7;if(x>=0&&y>=0&&x<nav.w&&y<nav.h)s.insert(y*nav.w+x);}}return s;}
static std::map<std::string,int> found;static FILE* LOG;static int FR=0;static std::map<std::string,int> count_;
static std::string areaName(){int a=area();char b[16];snprintf(b,16,"%d.%d",a>>8,a&255);return b;}
static void note(const char*kind,const std::string&key,const std::string&text,float mx=-1,float my=-1,bool pic=true){std::string k=areaName()+"|"+kind+"|"+key;if(++count_[k]>1)return;static std::map<std::string,int> per;int n=per[areaName()+kind]++;char f[128]="";if(pic&&n<6){snprintf(f,128,"%s_%s_%d",areaName().c_str(),kind,n);photo(f,mx,my);}u32 s=R4(SB);fprintf(LOG,"{\"area\":\"%s\",\"kind\":\"%s\",\"key\":\"%s\",\"text\":\"%s\",\"frame\":%d,\"at\":[%d,%d],\"pic\":\"%s\"}\n",areaName().c_str(),kind,key.c_str(),text.c_str(),FR,S2(s),S2(s+2),f);fflush(LOG);}
static std::string fmt(const char*f,...){char b[400];va_list a;va_start(a,f);vsnprintf(b,400,f,a);va_end(a);return b;}
struct Watch{float hx=-1,hy=-1;int builds=0,area=-1;std::vector<float> g1,g2,o1,o2;int calm=0;std::map<int,InspSpr> last;double worst=0,sum=0;int n=0;int lift=0,hid=0,off=0;float lx=0,ly=0;int dark=0;};
static void grid(const u8*p,int w,int h,int stride,std::vector<float>&g){g.assign(16*12*3,0);std::vector<int> c(16*12,0);for(int y=0;y<h;y+=2)for(int x=0;x<w;x+=2){int q=(y*12/h)*16+x*16/w;const u8*s=p+(y*stride+x)*4;for(int k=0;k<3;k++)g[q*3+k]+=s[k];c[q]++;}for(int i=0;i<16*12;i++)for(int k=0;k<3;k++)g[i*3+k]/=std::max(1,c[i]);}
static float diff(const std::vector<float>&a,const std::vector<float>&b){if(a.size()!=b.size())return 0;float m=0;for(size_t i=0;i<a.size();i+=3)m=std::max(m,(std::fabs(a[i]-b[i])+std::fabs(a[i+1]-b[i+1])+std::fabs(a[i+2]-b[i+2]))/3);return m;}
// how much of a character the original itself shows (0..1): its dots are looked for in the original picture, a step of the camera to and fro
static float shownThere(int who,const std::vector<InspSpr>&s){int full=0,best=0;for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){int n=0,f=0;for(auto&q:s){if(q.who!=who)continue;u32 o=0x07000000+8*q.slot,a=R2(o),b=R2(o+2),c=R2(o+4);if(a>>8&1||a>>13&1)continue;static const int W[3][4]={{8,16,32,64},{16,32,32,64},{8,8,16,32}},H[3][4]={{8,16,32,64},{8,8,16,32},{16,32,32,64}};int sh=a>>14&3,sz=b>>14&3;if(sh>2)continue;int w=W[sh][sz],h=H[sh][sz],x=(b&511)>=256?(int)(b&511)-512:b&511,y=(a&255)>=160?(int)(a&255)-256:a&255;
      for(int v=0;v<h;v++)for(int u=0;u<w;u++){int U=b>>12&1?w-1-u:u,V=b>>13&1?h-1-v:v,t=((c&1023)+(V>>3)*(w/8)+(U>>3))&1023,i=R1(0x06010000+t*32+(V&7)*4+((U&7)>>1))>>(4*(U&1))&15;int X=x+u+dx,Y=y+v+dy;if(!i||X<0||Y<0||X>=240||Y>=160)continue;f++;u32 p=R2(0x05000200+(c>>12)*32+2*i),e=enginePicture()[Y*256+X];n+=(e>>3&31)==(p&31)&&(e>>11&31)==(p>>5&31)&&(e>>19&31)==(p>>10&31);}}full=f;best=std::max(best,n);}return full?best/(float)full:0;}
// does our finished picture show anything of a character at that place? drawn once more without characters and compared
static float shownHere(float sx,float sy,int w,int h){EngineView v{CW,CH,0,0,(float)CW,(float)CH,1};std::vector<u8> a(CW*CH*4),b(CW*CH*4);glBindFramebuffer(GL_FRAMEBUFFER,TF);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,CW,CH,GL_BGRA,GL_UNSIGNED_BYTE,a.data());engineNobody(true);engineRender(TF,v,TOD,1,false);glBindFramebuffer(GL_FRAMEBUFFER,TF);glReadPixels(0,0,CW,CH,GL_BGRA,GL_UNSIGNED_BYTE,b.data());engineNobody(false);engineRender(TF,v,TOD,1,false);int X=sx*CW,Y=(1-sy)*CH,n=0,d=0;for(int y=std::max(0,Y);y<std::min(CH,Y+h*2);y++)for(int x=std::max(0,X-w);x<std::min(CW,X+w);x++){int i=(y*CW+x)*4,e=0;for(int k=0;k<3;k++)e+=std::abs(a[i+k]-b[i+k]);n++;d+=e>36;}return n?d/(float)n:0;}
// one frame of play, drawn and examined
static void look(Watch&w,u32 keys){
  step(keys);FR++;EngineView v{CW,CH,0,0,(float)CW,(float)CH,1};double t=ms();EngineInfo inf=engineRender(TF,v,TOD,1,false);glFinish();t=ms()-t;w.sum+=t;w.n++;
  int a=area();if(a!=w.area){w.area=a;w.builds=engineBuilds();w.hx=-1;w.last.clear();w.g1.clear();w.g2.clear();w.calm=0;w.dark=0;}
  if(!inf.world){w.g1.clear();w.g2.clear();w.last.clear();w.calm=0;return;}
  int b=engineBuilds();if(b!=w.builds){w.builds=b;if(w.calm>30)note("rebuild","r","the area's scenery was rebuilt while playing",-1,-1,false);}else if(w.n>30&&PHOTO<=0)w.worst=std::max(w.worst,t);if(PHOTO>0)PHOTO--;
  float li=engineLight();bool bright=li>.97f;w.calm=bright?w.calm+1:0;
  std::vector<InspSpr> s;static std::vector<u8> px(CW*CH*4);engineInspect(CW,CH,s);if(!bright)return;
  int hero=R1(AV+5);bool scripted=locked();
  // the hero's own pieces: same height, same place on the screen
  int full=0,vis=0;float up=99,sx=0,sy=0;int hop=0;std::map<int,int> occ;const InspSpr*top=nullptr;for(auto&q:s)if(q.who==hero){full+=q.full;vis+=q.vis;up=std::min(up,q.up-std::max(0,q.hop)*.0575f);if(!top||q.sy>top->sy)top=&q;hop=q.hop;}
  bool moved=std::fabs(inf.camX-w.lx)+std::fabs(inf.camY-w.ly)>0;w.lx=inf.camX;w.ly=inf.camY;
  int cx=(int)std::floor((inf.camX+120)/16),cy=(int)std::floor((inf.camY+80)/16);
  if(top){sx=top->sx;sy=top->sy;if(w.hx<0&&!hop){w.hx=sx;w.hy=sy;}
    bool seat=false;for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)seat|=engineElevAt(cx+a,cy+b)>0;   // stepping onto a chair or down from it takes a whole step
    if(!hop&&up>.01f&&up<99&&!seat)note("lifted",fmt("hero-%s",engineKindName(engineKindAt(cx,cy))),fmt("the hero floats %.2f squares above the ground on %s",up,engineKindName(engineKindAt(cx,cy))),sx,sy);
    float d=std::hypot((sx-w.hx)*CW,(sy-w.hy)*CH);static float px_=-1,py_=-1;float dd=px_<0?0:std::hypot((sx-px_)*CW,(sy-py_)*CH);px_=sx;py_=sy;if(w.hx>=0&&!hop&&!scripted&&(seat?dd>3.2f:d>1.5f)&&d<200)note("jumped",fmt("hero-%s",engineKindName(engineKindAt(cx,cy))),fmt("the hero jumps %.1f dots on the screen on %s",seat?dd:d,engineKindName(engineKindAt(cx,cy))),sx,sy);
    if(full>40&&vis<full*.55f&&shownThere(hero,s)>vis/(float)full+.3f&&shownHere(sx,sy,16,32)<.3f)note("hidden",fmt("hero-%s-%d",engineKindName(top->occKind),top->occKind<0?-1:(int)(nav.w&&top->occX>=0&&top->occY>=0&&top->occX<nav.w&&top->occY<nav.h?nav.cell[top->occY*nav.w+top->occX]&1023:-1)),fmt("only %d%% of the hero can be seen, behind %s at %d,%d",vis*100/full,engineKindName(top->occKind),top->occX,top->occY),sx,sy);}
  else if(!scripted&&R1(AV)&&w.calm>10)note("gone","hero","the hero is not drawn");
  // everybody else
  {int veil=0;for(auto&q:s)if(q.who<0)veil+=q.vis;if(veil>CW*CH*.35f)note("veil","v",fmt("effect pictures cover %d%% of the screen",veil*100/(CW*CH)));}   // fog that stands in the world like walls
  std::map<int,InspSpr> now;for(auto&q:s){if(q.who==hero)continue;float X=q.sx,Y=q.sy;if(q.who<0){static const std::set<u32> known={0x080dcce0,0x080dbc2c,0x080dbe50};if(q.full>12&&q.cls==2&&!known.count(q.cb))note("effect",fmt("%x-%dx%d",q.cb,q.w,q.h),fmt("an effect picture stands in the world (routine %x, %dx%d)",q.cb,q.w,q.h),X,Y);continue;}
    if(now.count(q.who)){if(q.sy>now[q.who].sy){int f=now[q.who].full,vv=now[q.who].vis;now[q.who]=q;now[q.who].full+=f;now[q.who].vis+=vv;}else{now[q.who].full+=q.full;now[q.who].vis+=q.vis;}}else now[q.who]=q;}
  for(auto&p:now){auto&q=p.second;if(q.sx<.03f||q.sx>.97f||q.sy<.12f||q.sy>.95f)continue;int ex=(int)std::floor(q.wx),ey=(int)std::floor(q.wz);u32 gfx=R1(OBJ+0x24*p.first+5);
    if(!q.hop&&q.up>.05f&&engineElevAt(ex,ey)<=0&&engineElevAt(ex,ey-1)<=0)note("lifted",fmt("npc%d",gfx),fmt("a character (look %d) floats %.2f squares above the ground at %d,%d",gfx,q.up,ex,ey),q.sx,q.sy);
    if(q.full>40&&q.vis<q.full*.5f&&shownThere(p.first,s)>q.vis/(float)q.full+.3f&&shownHere(q.sx,q.sy,q.w,q.h)<.3f)note("hidden",fmt("npc%d-%d-%d",gfx,q.occX,q.occY),fmt("only %d%% of a character (look %d) at %d,%d can be seen, behind %s at %d,%d",q.vis*100/q.full,gfx,ex,ey,engineKindName(q.occKind),q.occX,q.occY),q.sx,q.sy);
    if(w.last.count(p.first)&&!q.hop){auto&l=w.last[p.first];float d=std::fabs(q.wx-l.wx)+std::fabs(q.wz-l.wz);if(l.w==q.w&&l.h==q.h&&d>.26f&&d<3)note("jumped",fmt("npc%d",gfx),fmt("a character (look %d) moves %.2f squares in one frame at %d,%d",gfx,d,ex,ey),q.sx,q.sy);}}
  w.last=now;
  // a picture that changes for one frame and changes back
  glBindFramebuffer(GL_FRAMEBUFFER,TF);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,CW,CH,GL_BGRA,GL_UNSIGNED_BYTE,px.data());std::vector<float> g,o;grid(px.data(),CW,CH,CW,g);grid((const u8*)enginePicture(),240,160,256,o);
  if(w.calm>3&&w.g1.size()&&w.g2.size()){float d1=diff(w.g1,w.g2),d2=diff(g,w.g1),d3=diff(g,w.g2),q1=diff(w.o1,w.o2);if(d1>9&&d2>9&&d3<std::min(d1,d2)*.4f&&q1<9)note("blink","b",fmt("the picture blinked for one frame (%.0f of 255) while the original did not",d1));}
  float lum=0;for(float x:g)lum+=x;lum/=g.size();float ol=0;for(float x:o)ol+=x;ol/=o.size();if(lum<9&&ol>30){if(++w.dark==20)note("dark","d",fmt("our picture is dark (%.0f) while the original is not (%.0f)",lum,ol));}else w.dark=0;
  w.g2=w.g1;w.g1=g;w.o2=w.o1;w.o1=o;(void)moved;}
static bool enter(int g,int n);
static void walkArea(int g,int n,int frames){Watch w;readNav();if(!nav.w)return;FR=0;std::map<int,int> seen;auto pos=[&]{u32 s=R4(SB);return S2(s+2)*nav.w+S2(s);};int home=area(),goal=-1,stuck=0,lastPos=-1,hold=0;std::vector<int> D;std::set<int> given;int budget=frames,talked=0,rounds=0;
  if(getenv("HD_CHK"))printf("start pos %d cell %x nav %dx%d bad %d locked %d\n",pos(),nav.cell[pos()],nav.w,nav.h,(int)nav.bad.size(),locked());for(int f=0;f<frames;f++){if(!worldOn()){look(w,f%10<3?(f/10%6==5?2:1):0);if(!worldOn()&&f>frames-200)break;continue;}
    if(area()!=home){u32 s=R4(SB);(void)s;note("left","l","the walk left the area",-1,-1,false);enter(g,n);free_();readNav();home=area();if(home!=(g<<8|n))return;goal=-1;w=Watch();continue;}
    if(locked()){look(w,f%12<3?(f/12%7==6?2:1):0);if(++talked>900)break;continue;}talked=0;
    int p=pos();if(p<0||p>=nav.w*nav.h){look(w,f/40%2?64:128);continue;}
    if(p!=lastPos){seen[nav.cell[p]&1023]++;lastPos=p;hold=0;}else hold++;
    if(goal<0||p==goal||given.count(goal)){ // the nearest square with art we have not stood on yet; when all are known, somewhere far
      auto np=npcs();std::vector<int> F(nav.w*nav.h,-1);std::queue<int> q;q.push(p);F[p]=0;int best=-1,far=p;while(!q.empty()){int c=q.front();q.pop();far=c;if(!seen.count(nav.cell[c]&1023)&&!given.count(c)){best=c;break;}for(int d=0;d<4;d++){int x=c%nav.w,y=c/nav.w;if(!pass(x,y,d,np))continue;int t=(y+DY[d])*nav.w+x+DX[d];if(ledgeDir(nav.beh[t])>=0)t=(y+2*DY[d])*nav.w+x+2*DX[d];if(F[t]<0){F[t]=F[c]+1;q.push(t);}}}
      if(best<0){if(far==p||budget<=0){for(int i=0;i<30;i++)look(w,0);break;}best=far;if(++rounds%6==0)break;}goal=best;D=distTo(goal,np);if(D[p]<0){given.insert(goal);goal=-1;continue;}}
    int k=-1,bd=1<<20;static std::set<int> none;auto np=npcs();for(int d=0;d<4;d++){int x=p%nav.w,y=p/nav.w;if(!pass(x,y,d,np))continue;int t=(y+DY[d])*nav.w+x+DX[d];if(ledgeDir(nav.beh[t])>=0)t=(y+2*DY[d])*nav.w+x+2*DX[d];if(D[t]>=0&&D[t]<bd){bd=D[t];k=d;}}
    if(k<0||hold>50){if(k>=0)nav.bad.insert(1000000+p*4+k);given.insert(goal);goal=-1;hold=0;if(++stuck>25)break;look(w,0);continue;}
    look(w,KEY[k]|(f/600%2?2:0));}
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"squares\":%d,\"art\":%d,\"ms\":%.2f,\"worst\":%.1f}\n",g,n,FR,nav.w*nav.h,(int)seen.size(),w.n?w.sum/w.n:0,w.worst);fflush(LOG);}
// an area without doors: begin in the middle of its largest piece of open ground
static bool enter(int g,int n){u32 h=R4(R4(0x083526A8+4*g)+4*n),ev=R4(h+4);int nw=ev?(int)R1(ev+1):0;if(nw)return jump(g,n,0);if(!jump(g,n,-1,2,2))return false;readNav();if(!nav.w)return false;std::vector<int> id(nav.w*nav.h,-1);std::set<int> none;int best=-1,bn=0;
  for(int i=0;i<nav.w*nav.h;i++){if(id[i]>=0||(nav.cell[i]>>10&3)||ledgeDir(nav.beh[i])>=0)continue;std::vector<int> v{i};id[i]=i;for(size_t k=0;k<v.size();k++)for(int d=0;d<4;d++){int x=v[k]%nav.w,y=v[k]/nav.w;if(!pass(x,y,d,none))continue;int t=(y+DY[d])*nav.w+x+DX[d];if(id[t]<0&&ledgeDir(nav.beh[t])<0){id[t]=i;v.push_back(t);}}if((int)v.size()>bn){bn=(int)v.size();best=v[v.size()/2];}}
  return best<0||jump(g,n,-1,best%nav.w,best/nav.w);}
// ---- everything that is not walking: ways between areas, menus, memory, saving ----
static double memory_(){task_vm_info_data_t i;mach_msg_type_number_t c=TASK_VM_INFO_COUNT;task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&i,&c);return i.phys_footprint/1048576.;}
struct Seam{int black=0,late=0,wrong=0,frames=0;double worst=0;std::vector<float> g,o;float L=0,O=0;bool world=false;};
// one frame during which anything may happen: compares how bright both pictures are, where the world is drawn, and what the graphics driver says
static bool shownArena=false;static void seam(Seam&s,u32 keys){step(keys);FR++;s.frames++;EngineView v{CW,CH,0,0,(float)CW,(float)CH,1};freed(v);double t=ms();EngineInfo inf=engineRender(TF,v,TOD,1,false);glFinish();s.worst=std::max(s.worst,ms()-t);s.world=inf.world;shownArena=inf.battle;if(shownArena){std::vector<u8> r(CW*4*4);int m=0;glBindFramebuffer(GL_FRAMEBUFFER,TF);glReadPixels(0,CH/2,CW,4,GL_BGRA,GL_UNSIGNED_BYTE,r.data());for(size_t i=0;i<r.size();i+=4)m=std::max({m,(int)r[i],(int)r[i+1],(int)r[i+2]});shownArena=m>40;}/* black does not count */static std::vector<u8> px(CW*CH*4);glBindFramebuffer(GL_FRAMEBUFFER,TF);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,CW,CH,GL_BGRA,GL_UNSIGNED_BYTE,px.data());
  if(PHOTO>0){PHOTO--;}if(GLenum e=glGetError())note("driver",fmt("%x",e),fmt("the graphics driver reports error %x",e));grid(px.data(),CW,CH,CW,s.g);grid((const u8*)enginePicture(),240,160,256,s.o);float L=0,O=0;for(float x:s.g)L+=x;L/=s.g.size();for(float x:s.o)O+=x;O/=s.o.size();s.L=L;s.O=O;
  if(getenv("HD_SEAM"))printf("%d world %d ours %.0f original %.0f fade %.2f blank %d win %x-%x battle %d\n",FR,inf.world,L,O,engineLight(),R2(0x04000000)>>7&1,R2(0x04000044)>>8,R2(0x04000044)&255,inf.battle);s.black=O<2?s.black+1:0;static float before=0;float two=std::min(L,before);before=L;if(s.black>2&&two>24)note("flash","f",fmt("the original is black between two pictures, ours is not (%.0f)",L));
  s.late=inf.world&&O>45&&engineLight()>.97f&&L<8?s.late+1:0;if(s.late==5)note("late","l",fmt("our picture stays dark (%.0f) for more than 5 frames while the original is lit (%.0f)",L,O));
  s.wrong=inf.world&&engineCameraError()?s.wrong+1:0;if(s.wrong==3)note("place","p","the world is drawn on the wrong square");}
struct Way{int x,y,id,n,g;};
static std::vector<Way> ways(){std::vector<Way> v;u32 ev=R4(HDR+4);if(!ev)return v;int n=R1(ev+1);u32 q=R4(ev+8);for(int i=0;i<n;i++,q+=8)v.push_back({S2(q),S2(q+2),(int)R1(q+5),(int)R1(q+6),(int)R1(q+7)});return v;}
static void doorsOf(int g,int n){readNav();auto W=ways();std::set<int> to;int tried=0,went=0;double slow=0;for(size_t i=0;i<W.size();i++){auto w=W[i];if(w.g>=0x7f||!to.insert(w.g<<8|w.n).second)continue;if(i||area()!=(g<<8|n)){if(!jump(g,n,(int)i))continue;}free_();readNav();if(!nav.w||w.x<0||w.y<0||w.x>=nav.w||w.y>=nav.h)continue;tried++;Seam s;FR=0;int T=w.y*nav.w+w.x,home=area(),turn=0;auto pos=[&]{u32 b=R4(SB);return S2(b+2)*nav.w+S2(b);};
    // one step away from the door first, then back into it
    for(int d:{3,2,0,1}){if(pos()!=T)break;std::set<int> none;int c=nav.cell[T];(void)c;for(int k=0;k<20&&pos()==T&&area()==home;k++)seam(s,KEY[d]);}
    for(int k=0;k<12;k++)seam(s,0);nav.bad.erase(T);bool out=false;int f=0;for(;f<900&&!out;f++){if(area()!=home||!worldOn()){out=true;break;}if(locked()){seam(s,f%14<3?(f/14%7==6?2:1):0);continue;}int p=pos();if(p==T){turn++;seam(s,KEY[(turn/26)%4==0?2:(turn/26)%4==1?3:(turn/26)%4==2?0:1]);continue;}
      auto D=distTo(T,npcs());int k=-1,bd=1<<20;int x=p%nav.w,y=p/nav.w;for(int d=0;d<4;d++){int X=x+DX[d],Y=y+DY[d];if(X<0||Y<0||X>=nav.w||Y>=nav.h)continue;int t=Y*nav.w+X;if(t==T){k=d;break;}if(D[t]>=0&&D[t]<bd&&!(nav.cell[t]>>10&3)){bd=D[t];k=d;}}if(k<0)break;seam(s,KEY[k]);}
    if(!out)continue;went++;int calm=0,q=0;for(;q<700&&calm<25;q++){bool b=worldOn()&&!locked();calm=b?calm+1:0;seam(s,b?0:q>200&&q%16<3?(q/16%5==4?2:1):0);}slow=std::max(slow,s.worst);if(calm<25)note("stuck",fmt("%d",(int)i),fmt("the way to %d.%d does not end in a free step after %d frames",w.g,w.n,q));}
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"tried\":%d,\"went\":%d,\"worst\":%.1f}\n",g,n,FR,tried,went,slow);fflush(LOG);}
// pictures that fill the screen must look like the original ones; panels over the world must be complete
static void same(Seam&s,const std::string&what){if(!s.world){const int fw=(int)(480*.97f),fh=(int)(320*.97f),x0=(480-fw)/2,y0=(CH-fh)/2;static std::vector<u8> px(CW*CH*4);glBindFramebuffer(GL_FRAMEBUFFER,TF);glReadPixels(0,0,CW,CH,GL_BGRA,GL_UNSIGNED_BYTE,px.data());std::vector<u8> up((size_t)fw*fh*4);for(int y=0;y<fh;y++)memcpy(&up[(size_t)y*fw*4],&px[((size_t)(CH-1-y0-y)*CW+x0)*4],fw*4);std::vector<float> a,o=s.o;grid(up.data(),fw,fh,fw,a);for(size_t i=0;i<o.size();i+=3)std::swap(o[i],o[i+2]);float ma=0,mo=0,aa=0,oo=0,ao=0;int N=(int)a.size();for(int i=0;i<N;i++){ma+=a[i]/N;mo+=o[i]/N;}for(int i=0;i<N;i++){aa+=(a[i]-ma)*(a[i]-ma);oo+=(o[i]-mo)*(o[i]-mo);ao+=(a[i]-ma)*(o[i]-mo);}float best=oo<N*4.f?std::fabs(ma-mo)/255:1-ao/std::sqrt(aa*oo+1);if(getenv("HD_CHK"))printf("%s: full picture, off by %.3f\n",what.c_str(),best);if(best>.08f)note("unlike",what,fmt("%s does not look like the original (%.0f%% alike)",what.c_str(),100-100*best));return;}
  if(engineLight()<.99f)return;const u32*h=engineHud(),*g=enginePicture();int n=0,bad=0;for(int y=0;y<160;y++)for(int x=0;x<240;x++){u32 c=h[y*240+x];if(c>>24<200)continue;n++;u32 e=g[y*256+x];for(int k=0;k<24;k+=8)if(std::abs((int)(c>>k&255)-(int)(e>>k&255))>28){bad++;break;}}if(getenv("HD_CHK"))printf("%s: panel of %d dots, %d differ\n",what.c_str(),n,bad);if(n>200&&bad>n*.04)note("panel",what,fmt("%s: %d of %d dots of the panel differ from the original",what.c_str(),bad,n));if(!n)note("panel",what+"0",what+": the panel is not drawn");}
static void menus(int g,int n){FR=0;Seam s;auto idle=[&](int k){while(k-->0)seam(s,0);};auto press=[&](u32 k,int w){for(int i=0;i<4;i++)seam(s,k);idle(w);};auto home=[&]{for(int i=0;i<14&&(!worldOn()||locked());i++)press(2,30);idle(20);};
  for(int i=0,items=7;i<items-1;i++){home();press(8,40);if(!worldOn())continue;items=(int)R1(0x020370f5);for(int k=0;k<9&&(int)R1(0x020370f4)!=i;k++)press(128,8);if(!i)same(s,"the start menu");std::string m=fmt("entry %d of the menu",i+1);press(1,130);if(!locked()&&worldOn())break;same(s,m);for(u32 k:{128u,16u,1u,128u,1u}){press(k,70);if(worldOn()&&!locked())break;same(s,m+fmt(", further in (%u)",k));}if(i==4)for(int q=0;q<4;q++)press(2,40);}
  home();fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"worst\":%.1f}\n",g,n,FR,s.worst);fflush(LOG);}
// a short stay: does it draw, how long does the first picture take, how much memory is in use afterwards
static void stay(int g,int n){FR=0;Seam s;for(int i=0;i<8;i++)seam(s,0);double first=s.worst;s.worst=0;for(int i=0;i<30;i++)seam(s,0);if(s.L<6&&s.O>45)note("late","s","our picture is dark, the original is not");fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"first\":%.0f,\"worst\":%.1f,\"mb\":%.0f}\n",g,n,FR,first,s.worst,memory_());fflush(LOG);}
// a long stretch of senseless play: walks, talks, opens menus, turns back in doors. Nothing may crash, stay dark or sit on the wrong square
static void monkey(int g,int n,int frames,int seed){FR=0;srand(seed);Seam s;std::set<int> been;u32 k=0;int hold=0;for(int i=0;i<frames;i++){if(hold--<=0){int r=rand()%100;k=r<62?KEY[rand()%4]|(rand()%3?0:2):r<78?1:r<88?2:r<91?8:0;hold=r<62?8+rand()%50:3+rand()%6;}seam(s,k);been.insert(area());}
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"been\":%d,\"worst\":%.1f,\"mb\":%.0f}\n",g,n,FR,(int)been.size(),s.worst,memory_());fflush(LOG);}
// ---- what appears, vanishes or changes in the middle of the picture ----
// Two moments of the walk are compared through the world itself: a dot that is seen now, and through whose place one could look further away a moment ago, was not there then.
struct PopView{const char* name;int w,h;float l,t,r,b;struct Shot{bool ok=false;std::vector<u8> pic;float vp[16];int ox=0,oy=0;std::vector<float> P,Z;std::vector<u8> Q;std::map<u32,InspSpr> who;}s[2];};
static PopView PV[2]={{"closed",233,339,12,30,221,183},{"open",317,223,7,7,310,140}};
static struct{int ox=0,oy=0,area=-1;int samples=0;double lost=0;long dots=0,pop=0,art=0,shade=0,who=0;int late=0,lateAt=0;std::vector<float> t;}PS;
static struct{std::vector<std::pair<float,int>> t;int area=-1,since=999,fresh=0;double next=0;}PT;   // fresh: pictures since a door or a loaded game, where the screen is dark
static bool NOTREES=false;static bool smallTree(u32 key){u32 H=R4(R4(0x083526A8+4*(key>>16&255))+4*(key>>8&255)),e=R4(H+4),t=e?R4(e+4):0;for(int i=0,m=e?R1(e):0;i<m;i++)if(R1(t+24*i)==(key&255))return R1(t+24*i+1)==95||R1(t+24*i+1)==96;return false;}
static void popClear(){PT.area=-1;PT.fresh=0;PT.since=999;for(auto&v:PV)v.s[0].ok=v.s[1].ok=false;PS.area=-1;}
static const char* POPK[]={"tile art","a model","water","a tree or bush","?","a house front","?","the ground","grass","rock"};
static void popCompare(PopView&v,PopView::Shot&a,PopView::Shot&b,bool gone){   // what b shows and a had not
  struct C{int n=0,pop=0,art=0,sh=0,k=0;float x=0,y=0;};static std::map<std::pair<int,int>,C> cells;cells.clear();const int w=v.w,h=v.h;const float*m=a.vp;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){int i=y*w+x;const float*p=&b.P[i*4];if(p[3]<.5f)continue;float X=p[0]+b.ox-a.ox,Y=p[1],Z=p[2]+b.oy-a.oy,cw=m[3]*X+m[7]*Y+m[11]*Z+m[15];if(cw<=0)continue;
      float u=((m[0]*X+m[4]*Y+m[8]*Z+m[12])/cw*.5f+.5f)*w,q=((m[1]*X+m[5]*Y+m[9]*Z+m[13])/cw*.5f+.5f)*h;int U=(int)u,V=(int)q;if(U<4||V<4||U>=w-4||V>=h-4)continue;
      float near=1e9;int art=1<<20;bool sh=false,cmp=false;for(int e=-1;e<=1;e++)for(int d=-1;d<=1;d++){int j=(V+e)*w+U+d;near=std::min(near,a.Z[j]);if(std::fabs(a.Z[j]-cw)<.25f&&(int)a.P[j*4+3]==(int)p[3]){cmp=true;int s=0;for(int c=0;c<3;c++)s+=std::abs(a.Q[j*4+c]-b.Q[i*4+c]);art=std::min(art,s);sh|=std::abs(a.Q[j*4+3]-b.Q[i*4+3])<120;}}
      C&c=cells[{(int)std::floor(p[0])+b.ox,(int)std::floor(p[2]-.02f)+b.oy}];c.n++;c.x+=x;c.y+=y;int k=(int)(p[3]-.5f);if(near>cw+.45f){c.pop++;c.k=k;}else if(cmp){if(art>150&&k!=2)c.art++;if(!sh)c.sh++;}}
  int np=0,na=0,ns=0;std::map<int,int> kinds;float bx=0,by=0;int bn=0;std::pair<int,int> at{0,0};for(auto&q:cells){C&c=q.second;PS.dots+=c.n;if(c.n<8)continue;if(c.pop>=8&&c.pop>c.n*.35f){np++;kinds[c.k]+=c.pop;PS.pop+=c.pop;if(c.pop>bn){bn=c.pop;bx=c.x/c.n;by=c.y/c.n;at=q.first;}}else if(c.art>=8&&c.art>c.n*.5f){na++;PS.art+=c.art;}else if(c.sh>=8&&c.sh>c.n*.6f){ns++;PS.shade+=c.sh;}}
  std::string g=fmt("%d,%d",(at.first)>>3,(at.second)>>3);
  if(np){int k=0,n=0;for(auto&q:kinds)if(q.second>n){n=q.second;k=q.first;}note(gone?"vanishes":"appears",fmt("%s-%d-%s",v.name,k,g.c_str()),fmt("%s phone: %s %s inside the picture on %d squares, %.0f%% from the left and %.0f%% from the top",v.name,k<10?POPK[k]:"?",gone?"vanishes":"appears",np,100*bx/w,100-100*by/h),bx/w,1-by/h);}
  if(na>5)note("repainted",fmt("%s",v.name),fmt("%s phone: %d squares change their drawing",v.name,na));
  if(ns>5)note("shadow",fmt("%s",v.name),fmt("%s phone: the shadow of the scenery changes on %d squares",v.name,ns));}
static void popLook(){float li=engineLight();if(!worldOn()||locked()||li<.97f){popClear();return;}int ar=area();
  for(int i=0;i<2;i++){PopView&v=PV[i];std::swap(v.s[0],v.s[1]);PopView::Shot&b=v.s[1],&a=v.s[0];EngineView e{v.w,v.h,v.l,v.t,v.r,v.b,1};int L0=engineLate();double t0=ms();EngineInfo inf=engineRender(TF,e,TOD,1,false);glFinish();t0=ms()-t0;b.ok=false;if(!i&&a.ok){PS.t.push_back(t0);if(engineLate()>L0){PS.late+=engineLate()-L0;if(t0>25&&!getenv("HD_LAZY"))note("late",fmt("%d",PS.ox),fmt("%d pieces of scenery were built at the last moment, %.0f ms",engineLate()-L0,t0),-1,-1,false);}}if(!inf.world)continue;
    if(!i){engineOrigin(PS.ox,PS.oy);PS.area=ar;PS.samples++;}
    b.pic.resize(v.w*v.h*4);glBindFramebuffer(GL_FRAMEBUFFER,TF);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,v.w,v.h,GL_BGRA,GL_UNSIGNED_BYTE,b.pic.data());if(!engineProbe(v.w,v.h,b.P,b.Q))continue;engineView(b.vp);b.ox=PS.ox;b.oy=PS.oy;int n=v.w*v.h;b.Z.resize(n);const float*m=b.vp;for(int j=0;j<n;j++){const float*p=&b.P[j*4];b.Z[j]=p[3]<.5f?1e9f:m[3]*p[0]+m[7]*p[1]+m[11]*p[2]+m[15];}
    b.who.clear();std::vector<InspSpr> s;engineInspect(v.w,v.h,s);for(auto&q:s)if(q.key&&(q.key&255)!=255){   /* 255 is the hero */auto it=b.who.find(q.key);if(it==b.who.end()||q.sy>it->second.sy)b.who[q.key]=q;}b.ok=true;if(!a.ok)continue;
    OWNPHOTO=[&](const std::string&n,float mx,float my){const int k=2,W=(v.w*2+8)*k,H=v.h*k;std::vector<u8> o((size_t)W*H*4,60);for(int y=0;y<H;y++)for(int x=0;x<v.w*k;x++)for(int t=0;t<2;t++)memcpy(&o[((size_t)y*W+x+t*(v.w+8)*k)*4],&(t?b:a).pic[((size_t)(y/k)*v.w+x/k)*4],4);int cx=(int)(mx*v.w*k),cy=(int)((1-my)*H);for(int t=0;t<2;t++)for(int i=-24;i<=24;i++)for(int s=0;s<4;s++){int x=cx+t*(v.w+8)*k+(s<2?i:s==2?-24:24),y=cy+(s<2?s?24:-24:i);if(x>=0&&y>=0&&x<W&&y<H){u8*d=&o[((size_t)y*W+x)*4];d[0]=40;d[1]=40;d[2]=255;}}bmp(OUT+"/"+n+".bmp",W,H,o.data());};
    popCompare(v,a,b,false);popCompare(v,b,a,true);
    for(int g=0;g<2;g++)for(auto&q:(g?a:b).who){auto&c=q.second;if((g?b:a).who.count(q.first)||c.sx<.05f||c.sx>.95f||c.sy<.05f||c.sy>.97f||(NOTREES&&smallTree(q.first)))continue;PS.who++;note(g?"who-vanishes":"who-appears",fmt("%s-%x",v.name,q.first),fmt("%s phone: a character (%d.%d number %d) %s %.0f%% from the left, %.0f%% from the top",v.name,q.first>>16&255,q.first>>8&255,q.first&255,g?"vanishes":"appears",100*c.sx,100*c.sy),c.sx,c.sy);}OWNPHOTO=nullptr;}}
// "pace": the same walks at the real speed of sixty pictures a second, and how long each picture took: a stutter is one that takes much longer than the rest
static bool PACE=false;
static void paceLook(){PopView&v=PV[0];EngineView e;e.w=v.w;e.h=v.h;e.scale=1;e.l=v.l;e.t=v.t;e.r=v.r;e.b=v.b;double t0=ms();engineRender(TF,e,TOD,1,false);glFinish();float d=ms()-t0;int a=area();PT.since=a!=PT.area&&PT.area>=0?0:PT.since+1;PT.area=a;if(++PT.fresh<20)d=std::min(d,4.f);PT.t.push_back({d,PT.since<45?1:0});PS.samples++;static int L=0;int l=engineLate();std::string why=engineWhy();if(PT.t.size()>60&&d>9&&getenv("HD_PROF"))printf("SLOW %s picture %d, %d after a border: %.1f ms, late %d: %s\n",areaName().c_str(),(int)PT.t.size(),PT.since,d,l-L,why.c_str());L=l;
  double n=ms();if(PT.next<n-100)PT.next=n;PT.next+=1000/60.;if(PT.next>n)usleep((useconds_t)((PT.next-n)*1000));}
static void paceDone(int g,int n){std::vector<float> all;float edge=0,worst=0;int slow=0;for(auto&q:PT.t)all.push_back(q.first);std::sort(all.begin(),all.end());float mid=all.size()?all[all.size()/2]:0;for(auto&q:PT.t){if(q.second)edge=std::max(edge,q.first);else worst=std::max(worst,q.first);slow+=q.first>mid*2+4;}
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"pace\",\"frames\":%d,\"usual\":%.1f,\"border\":%.1f,\"elsewhere\":%.1f,\"stutters\":%d}\n",g,n,(int)all.size(),mid,edge,worst,slow);PT.t.clear();PT.area=-1;PT.since=999;}
static void popArea(int g,int n,int frames){FR=0;PS.samples=0;PS.dots=PS.pop=PS.art=PS.shade=PS.who=0;PS.late=0;PS.t.clear();const u32 AREA=g<<8|n;int crossed=0,ways_=0;
  auto calm=[&]{u32 f=R4(SB)+0xEE0;for(int i=0xA0;i<0x100;i++)engineWrite(f+i,1,255);engineWrite(0x020386dc,1,1);};   // no trainer wants to fight, nothing jumps out of the grass
  auto frame=[&](u32 k){step(k);FR++;if(PACE)paceLook();else if(FR%8==0)popLook();};auto pos=[&]{u32 s=R4(SB);return S2(s+2)*nav.w+S2(s);};
  auto go=[&](int goal,int most){int home=area(),hold=0,last=-1;for(int f=0;f<most;f++){if(!worldOn()||area()!=home)return false;if(locked()){frame(f%12<3?(f/12%7==6?2:1):0);continue;}int p=pos();if(p==goal)return true;if(p<0||p>=nav.w*nav.h)return false;if(p!=last){last=p;hold=0;}else if(++hold>70)return false;auto np=npcs();auto D=distTo(goal,np);int k=-1,bd=1<<20;for(int d=0;d<4;d++){int x=p%nav.w,y=p/nav.w;if(!pass(x,y,d,np))continue;int t=(y+DY[d])*nav.w+x+DX[d];if(ledgeDir(nav.beh[t])>=0)t=(y+2*DY[d])*nav.w+x+2*DX[d];if(D[t]>=0&&D[t]<bd){bd=D[t];k=d;}}if(k<0)return false;frame(KEY[k]);}return false;};
  auto reach=[&](int from,int most){std::vector<int> F(nav.w*nav.h,-1);std::queue<int> q;q.push(from);F[from]=0;std::set<int> none;while(!q.empty()){int c=q.front();q.pop();if(F[c]>=most)continue;for(int d=0;d<4;d++){int x=c%nav.w,y=c/nav.w;if(!pass(x,y,d,none))continue;int t=(y+DY[d])*nav.w+x+DX[d];if(ledgeDir(nav.beh[t])>=0)t=(y+2*DY[d])*nav.w+x+2*DX[d];if(F[t]<0){F[t]=F[c]+1;q.push(t);}}}return F;};
  // a walk through the area itself: to the two farthest places
  calm();popClear();readNav();if(nav.w)for(int r=0;r<2;r++){int p=pos();if(p<0||p>=nav.w*nav.h)break;auto F=reach(p,90);int best=-1,bf=0;for(int i=0;i<(int)F.size();i++)if(F[i]>bf){bf=F[i];best=i;}if(best<0)break;go(best,frames);if(area()!=(int)AREA||!worldOn())break;}
  // over every border and a good piece into the next area
  u32 h=R4(R4(0x083526A8+4*g)+4*n),cn=R4(h+0xC);int nc=cn?(int)R4(cn):0;u32 cp=nc>0&&nc<9?R4(cn+4):0;static const int DOF[5]={0,3,2,1,0};
  for(int c=0;c<nc&&cp;c++){int dir=R1(cp+12*c),off=(int)R4(cp+12*c+4),g2=R1(cp+12*c+8),n2=R1(cp+12*c+9);if(dir<1||dir>4)continue;ways_++;int d=DOF[dir];if(!jump(g,n,-1,2,2))continue;readNav();if(!nav.w)continue;u32 l=R4(R4(R4(0x083526A8+4*g2)+4*n2));int w2=R4(l),h2=R4(l+4);u32 dat=R4(l+0xC);int best=-1,start=-1,bd=0;
    for(int i=0;i<(dir<3?nav.w:nav.h);i++){int x=dir<3?i:dir==3?0:nav.w-1,y=dir>2?i:dir==2?0:nav.h-1,x2=dir<3?i-off:dir==3?w2-1:0,y2=dir>2?i-off:dir==2?h2-1:0;if(x2<0||y2<0||x2>=w2||y2>=h2)continue;int e=y*nav.w+x;u32 far=R2(dat+2*(y2*w2+x2));if((nav.cell[e]>>10&3)||(far>>10&3)||ledgeDir(nav.beh[e])>=0)continue;std::set<int> none;auto D=distTo(e,none);int s=-1,sd=0;for(int j=0;j<(int)D.size();j++)if(D[j]>sd&&D[j]<=16&&ledgeDir(nav.beh[j])<0&&!nav.bad.count(j)){sd=D[j];s=j;}if(sd>bd){bd=sd;best=e;start=s;}if(bd>=16)break;}
    if(best<0||!jump(g,n,-1,start%nav.w,start/nav.w))continue;free_();calm();readNav();popClear();if(!go(best,900))continue;for(int k=0;k<60&&area()==(int)AREA;k++)frame(KEY[d]);if(area()==(int)AREA)continue;crossed++;for(int k=0;k<20;k++)frame(0);readNav();int p=pos();if(p<0||p>=nav.w*nav.h)continue;auto F=reach(p,18);int far=-1,fs=-1;for(int i=0;i<(int)F.size();i++)if(F[i]>0){int x=i%nav.w,y=i/nav.w,s=dir==1?y:dir==2?nav.h-1-y:dir==3?nav.w-1-x:x;if(s>fs){fs=s;far=i;}}if(far>=0)go(far,900);}
  if(PACE)paceDone(g,n);std::sort(PS.t.begin(),PS.t.end());fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"samples\":%d,\"ways\":%d,\"crossed\":%d,\"dots\":%ld,\"pop\":%ld,\"art\":%ld,\"shade\":%ld,\"who\":%ld,\"late\":%d,\"usual\":%.1f,\"worst\":%.1f}\n",g,n,FR,PS.samples,ways_,crossed,PS.dots,PS.pop,PS.art,PS.shade,PS.who,PS.late,PS.t.size()?PS.t[PS.t.size()/2]:0,PS.t.size()?PS.t.back():0);fflush(LOG);}
// "edge": every border of the area along its whole length, also over water and where nobody can walk. The hero is put on the last square here and on the first one over there, and the world must look the same from both.
static void edges(int g,int n){FR=0;PS.dots=PS.pop=PS.art=PS.shade=PS.who=0;PS.samples=0;int borders=0,spots=0,failed=0,bad=0;const int id=g<<8|n;auto hdr=[](int g,int n){return R4(R4(0x083526A8+4*g)+4*n);};
  struct Way{int dir,off,g,n;};auto waysOf=[&](int g,int n){std::vector<Way> v;u32 cn=R4(hdr(g,n)+0xC);int nc=cn?(int)R4(cn):0;u32 cp=nc>0&&nc<9?R4(cn+4):0;for(int c=0;c<nc&&cp;c++)v.push_back({(int)R1(cp+12*c),(int)R4(cp+12*c+4),(int)R1(cp+12*c+8),(int)R1(cp+12*c+9)});return v;};
  auto look=[&](int g,int n,int x,int y){if(!jump(g,n,-1,x,y))return false;for(int i=0;i<200;i++){if(worldOn()&&!locked()&&engineLight()>=.97f)break;step(i%16<3?(i/16%5==4?2:1):0);}for(int i=0;i<3;i++){step(0);engineRender(TF,EngineView{CW,CH,0,0,(float)CW,(float)CH,1},TOD,1,false);}FR++;int had=PS.samples;popLook();return PS.samples>had;};
  int w=0,h=0;{u32 l=R4(hdr(g,n));w=R4(l);h=R4(l+4);}for(auto&c:waysOf(g,n)){if(c.dir<1||c.dir>4)continue;bool back=false;for(auto&q:waysOf(c.g,c.n))back|=q.g==g&&q.n==n;if(back&&(c.g<<8|c.n)<id)continue;   // seen from the other side already
    borders++;u32 l=R4(hdr(c.g,c.n));int w2=R4(l),h2=R4(l+4),len=c.dir<3?w:h,len2=c.dir<3?w2:h2,a=std::max(0,c.off),b=std::min(len,c.off+len2)-1;const int gap=getenv("HD_STEP")?atoi(getenv("HD_STEP")):4;
    for(int i=a;i<=b;i=i<b&&i+gap>b?b:i+gap){int x=c.dir<3?i:c.dir==3?0:w-1,y=c.dir>2?i:c.dir==2?0:h-1,x2=c.dir<3?i-c.off:c.dir==3?w2-1:0,y2=c.dir>2?i-c.off:c.dir==2?h2-1:0;popClear();int f0=(int)count_.size();spots++;if(!look(g,n,x,y)||!look(c.g,c.n,x2,y2)){failed++;continue;}if((int)count_.size()>f0)bad++;}}
  popClear();fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"borders\":%d,\"spots\":%d,\"failed\":%d,\"dots\":%ld,\"pop\":%ld,\"art\":%ld,\"shade\":%ld}\n",g,n,FR,borders,spots,failed,PS.dots,PS.pop,PS.art,PS.shade);fflush(LOG);}
// Real fights, begun by the game itself, a wild one and one with a trainer: they must end, the walk must go on where the hero stood, on a square one can stand on and walk away from, and the hero may not turn when nobody turns them.
static void bout(int g,int n,int most){int tried=0,ended=0;double longest=0;
  auto draw=[&](u32 k){step(k);FR++;EngineView v{CW,CH,0,0,(float)CW,(float)CH,1};return sketch(TF,v);};
  // nobody walks through walls during a fight either (nav is read before the fight: it is the same map)
  int inside=0;auto solid=[&](const char*kind){if(engineRtPhase()!=1&&engineRtPhase()!=2){inside=0;return;}float x,z;int d;bool s;engineRtHero(x,z,d,s);int cx=(int)std::floor(x),cy=(int)std::floor(z-.1f);float u=x-cx,v=z-.1f-cy;bool in=cx>=0&&cy>=0&&cx<nav.w&&cy<nav.h&&u>.15f&&u<.85f&&v>.15f&&v<.85f&&(nav.cell[cy*nav.w+cx]>>10&3)&&ledgeDir(nav.beh[cy*nav.w+cx])<0;inside=in?inside+1:0;if(inside==4)note("inside",kind,fmt("%s: the hero stands in a wall at %.1f,%.1f during the fight",kind,x,z));};
  // the picture itself must look the way the hero does: it has to be one the game's own standing, walking or running animation uses for that way (the direction alone can be right while every other step shows another side)
  auto facing=[&](int d){int p=engineRtPic();u32 an=R4(R4(0x0839FDB0+4*R1(0x02036E38+0x24*R1(0x02037078+5)+5))+0x18);for(int s:{0,4,20}){u32 a=R4(an+4*(s+d));for(int j=0;j<4;j++){int v=(short)R2(a+4*j);if(v<0)break;if(v==p)return true;}}return false;};
  auto fight=[&](const char*kind){int f=0;bool ghost=false;for(;f<900&&engineRtPhase()<0&&!ghost;f++){draw(f%14<3?(f/14%2?2:1):0);ghost=!worldOn()&&f>200&&(R4(0x02022B4C)&0x8000);}if(ghost)return;   // a ghost nobody can see through stays on the game's own screen
    if(engineRtPhase()<0){note("nofight",kind,std::string(kind)+": no real-time fight began");for(int i=0;i<3000&&!worldOn();i++)step(i%14<3?1:0);return;}tried++;readNav();
    float x,z;int d;bool stay=true;unsigned r=g*31+n;auto rnd=[&]{r=r*1103515245+12345;return ((r>>16)&1023)/1023.f-.5f;};for(int i=0;i<600&&engineRtPhase()==0;i++)draw(0);
    // a thumb on the stick, never quite still, on every slant; and letting go in between
    // then the ways a real thumb goes: from side to side past the middle of the stick (one turn each way, never one through the front), and at rest beside the middle, where the smallest movement points somewhere else
    engineRealtime(true,false);int wrong=0,away=0,off=0,lastTurn=-99,quick=0,side=-1;float wx=0,wy=0;auto pad=[&](float x,float y){float l=std::sqrt(x*x+y*y);if(l>1){x/=l;y/=l;}if(l<.16f)x=y=0;RtInput in{};in.mx=x;in.my=y;engineRtInput(in);};
    for(int i=0;i<900&&engineRtPhase()==1;i++){int q=i/90;bool rest=i<360&&i%90>=60;
      if(i<360)pad(rest?0:(q&1?-.7f:.7f)+rnd()*.16f,rest?0:(q&2?-.7f:.7f)+rnd()*.16f);
      else if(i<660){int k=(i-360)%50,w=(i-360)/50;float u=std::min(1.f,k/7.f),side=w&1?-1.f:1.f;pad(side*(2*u-1)*.85f,(w&2?-1:1)*.42f*std::sin(u*3.14159f)+rnd()*.10f);}
      else{wx+=(rnd()*.9f-wx)*.18f;wy+=(rnd()*.9f-wy)*.18f;pad(.17f+wx,.12f+wy);}
      draw(0);solid(kind);engineRtHero(x,z,d,stay);if(!facing(d))wrong++;
      // whatever the thumb does they look at the other creature: never for long at a side it is not on, and never two turns in a moment
      float ex,ez;if(engineRtFoe(ex,ez)){ex-=x;ez-=z;float to=d==0?ez:d==1?-ez:d==2?-ex:ex,by=std::fabs(d<2?ex:ez);bool close=std::fabs(ex)+std::fabs(ez)<.6f;off=!close&&to<by/1.8f?off+1:0;if(off==16)away++;}if(side>=0&&d!=side){if(i-lastTurn<10)quick++;lastTurn=i;}side=d;}engineRtInput(RtInput{});
    if(getenv("HD_RTDBG"))fprintf(stderr,"%s: looked away %d times, quick turns %d\n",kind,away,quick);
    if(wrong)note("wrongside",kind,fmt("%s: in %d frames the picture of the hero shows another side than the one they look to",kind,wrong));
    if(away)note("away",kind,fmt("%s: the hero looked away from the other creature %d times",kind,away));
    if(quick>1)note("spins",kind,fmt("%s: %d times the hero turned twice within a moment",kind,quick));engineRealtime(true,true);
    int t=0;for(;t<most&&(engineRtPhase()==1||engineRtPhase()==0||engineRtPhase()==7);t++){draw(0);solid(kind);}int ph=engineRtPhase();if(t>=most){note("endless",kind,fmt("%s: still fighting after %d s",kind,most/60));engineRtStop();return;}
    // the player walks on while the last words are shown
    engineRealtime(true,false);float X=0,Z=0;int w=0,last=ph;for(;w<1500&&engineRtPhase()>=0;w++){if(engineRtPhase()==2){RtInput in{};static const int push=getenv("HD_PUSH")?atoi(getenv("HD_PUSH")):0;in.mx=push?(push&1?-1.f:1.f):w%120<50?.8f:0;in.my=push?(push&2?-1.f:1.f):w%200<60?.6f:0;in.go=w%60<4;engineRtInput(in);}else engineRtInput(RtInput{});if(engineRtPhase()==4&&last!=4){engineRtHero(X,Z,d,stay);}last=engineRtPhase();draw(0);solid(kind);}engineRealtime(true,true);
    if(engineRtPhase()>=0||w>=1500){note("stuck",kind,fmt("%s: the fight is over but the walk does not begin again, phase %d after %d s",kind,engineRtPhase(),w/60));engineRtStop();return;}longest=std::max(longest,w/60.);
    if(!worldOn())draw(0);u32 s=R4(SB);int px=S2(s),py=S2(s+2);if(area()!=(g<<8|n))return;   // lost: carried to another place
    readNav();int c=nav.cell[py*nav.w+px];if(stay&&X>0&&std::hypot(px+.5f-X,py+.88f-Z)>1.5f)note("back",kind,fmt("%s: stood at %.1f,%.1f, the walk goes on at %d,%d",kind,X,Z,px,py));if(c>>10&3)note("wall",kind,fmt("%s: the walk goes on inside a wall at %d,%d",kind,px,py));
    EngineInfo e=draw(0);if(worldOn()&&engineRtPhase()<0&&(std::fabs(e.camX-(px*16-112))>1||std::fabs(e.camY-(py*16-72))>1))note("camera",kind,fmt("%s: the picture is at %.0f,%.0f, the hero at %d,%d",kind,e.camX,e.camY,px,py));
    for(int i=0;i<600&&(!worldOn()||locked())&&engineRtPhase()<0;i++)draw(i%14<3?1:0);if(engineRtPhase()>=0||!worldOn()){ended++;return;}   // the next one already wants to fight
    // someone else may have seen the hero in this very moment and want to talk or fight: listen to them, then try again
    int go=0,heard=0;for(int again=0;again<3&&!go;again++){for(int k=0;k<4&&!go;k++){for(int i=0;i<40&&!go;i++){draw(KEY[k]);s=R4(SB);go=S2(s)!=px||S2(s+2)!=py||area()!=(g<<8|n)||engineRtPhase()>=0||!worldOn();}}if(go||!locked())break;heard++;for(int i=0;i<900&&locked()&&worldOn()&&engineRtPhase()<0;i++)draw(i%14<3?1:0);go=engineRtPhase()>=0||!worldOn();}
    if(heard&&getenv("HD_RTDBG"))printf("%s at %d,%d: someone else spoke first, %d times; then %s\n",kind,px,py,heard,!go?"still held":engineRtPhase()>=0||!worldOn()?"their fight began":"the walk went on");if(!go)note("held",kind,fmt("%s: cannot walk away from %d,%d",kind,px,py));ended++;};
  // the trainers of the area keep out of the wild fight
  auto calm=[&]{u32 f=R4(SB)+0xEE0;for(int i=0xA0;i<0x100;i++)engineWrite(f+i,1,255);};
  engineRealtime(true,true);engineTestMon("6,60,1000,150,53,17,163,89");free_();calm();readNav();
  std::vector<int> G;for(int i=0;i<nav.w*nav.h;i++){int c=nav.cell[i];if((attrOf(c&1023)>>24&7)==1&&!(c>>10&3)&&ledgeDir(nav.beh[i])<0&&!nav.bad.count(i)){int x=i%nav.w,y=i/nav.w,room=0;for(int d=0;d<4;d++)room+=pass(x,y,d,{});if(room)G.push_back(i);}}   // not a spot walled in on all sides
  if(G.size()){int at=G[(G.size()*(getenv("HD_SEED")?atoi(getenv("HD_SEED")):5)/11)%G.size()];if(jump(g,n,-1,at%nav.w,at/nav.w)){free_();calm();for(int k=0;k<30;k++)draw(0);if(worldOn()&&!locked()&&engineRtPhase()<0&&engineCall(0x08082EC0))fight("wild");}}
  // somebody who wants to fight (boulders carry the same mark, so what they say must begin with a challenge)
  engineState(getenv("HD_START")?getenv("HD_START"):"build/after.state",false);step(0,20);if(enter(g,n)){free_();engineTestMon("6,60,1000,150,53,17,163,89");readNav();u32 ev=R4(HDR+4),T=ev?R4(ev+4):0;for(int i=0,m=ev?R1(ev):0;i<m;i++){u32 o=T+24*i;u32 sc=R4(o+16);if(!R2(o+12)||R1(o+2)==255||sc>>25!=4||R1(sc)!=0x5C)continue;int x=S2(o+4),y=S2(o+6),to=-1,face=0;for(int k=1;k<2;k++)for(int d=0;d<4;d++){int X=x+DX[d]*k,Y=y+DY[d]*k;if(X<0||Y<0||X>=nav.w||Y>=nav.h)continue;int j=Y*nav.w+X;if(!(nav.cell[j]>>10&3)&&!nav.bad.count(j)&&ledgeDir(nav.beh[j])<0&&(nav.beh[j]<0x10||nav.beh[j]>0x1b)){int room=0;for(int e=0;e<4;e++)room+=pass(X,Y,e,{y*nav.w+x});if(room){to=j;face=d;break;}}}
      if(to<0||!jump(g,n,-1,to%nav.w,to/nav.w))continue;for(int k=0;k<30;k++)draw(0);if(engineRtPhase()<0&&worldOn()&&!locked()){static const int BACK[4]={1,0,3,2};for(int k=0;k<14;k++)draw(KEY[BACK[face]]);for(int k=0;k<20;k++)draw(0);for(int k=0;k<40&&!locked();k++)draw(k%14<3?1:0);if(!locked()&&worldOn()&&engineRtPhase()<0)continue;}fight("trainer");break;}}
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"fights\":%d,\"ended\":%d,\"longest\":%.1f}\n",g,n,FR,tried,ended,longest);fflush(LOG);}
// Every trainer of an area who wants to fight, one after the other: how much room the two have once the fight stands, and a picture of it. HD_LEADER=1..8 gives everybody the ground of one leader.
static void arenas(int g,int n,const char*start){auto count=[&]{u32 ev=R4(HDR+4);return ev?(int)R1(ev):0;};const int all=count();
  for(int i=0;i<all;i++){engineState(start,false);step(0,10);if(!enter(g,n))continue;free_();engineTestMon("6,60,1000,150,53,17,163,89");engineRealtime(true,true);readNav();u32 ev=R4(HDR+4),T=R4(ev+4),o=T+24*i,sc=R4(o+16);if(R1(o+2)==255||sc>>25!=4||(!R2(o+12)&&R1(sc)==0x5C))continue;if(R1(sc)!=0x5C){/* leaders tell the game something first */bool led=false;for(int k=0;k<220&&!led;k++){sc++;const int t=R1(sc+2)|R1(sc+3)<<8;if(R1(sc)==0x5C&&R1(sc+1)<10&&t>0&&t<743){const int c=R1(0x0823EAC8+0x28*t+1);led=c==84||c==87||c==90;}}if(!led)continue;}
    const int x=S2(o+4),y=S2(o+6);int to=-1,face=0;for(int k=0;k<8&&to<0;k++){const int d=k<4?3:k-4,r=1+k%2*(k<4);if(k==2||k==3)continue;/* in front of them first */const int X=x+(k<4?0:DX[d]),Y=y+(k<4?r:DY[d]);if(X<0||Y<0||X>=nav.w||Y>=nav.h)continue;const int j=Y*nav.w+X;if((nav.cell[j]>>10&3)||nav.bad.count(j)||ledgeDir(nav.beh[j])>=0||(nav.beh[j]>=0x10&&nav.beh[j]<=0x1b))continue;to=j;face=k<4?3:d;}
    const char*say_="";float room=0,seen=0;char who[64]="";char nm[64]="";const int id=R1(sc+2)|R1(sc+3)<<8;
    if(to<0||!jump(g,n,-1,to%nav.w,to/nav.w))say_="nobody can stand beside them";else{auto draw=[&](u32 k){step(k);FR++;EngineView v{CW,CH,0,0,(float)CW,(float)CH,1};sketch(TF,v);};for(int k=0;k<20;k++)draw(0);static const int BACK[4]={1,0,3,2};if(engineRtPhase()<0&&worldOn()&&!locked()){for(int k=0;k<14;k++)draw(KEY[BACK[face]]);for(int k=0;k<14;k++)draw(0);}
      int f=0;bool away=false;for(;f<1100&&engineRtPhase()<0&&!away;f++){draw(f%14<3?1:0);away=!worldOn()&&f>300&&R4(0x02022B4C);}
      if(engineRtPhase()<0)say_=away?"the original fight":"no fight began";else{for(int k=0;k<900&&engineRtPhase()==0;k++)draw(0);for(int k=0;k<20;k++)draw(0);step(0);EngineView v{BW,BH,0,0,(float)BW,(float)BH,1};engineRender(BF_,v,TOD,1,false);if(engineRtRoom(room,seen,who,64)){std::vector<u8> a((size_t)BW*BH*4);glBindFramebuffer(GL_FRAMEBUFFER,BF_);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,BW,BH,GL_BGRA,GL_UNSIGNED_BYTE,a.data());snprintf(nm,64,"f_%d_%d_%d.bmp",g,n,i);bmp(OUT+"/"+nm,BW,BH,a.data());}else say_="stopped";}}
    fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"room\",\"person\":%d,\"trainer\":%d,\"x\":%d,\"y\":%d,\"who\":\"%s\",\"room\":%.1f,\"seen\":%.2f,\"text\":\"%s\",\"pic\":\"%s\"}\n",g,n,i,id,x,y,who,room,seen,say_,nm);fflush(LOG);engineRtStop();}
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\"}\n",g,n);fflush(LOG);}
// The creatures that can be seen: they live only where the game itself lets them appear, every fight begins there too, whoever is touched is the one that fights, and the companion never stands in a wall.
static void wildLife(int g,int n,int most){if(getenv("HD_NIGHT"))engineTestNight(true,false);srand(g*131+n+(getenv("HD_SEED")?atoi(getenv("HD_SEED"))*7919:0));int wrong=0;int met=0,outs=0,came=0,mixed=0;std::set<int> kinds;u32 L[3]={0,0,0};for(u32 a=0x083C9CB8;R1(a)!=0xff;a+=20)if((int)R1(a)==g&&(int)R1(a+1)==n){L[1]=R4(a+4);L[2]=R4(a+8);}
  auto go=[&](u32 k){step(k);if(++FR%5==0){EngineView v{CW,CH,0,0,(float)CW,(float)CH,1};sketch(TF,v);}};auto under=[&](int x,int y){return x<0||y<0||x>=nav.w||y>=nav.h?0:(int)(attrOf(nav.cell[y*nav.w+x]&1023)>>24&7);};
  auto town=[]{const int type=R1(0x02036DFC+0x17);return type==1||type==2;};   // his wish: nobody lives in the towns themselves, their ponds stay empty
  for(int kind=1;kind<3;kind++){if(!L[kind])continue;engineState(getenv("HD_START")?getenv("HD_START"):"build/after.state",false);step(0,20);engineRealtime(true,true);engineWild(true,true);if(!enter(g,n))return;free_();engineTestMon("6,60,1000,150,53,17,163,89");readNav();
    // the middle of the largest meadow, and three other spots
    std::vector<std::pair<int,int>> G;for(int i=0;i<nav.w*nav.h;i++){int x=i%nav.w,y=i/nav.w,m=0,ways=0;if(under(x,y)!=kind||(nav.cell[i]>>10&3)||nav.bad.count(i)||ledgeDir(nav.beh[i])>=0||(kind==1&&nav.beh[i]>=0x10&&nav.beh[i]<=0x1b))continue;for(int b=-4;b<5;b++)for(int a=-5;a<6;a++)m+=under(x+a,y+b)==kind&&!(nav.cell[(y+b)*nav.w+x+a]>>10&3);for(int d=0;d<4;d++)ways+=under(x+DX[d],y+DY[d])==kind;if(ways)G.push_back({-m,i});}
    if(G.empty())continue;std::sort(G.begin(),G.end());
    for(int spot=0;spot<3;spot++){int at=G[spot*(G.size()-1)/3].second,seen=0,hold=0;u32 k=0;unsigned r=g*31+n*7+spot;auto rnd=[&]{r=r*1103515245+12345;return (int)(r>>16&0x7fff);};if(engineRtPhase()>=0)engineRtStop();/* the way home of the fight before is not a new one */if(!jump(g,n,-1,at%nav.w,at/nav.w))continue;engineWrite(0x020386dc,1,0);u32 f=R4(SB)+0xEE0;for(int i=0xA0;i<0x100;i++)engineWrite(f+i,1,255);engineTestMon("6,60,1000,150,53,17,163,89");
      bool begun=false,was=false;int F=0,lx=0,ly=0,c[4]={0,0,0,0},cb[4];for(;F<most&&!begun;F++){if(!worldOn()){break;}if(locked()){go(F%14<3?1:0);continue;}if(hold--<=0){k=rnd()%5?KEY[rnd()&3]:0;hold=16+rnd()%48;}u32 h=F>most/4?engineTestHunt():0;std::copy(c,c+4,cb);u32 s=R4(SB);lx=S2(s);ly=S2(s+2);go(h?h:k);engineWildCount(c);seen=std::max(seen,c[0]);std::string bad=engineWildFault();wrong=bad.empty()?0:wrong+1;if(wrong==4){/* longer than the eye forgives; the squares of a new area arrive a frame after its name, and it may hop down from a rock */if(getenv("HD_RTDBG"))printf("%d %s | %s\n",FR,bad.c_str(),engineWildLine().c_str());note("rules",bad.substr(0,24),bad);}begun=engineRtPhase()>=0||!worldOn();was=cb[1];if(area()!=(g<<8|n))break;}
      if(seen)came++;else if(F>=most&&c[3]&&!town()&&under(S2(R4(SB)),S2(R4(SB)+2))==(R1(AV)&8?2:1))note("nobody",kind==1?"land":"water",fmt("no creature came out in %d s near %d,%d",most/60,at%nav.w,at/nav.w));if(!begun)continue;
      met++;if(R4(0x02022B4C)&8){engineRtStop();continue;}/* a trainer who saw the hero */if(getenv("HD_RTDBG"))printf("begun: spot %d F %d was %d now %d phase %d world %d cb2 %x flags %x |%s\n",spot,F,cb[1],c[1],engineRtPhase(),worldOn(),R4(0x030030F4),R4(0x02022B4C),engineWildLine().c_str());if(!was&&c[3])note("unseen",kind==1?"land":"water",fmt("a fight began at %d,%d though no creature was touched",lx,ly));u32 s=R4(SB);int x=S2(s),y=S2(s+2);if(area()==(g<<8|n)&&under(x,y)!=(R1(AV)&8?2:1))note("outside",kind==1?"land":"water",fmt("a fight began at %d,%d, where the game has no encounters",x,y));
      if(engineRtPhase()<0)continue;int t=0;for(;t<4000&&engineRtPhase()>=0;t++)go(0);if(t>=4000){note("endless","wild","the fight does not end");engineRtStop();continue;}for(int i=0;i<900&&(!worldOn()||locked());i++)go(i%14<3?1:0);
      static const bool lost=getenv("HD_LOST");if(lost)for(int i=0;i<30;i++)go(0);const int hx=S2(R4(SB)),hy=S2(R4(SB)+2);/* one step, then stand: enough for the companion to come out again */for(int i=0;i<150&&worldOn();i++){go(lost?(i<12?KEY[spot&3]:0):i<90?KEY[i/45+(spot&1)*2]:0);std::string bad=engineWildFault();wrong=bad.empty()?0:wrong+1;if(wrong==4){/* longer than the eye forgives; the squares of a new area arrive a frame after its name, and it may hop down from a rock */if(getenv("HD_RTDBG"))printf("%d %s | %s\n",FR,bad.c_str(),engineWildLine().c_str());note("rules",bad.substr(0,24),bad);}}engineWildCount(c);if(worldOn()&&!locked()&&engineRtPhase()<0&&!c[2]&&!(lost&&hx==S2(R4(SB))&&hy==S2(R4(SB)+2))){if(getenv("HD_RTDBG"))printf("%d alone, began %d,%d now %d,%d%s\n",FR,x,y,S2(R4(SB)),S2(R4(SB)+2),engineWildLine().c_str());note("alone","mate",fmt("the companion does not walk along after the fight at %d,%d",x,y));}outs++;}}
  engineWild(false,false);fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"meadows\":%d,\"fights\":%d,\"ended\":%d}\n",g,n,FR,came,met,outs);fflush(LOG);(void)mixed;}
static void where(const char*what){u32 s=R4(SB);printf("%s: %s at %d,%d\n",what,areaName().c_str(),S2(s),S2(s+2));}
// "spot": exactly what the closed (or open) phone shows on one square and after every step from there. HD_SPOT="x,y,UUDL": to lay beside a picture he sends
static void spot(int g,int n){int x=0,y=0;char k[64]="";sscanf(getenv("HD_SPOT")?getenv("HD_SPOT"):"5,5","%d,%d,%63s",&x,&y,k);if(!jump(g,n,-1,x,y)){puts("could not go there");return;}free_();bool open=getenv("HD_OPEN");const int W=open?1902:1383,H=open?1338:2034;EngineView v=open?EngineView{W,H,42,42,1860,840,2}:EngineView{W,H,72,180,1311,1098,3};GLuint t,f;target(t,f,W,H);std::vector<u8> a((size_t)W*H*4);
  for(int i=0;i<=(int)strlen(k);i++){if(i){const char*q=strchr("RLUD",k[i-1]);for(int j=0;j<16;j++){step(q?KEY[q-"RLUD"]:0);engineRender(TF,EngineView{CW,CH,0,0,(float)CW,(float)CH,1},TOD,1,false);}}for(int j=0;j<40;j++){step(0);engineRender(f,v,TOD,1,false);}glBindFramebuffer(GL_FRAMEBUFFER,f);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,W,H,GL_BGRA,GL_UNSIGNED_BYTE,a.data());bmp(OUT+"/spot_"+std::to_string(i)+".bmp",W,H,a.data());u32 b=R4(SB);printf("spot %d: %s %d,%d\n",i,areaName().c_str(),S2(b),S2(b+2));if(!i&&getenv("HD_KEEP"))engineState(getenv("HD_KEEP"),true);}   // HD_KEEP: stores the game there, for the simulator
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":1}\n",g,n);fflush(LOG);}
// "cut": the small trees that stand near a border and are seen from the other side as well. The hero cuts one down (by the game's own hand), walks back over the border and away: it may not come back while one can see the place.
static bool treeSeen(u32 key,float&sx,float&sy,int&which){for(int i=0;i<2;i++){PopView&v=PV[i];engineRender(TF,EngineView{v.w,v.h,v.l,v.t,v.r,v.b,1},TOD,1,false);std::vector<InspSpr> o;engineInspect(v.w,v.h,o);for(auto&q:o)if(q.key==key&&q.sx>.02f&&q.sx<.98f&&q.sy>.02f&&q.sy<.98f){sx=q.sx;sy=q.sy;which=i;return true;}}return false;}
static bool walkTo(int goal,int most,const std::function<void(u32)>& frame){int home=area(),hold=0,last=-1;for(int f=0;f<most;f++){if(!worldOn()||area()!=home)return false;if(locked()){frame(f%12<3?(f/12%7==6?2:1):0);continue;}u32 s=R4(SB);int p=S2(s+2)*nav.w+S2(s);if(p==goal)return true;if(p<0||p>=nav.w*nav.h)return false;if(p!=last){last=p;hold=0;}else if(++hold>70)return false;auto np=npcs();auto D=distTo(goal,np);int k=-1,bd=1<<20;for(int d=0;d<4;d++){int x=p%nav.w,y=p/nav.w;if(!pass(x,y,d,np))continue;int t=(y+DY[d])*nav.w+x+DX[d];if(ledgeDir(nav.beh[t])>=0)t=(y+2*DY[d])*nav.w+x+2*DX[d];if(D[t]>=0&&D[t]<bd){bd=D[t];k=d;}}if(k<0)return false;frame(KEY[k]);}return false;}
static void cuts(int g,int n){FR=0;int trees=0,missed=0;auto hdr=[](int g,int n){return R4(R4(0x083526A8+4*g)+4*n);};std::vector<std::array<int,4>> C;u32 ev=R4(hdr(g,n)+4),T=ev?R4(ev+4):0;for(int i=0,m=ev?R1(ev):0;i<m;i++){u32 o=T+24*i;if(R1(o+2)==255&&(R1(o+1)==95||R1(o+1)==96))C.push_back({(int)R1(o),(int)R1(o+8),(int)R1(o+12),(int)R1(o+14)});}
  for(auto&c:C){trees++;const int g2=c[3],n2=c[2],id=c[1];const u32 key=1u<<24|(u32)g2<<16|(u32)n2<<8|(u32)id;int tx=0,ty=0;{u32 e=R4(hdr(g2,n2)+4),t=R4(e+4);for(int i=0;i<R1(e);i++)if(R1(t+24*i)==id){tx=S2(t+24*i+4);ty=S2(t+24*i+6);}}
    int dir=0,off=0;{u32 cn=R4(hdr(g2,n2)+0xC);for(int i=0;i<(int)R4(cn);i++){u32 q=R4(cn+4)+12*i;if(R1(q+8)==g&&R1(q+9)==n){dir=R1(q);off=(int)R4(q+4);}}}if(!dir||!jump(g2,n2,-1,2,2)){missed++;continue;}readNav();const int W=nav.w,H=nav.h;u32 l=R4(hdr(g,n));int w2=R4(l),h2=R4(l+4);u32 dat=R4(l+0xC);
    int edge=-1,bd=1<<30;for(int i=0;i<(dir<3?W:H);i++){int x=dir<3?i:dir==3?0:W-1,y=dir>2?i:dir==2?0:H-1,x2=dir<3?i-off:dir==3?w2-1:0,y2=dir>2?i-off:dir==2?h2-1:0;if(x2<0||y2<0||x2>=w2||y2>=h2||(nav.cell[y*W+x]>>10&3)||(R2(dat+2*(y2*w2+x2))>>10&3))continue;int d=std::abs(x-tx)+std::abs(y-ty);if(d<bd){bd=d;edge=y*W+x;}}
    std::set<int> none;auto D=distTo(edge,none);int from=-1;bd=1<<30;for(int i=0;i<W*H;i++)if(D[i]>=1&&D[i]<=14&&!nav.bad.count(i)){int d=std::abs(i%W-tx)+std::abs(i/W-ty);if(d>0&&d<bd&&i%W>0&&i/W>0&&i%W<W-1&&i/W<H-1){bd=d;from=i;}}
    auto quiet=[&]{free_();u32 f=R4(SB)+0xEE0;for(int i=0xA0;i<0x100;i++)engineWrite(f+i,1,255);engineWrite(0x020386dc,1,1);};static const int DIR[5]={0,3,2,1,0},AND[5]={0,2,1,4,3};
    // over the border towards the standing tree: it must neither come nor go in the middle of the picture
    int blink=0,crossed=0;if(edge>=0){int x=edge%W,y=edge/W,x2=dir<3?x-off:dir==3?w2-1:0,y2=dir>2?y-off:dir==2?h2-1:0;if(jump(g,n,-1,x2,y2)){readNav();std::set<int> no;auto E=distTo(y2*nav.w+x2,no);int st=-1,sd=0;for(int i=0;i<(int)E.size();i++)if(E[i]>sd&&E[i]<=14&&!nav.bad.count(i)){sd=E[i];st=i;}const int goal=y2*nav.w+x2;if(st>=0&&jump(g,n,-1,st%nav.w,st/nav.w)){quiet();for(int i=0;i<40;i++)step(0);
      bool was[2]={false,false},first=true;float px[2]={0,0},py[2]={0,0};auto look=[&](u32 k){step(k);FR++;if(FR%4)return;for(int i=0;i<2;i++){PopView&v=PV[i];engineRender(TF,EngineView{v.w,v.h,v.l,v.t,v.r,v.b,1},TOD,1,false);std::vector<InspSpr> o;engineInspect(v.w,v.h,o);bool now=false;float ax=px[i],ay=py[i];for(auto&q:o)if(q.key==key){now=true;ax=q.sx;ay=q.sy;}if(!first&&now!=was[i]&&ax>.08f&&ax<.92f&&ay>.08f&&ay<.92f){blink++;note(now?"comes":"goes",fmt("%s%x",v.name,key),fmt("%s phone: the small tree %d of %d.%d %s %.0f%% from the left, %.0f%% from the top",v.name,id,g2,n2,now?"appears":"vanishes",100*ax,100*ay),ax,ay);}was[i]=now;px[i]=ax;py[i]=ay;}first=false;};
      walkTo(goal,900,look);for(int i=0;i<60&&area()==(g<<8|n);i++)look(KEY[DIR[AND[dir]]]);crossed=area()==(g2<<8|n2);for(int i=0;i<40;i++)look(0);if(getenv("HD_RTDBG"))printf("%s: towards the standing tree %x: over the border %d, came or went %d times, at the end %s\n",areaName().c_str(),key,crossed,blink,was[0]||was[1]?"in sight":"not in sight");}}}
    if(!crossed)missed++;
    if(edge<0||from<0||!jump(g2,n2,-1,from%W,from/W)){missed++;continue;}free_();u32 f=R4(SB)+0xEE0;for(int i=0xA0;i<0x100;i++)engineWrite(f+i,1,255);engineWrite(0x020386dc,1,1);for(int i=0;i<40;i++)step(0);float sx=0,sy=0;int wh=0;const bool stood=treeSeen(key,sx,sy,wh);engineCall(0x0805E4C8,id,n2,g2);for(int i=0;i<12;i++)step(0);readNav();
    const bool gone=!treeSeen(key,sx,sy,wh);int back=0,at=-1,hx=0,hy=0;bool vis=false;auto frame=[&](u32 k){step(k);FR++;if(FR%4==0){bool v=treeSeen(key,sx,sy,wh);if(v&&!vis){back++;u32 s=R4(SB);hx=S2(s);hy=S2(s+2);at=FR;note("regrows",fmt("%x",key),fmt("%s phone: the small tree %d of %d.%d is back %.0f%% from the left, %.0f%% from the top, with the hero at %d,%d of %s",PV[wh].name,id,g2,n2,100*sx,100*sy,hx,hy,areaName().c_str()),sx,sy);}vis=v;}};
    static const int DOF[5]={0,3,2,1,0};bool over=walkTo(edge,900,frame);for(int i=0;i<60&&area()==(g2<<8|n2);i++)frame(KEY[DOF[dir]]);over=area()==(g<<8|n);int steps=0;if(over){for(int i=0;i<20;i++)frame(0);readNav();u32 s=R4(SB);int p=S2(s+2)*nav.w+S2(s),best=-1;std::set<int> no;auto E=distTo(p,no);for(int i=0;i<(int)E.size();i++)if(E[i]>steps&&E[i]<=20){steps=E[i];best=i;}if(best>=0)walkTo(best,900,frame);}
    if(getenv("HD_RTDBG"))printf("%s: tree %x at %d,%d stood %d, gone after the cut %d, from %d,%d over the border at %d,%d: %d, then %d steps away; came back into sight %d times\n",areaName().c_str(),key,tx,ty,stood,gone,from%W,from/W,edge%W,edge/W,over,steps,back);if(!stood||!gone||!over)missed++;}
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"trees\":%d,\"missed\":%d}\n",g,n,FR,trees,missed);fflush(LOG);}
// "loose": the hero walks freely, on every slant, with a thumb that is not steady: towards places all over the area, along walls, into corners, at people, and sometimes anywhere at all.
// Nothing may jump, stand in something solid, come to rest for good or lose the original's own hero, who walks behind on the squares.
static bool WATCH=false;   // "folk": the same walk, drawn: does everybody else stay where they are
static void watch();
static void looseArea(int g,int n,int frames){if(!g)return note("unreachable",fmt("%d",n),"a cable room, its seats wait for a second player");engineModern(true);engineFree(true);engineRealtime(false,false);unsigned r=g*31+n*7+11+(getenv("HD_SEED")?atoi(getenv("HD_SEED")):0);auto rnd=[&]{r=r*1103515245+12345;return (int)(r>>16&0x7fff);};readNav();if(!nav.w)return;const int home=g<<8|n;int away=0,cells=0,goals=0,reached=0,ledges=0,talks=0;std::set<int> seen;float o[4],b[4]={0,0,0,1};int goal=-1,since=0,wild=0,still=0,leads=0,lastA=area();float wx=0,wy=0,ang=0;std::vector<int> D;long sum=0;double far=0;
  std::vector<int> G;{u32 sb=R4(SB);D=distTo(S2(sb+2)*nav.w+S2(sb),{});for(int i=0;i<nav.w*nav.h;i++)if(!(nav.cell[i]>>10&3)&&ledgeDir(nav.beh[i])<0&&!nav.bad.count(i))G.push_back(i);}
  step(0,2);engineFreeAt(b);for(FR=0;FR<frames;FR++){if(area()!=home&&++away>90){away=0;engineStick(0,0);if(G.empty()||!jump(g,n,-1,G[rnd()%G.size()]%nav.w,G[rnd()%G.size()]/nav.w)){engineState("build/after.state",false);if(!enter(g,n))break;}free_();engineFree(false);engineFree(true);readNav();goal=-1;step(0,2);engineFreeAt(b);still=0;continue;}
    if(area()==home)away=0;engineFreeAt(o);u32 k=0;float x=0,y=0;
    if(!worldOn()||locked()){k=FR%16<3?(FR/16%5==4?2:1):0;if(FR%16<3&&FR/16%3)k=2;still=0;goal=-1;}
    else if(o[3]<.5f){if(wild>0){wild--;x=wx;y=wy;}else if(rnd()%260==0){wild=20+rnd()%70;float a=rnd()/32768.f*6.283f;wx=std::cos(a);wy=std::sin(a);if(rnd()%4==0){wx=std::round(wx);wy=wx?0:1;}}
      if(rnd()%240==0){k=1;talks++;}
      if(!wild&&area()==home){int px=(int)std::floor(o[0]),py=(int)std::floor(o[1]-.1f),at=py*nav.w+px;bool in=px>=0&&py>=0&&px<nav.w&&py<nav.h;if(in)seen.insert(at);
        if(goal<0||!in||at==goal||D[at]<0||++since>1500){if(goal>=0&&at==goal)reached++;if(goal>=0&&since>1500)note("lost",fmt("%d",goal),fmt("could not walk freely from %.2f,%.2f to %d,%d: %s",o[0],o[1],goal%nav.w,goal/nav.w,engineFreeLine().c_str()));since=0;readNav();goal=-1;if(in)for(int t=0;t<40&&goal<0&&!G.empty();t++){int q=G[rnd()%G.size()];if(q==at)continue;D=distTo(q,npcs());if(D[at]>=0)goal=q;}goals+=goal>=0;}
        if(goal>=0&&in){int best=-1,bd=D[at];auto N=npcs();float tx=0,ty=0;for(int d=0;d<4;d++){if(!pass(px,py,d,N))continue;int X=px+DX[d],Y=py+DY[d];if(ledgeDir(nav.beh[Y*nav.w+X])==d){X+=DX[d];Y+=DY[d];}int q=D[Y*nav.w+X];if(q>=0&&q<bd){bd=q;best=d;tx=px+DX[d]+.5f;ty=py+DY[d]+.80f;}}
          if(best<0){goal=-1;}else{ // cut the corner when the square on the slant is nearer still
            for(int d=0;d<4;d++){if(d/2==best/2||!pass(px,py,d,N))continue;int X=px+DX[best]+DX[d],Y=py+DY[best]+DY[d];if(X<0||Y<0||X>=nav.w||Y>=nav.h||D[Y*nav.w+X]<0||D[Y*nav.w+X]>=D[at]-1||!pass(px+DX[best],py+DY[best],d,N))continue;tx=X+.5f;ty=Y+.8f;break;}
            float dx=tx-o[0],dy=ty-o[1],l=std::sqrt(dx*dx+dy*dy);if(FR%20==0)ang=(rnd()/32768.f-.5f)*.9f;x=(dx*std::cos(ang)-dy*std::sin(ang))/std::max(.01f,l);y=(dx*std::sin(ang)+dy*std::cos(ang))/std::max(.01f,l);}}}}
    const bool ok=worldOn()&&!locked();int A=area();engineStick(x,y);step(k|(FR/400&1?2:0));if(WATCH)watch();engineFreeAt(b);std::string e=engineFreeFault();static int bad=0;bad=e.empty()?0:bad+1;if(bad==9)note("solid",e.substr(0,14),e);/* a few pictures long the feet may touch the shore or an edge one has just stepped over: they are led back, .03 a picture */const float mv=std::hypot(b[0]-o[0],b[1]-o[1]);sum++;far+=mv;
    if(ok&&worldOn()&&A==area()&&mv>(b[3]>.5f||o[3]>.5f?.45f:.21f)){note("jump",fmt("%d%d",(int)o[3],(int)b[3]),fmt("jumps from %.2f,%.2f to %.2f,%.2f: %s",o[0],o[1],b[0],b[1],engineFreeLine().c_str()));}
    if(worldOn()&&!locked()&&b[3]>.5f){if(++leads==150)note("led",fmt("%d",lastA),fmt("cannot walk any more: %s",engineFreeLine().c_str()));}else leads=0;
    still=(x||y)&&!wild&&goal>=0&&mv<.004f?still+1:0;if(still==110)note("stuck",fmt("%d,%d",(int)b[0],(int)b[1]),fmt("does not move, stick %.2f,%.2f: %s",x,y,engineFreeLine().c_str()));if(still>110){still=0;goal=-1;}
    if(FR%60==0){int sn=0;std::string L=engineFreeLine();sscanf(strstr(L.c_str(),"snags ")+6,"%d",&sn);static int was=0;if(FR==0)was=sn;if(sn>was){note("snag",fmt("%d",sn),L);}was=sn;}}
  engineStick(0,0);engineFree(false);fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"goals\":%d,\"reached\":%d,\"cells\":%d,\"far\":%.0f}\n",g,n,FR,goals,reached,(int)seen.size(),far);fflush(LOG);(void)cells;(void)ledges;(void)talks;}
static void watch(){EngineView v{CW,CH,0,0,(float)CW,(float)CH,1};freed(v);sketch(TF,v);struct Was{float x,z,dx,dz;int f,turns,odd=0;};static std::map<u32,Was> was;static int f=0,home=-1;f++;if(area()!=home){home=area();was.clear();}
  std::vector<InspSpr> q;engineFolk(q);for(auto&s:q){auto it=was.find(s.key);if(it==was.end()||it->second.f!=f-1){was[s.key]={s.wx,s.wz,0,0,f,0};continue;}Was&w=it->second;const float dx=(s.wx-w.x)*16,dz=(s.wz-w.z)*16;const bool back=dx*w.dx<0||dz*w.dz<0;w.turns=back?w.turns+8:std::max(0,w.turns-1);
    const float far=std::fabs(dx)+std::fabs(dz);if(s.vis>40&&(far>1.5f||(far>.05f&&++w.odd>2)))/* one dot for one frame, when the original itself is late, is nothing one can see */note("trembles",fmt("%08x",s.key),fmt("%08x stands still for %d frames and is drawn %.1f,%.1f dots from where it was",s.key,s.vis,dx,dz),s.wx,s.wz);
    else if(std::fabs(dx)>4.5f||std::fabs(dz)>4.5f)note("leaps",fmt("%08x",s.key),fmt("%08x is suddenly %.1f,%.1f dots away",s.key,dx,dz),s.wx,s.wz);
    else if(w.turns>16)note("shakes",fmt("%08x",s.key),fmt("%08x goes to and fro",s.key),s.wx,s.wz);
    w={s.wx,s.wz,dx,dz,f,w.turns,w.odd};}}
// "lean": the hero who walks freely leans against everything there is. On every square beside something solid they walk in eight directions until they come no further, and nothing on that square or behind it may hide their feet:
// then they stand inside a table, a shelf or a wall. The game itself stands still meanwhile, only our hero is moved, so a whole area takes seconds.
static void leanArea(int g,int n){
  engineFree(true);readNav();step(0,3);
  // only squares one can get to. The way is counted from the best square near the entrance, as nobody may walk onto the entrance itself
  const u32 sb=R4(SB);const int hx=S2(sb),hy=S2(sb+2);std::vector<int> D;int most=-1;
  for(int Y=std::max(0,hy-2);Y<=std::min(nav.h-1,hy+2);Y++)for(int X=std::max(0,hx-2);X<=std::min(nav.w-1,hx+2);X++){
    const int j=Y*nav.w+X;if((nav.cell[j]>>10&3)||nav.bad.count(j)||ledgeDir(nav.beh[j])>=0)continue;
    auto E=distTo(j,{});int k=0;for(int q:E)k+=q>=0;if(k>most){most=k;D=E;}}
  if(D.empty())return note("unreachable","","no square to stand on");
  static const float WX[9]={0,0,1,1,1,0,-1,-1,-1},WY[9]={0,-1,-1,0,1,1,1,0,-1};
  int squares=0,looks=0,inside=0,wide=0;
  for(int i=0;i<nav.w*nav.h;i++){
    if((nav.cell[i]>>10&3)||D[i]<0||ledgeDir(nav.beh[i])>=0)continue;
    const int x=i%nav.w,y=i/nav.w;bool beside=false;
    for(int a=-1;a<2;a++)for(int b=-1;b<2;b++){const int X=x+a,Y=y+b;beside|=X>=0&&Y>=0&&X<nav.w&&Y<nav.h&&(nav.cell[Y*nav.w+X]>>10&3);}
    if(!beside)continue;
    squares++;int plain=0;
    for(int k=0;k<9;k++){
      if(!engineTestLean(x,y,WX[k],WY[k]))break;
      sketch(TF,EngineView{CW,CH,0,0,(float)CW,(float)CH,1});
      std::vector<InspSpr> s;engineInspect(CW,CH,s);const int hero=R1(AV+5);
      const InspSpr*q=nullptr;for(auto&t:s)if(t.who==hero&&(!q||t.sy>q->sy))q=&t;
      if(!q||q->low<20)continue;
      wide=std::max(wide,q->low);if(q->low*2<wide)continue;   // somebody else stands in front of most of the feet
      looks++;const int part=q->sunk*100/q->low;if(!k)plain=part;   // k 0: where the original's own hero stands
      if(part<=std::max(36,plain+40))continue;
      // Behind a chair, a railing or a bush one may stand: the square goes on behind it. Only what belongs to something solid behind it is a body one would be inside of
      {const int b=(q->sunkY-1)*nav.w+q->sunkX;if(q->sunkY>0&&q->sunkX>=0&&q->sunkX<nav.w&&q->sunkY<=nav.h&&!(nav.cell[b]>>10&3)&&!(q->sunkY<nav.h&&(nav.cell[b+nav.w]>>10&3)))continue;}
      // looked at, nothing wrong: in the last two rooms of the league the game leads the hero by itself, nobody walks freely there; in 10.17 it is the back of a chair one stands beside
      if((g==1&&(n==79||n==80))||(g==10&&n==17&&q->sunkX==9&&q->sunkY==2))continue;
      inside++;float o[4];engineFreeAt(o);
      const int t=q->sunkY>=0&&q->sunkX>=0&&q->sunkX<nav.w&&q->sunkY<nav.h?nav.cell[q->sunkY*nav.w+q->sunkX]&1023:-1;
      const int solidAt=(q->sunkY>0&&t>=0&&!(nav.cell[q->sunkY*nav.w+q->sunkX]>>10&3))?nav.cell[(q->sunkY-1)*nav.w+q->sunkX]&1023:t;
      note("inside",fmt("%x-%x-%d",t,solidAt,k==0?0:WY[k]<0?1:WY[k]>0?3:2),fmt("at %.2f,%.2f, stick %.0f,%.0f, %d%% of the feet are inside what stands at %d,%d (%d%% on the original's own spot)",o[0],o[1],WX[k],WY[k],part,q->sunkX,q->sunkY,plain),q->sx,q->sy);}}
  engineFree(false);
  fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d,\"squares\":%d,\"inside\":%d}\n",g,n,looks,squares,inside);fflush(LOG);}
// "play": follows a written scene (HD_PLAY=file) with everything on as on the phone: modern windows, real-time fights, creatures, companion. One command a line; pictures beside the original in the output folder.
#include "caplight.h"
static void recStep(const int16_t*pcm,int n){EngineView v{REC.w,REC.h,0,0,(float)REC.w,(float)REC.h,2,0};static const bool old=getenv("HD_RECOLD");/* the original picture, for a comparison */static const float near_=getenv("HD_ZOOM")?atof(getenv("HD_ZOOM")):1;{const float q=std::min(1.f,REC.nearI++/(float)REC.nearN),e=q*q*(3-2*q);engineRender(REC.f,v,TOD,near_*(REC.nearA+(REC.nearB-REC.nearA)*e),old);}glBindFramebuffer(GL_FRAMEBUFFER,REC.f);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,REC.w,REC.h,GL_BGRA,GL_UNSIGNED_BYTE,REC.im.data());recFrame(REC.im.data(),pcm,n);}
bool recOpen(const char*path,int w,int h);void recFrame(const uint8_t*bgra,const int16_t*pcm,int n);void recClose();
// "movie NAME 1280x800": from here on every picture goes into a film, "movie" alone ends it
static struct Movie{int w=0,h=0;float fx=0,fy=0;int finger=0;/* a film shows where the finger is, and for a moment where it was */
  void ring(){if(finger<=0)return;const float a=std::min(1.f,finger--/10.f),r=h*.034f;for(int y=std::max(0,int(fy-r-3));y<std::min(h,int(fy+r+4));y++)for(int x=std::max(0,int(fx-r-3));x<std::min(w,int(fx+r+4));x++){const float d=std::hypot(x-fx,y-fy),q=a*(d>r+2?0:d>r-3?.95f:.38f);u8*p=&px[((h-1-y)*w+x)*4];for(int i=0;i<3;i++)p[i]=u8(p[i]+(255-p[i])*q);}}
  GLuint t=0,f=0;std::vector<u8> px;void open(const char*name,int W,int H){w=W;h=H;px.resize(W*H*4);glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,0);glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);if(!recOpen(name,W,H)){puts("cannot write the film");w=0;}}
  void frame(u32 k){engineStep(k);static int16_t a[8192];const int c=engineAudio(a,4096);EngineView v{w,h,0,0,(float)w,(float)h,1.5f,0};engineRender(f,v,TOD,1,false);glBindFramebuffer(GL_FRAMEBUFFER,f);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_BGRA,GL_UNSIGNED_BYTE,px.data());ring();recFrame(px.data(),a,c);}
  void close(){if(w)recClose();w=0;}}movie;
static void playScene(const char*file){FILE*f=fopen(file,"r");if(!f){puts("no scene");return;}char l[400];int pic=0,line=0;engineModern(true);engineRealtime(true,false);engineWild(true,true);static std::string last;Seam s;
  auto say=[&](const char*w){u32 b=R4(SB);printf("  %-14s %s %d,%d cb2 %x fight %d locked %d party %d hp %d/%d money %u box0 %x\n",w,areaName().c_str(),S2(b),S2(b+2),R4(CB),engineRtPhase(),locked(),R1(0x02024029),R2(0x02024284+0x56),R2(0x02024284+0x58),R4(b+0x290)^R4(R4(0x0300500C)+0xF20),R1(0x02031DB4));};
  auto snap=[&](const std::string&n){char b[200];snprintf(b,200,"%03d_%s",pic++,n.c_str());photo(b);say(n.c_str());};int filmN=0,filmT=0;std::string film;int popped=0,living[3]={0,0,0};auto frame=[&](u32 k){struct Look{int&p,(&o)[3];~Look(){engineTestLife(o);p+=o[2];}}look{popped,living};if(movie.w){movie.frame(k);return;}if(REC.on){step(k);return;}/* a film is drawn at one size only: a second size in between leaves its shadow under the panels */seam(s,k);{/* a real-time fight never goes dark: the battle hidden behind it may */static int dim=0;if(engineRtPhase()>=0&&engineLight()<.9f&&dim++==0)printf("  WRONG, the picture goes dark in a real-time fight (%.2f)\n",engineLight());}if(filmN&&++filmT%filmN==0){char b[200];snprintf(b,200,"%03d_%s",pic++,film.c_str());photo(b);}};
  while(fgets(l,400,f)){line++;if(char*c=strchr(l,'#'))*c=0;char c[40]="",a[300]="";if(sscanf(l,"%39s %299[^\n]",c,a)<1)continue;std::string q=c;int v[6]={0,0,0,0,0,0};int n=sscanf(a,"%i %i %i %i %i %i",v,v+1,v+2,v+3,v+4,v+5);const double t0=ms();
    if(q=="state"){engineState(a,false);step(0,20);}
    else if(q=="go"){bool ok=n>2?jump(v[0],v[1],-1,v[2],v[3]):enter(v[0],v[1]);if(!ok)printf("line %d: could not go there\n",line);}
    else if(q=="free"){int i=0;for(int still=0;i<2400&&still<20;i++){bool b=worldOn()&&!locked()&&engineRtPhase()<0;still=b?still+1:0;frame(b?0:i%16<3?(i/16%5==4||i>900?2:1):0);}if(i>=2400){printf("line %d: STUCK, never free\n",line);snap("stuck");}}
    else if(q=="talk"){ /* area, number of the person: stand beside them, look at them, press A; a fifth number: 1 = only stand there, 2 = even where one cannot walk to, 3 = both */bool ok=enter(v[0],v[1]);readNav();u32 ev=R4(HDR+4),T=ev?R4(ev+4):0;int at=-1,face=0;std::vector<int> D;if(ok&&nav.w){u32 b=R4(SB);D=distTo(S2(b+2)*nav.w+S2(b),{});}for(int i=0,m=ev?R1(ev):0;i<m&&ok;i++){u32 o=T+24*i;if((int)R1(o)!=v[2])continue;int x=S2(o+4),y=S2(o+6);for(int r=1;r<3&&at<0;r++)for(int d:{3,0,1,2}){int X=x+DX[d]*r,Y=y+DY[d]*r;if(X<0||Y<0||X>=nav.w||Y>=nav.h||at>=0)continue;int j=Y*nav.w+X;if(!(nav.cell[j]>>10&3)&&!nav.bad.count(j)&&ledgeDir(nav.beh[j])<0&&(D[j]>=0||v[3]>=2)){at=j;face=d;}}}if(at<0||!jump(v[0],v[1],-1,at%nav.w,at/nav.w))printf("line %d: nobody there\n",line);else{static const int BACK[4]={1,0,3,2};for(int i=0;i<30&&!locked();i++)frame(0);if(!locked()&&engineRtPhase()<0){frame(KEY[BACK[face]]);frame(KEY[BACK[face]]);for(int i=0;i<20;i++)frame(0);if(v[3]!=1&&v[3]!=3)for(int i=0;i<4;i++)frame(1);}}}
    else if(q=="grass"){ /* area (a third number: not to the first blow, only until the fight begins): into the middle of the tall grass, then a real wild creature comes */enter(v[0],v[1]);readNav();std::vector<int> G;for(int i=0;i<nav.w*nav.h;i++)if((attrOf(nav.cell[i]&1023)>>24&7)==1&&!(nav.cell[i]>>10&3)&&!nav.bad.count(i))G.push_back(i);if(G.empty())printf("line %d: no grass\n",line);else{int at=G[G.size()/2];jump(v[0],v[1],-1,at%nav.w,at/nav.w);for(int i=0;i<40;i++)frame(0);if(!engineCall(0x08082EC0))printf("line %d: nothing came\n",line);int i=0;for(;i<400&&engineRtPhase()!=1&&!(v[2]&&engineRtPhase()==0)&&!(i>200&&!worldOn()&&engineRtPhase()<0);i++)frame(0);}}
    else if(q=="until"){int i=0;for(;i<v[0]&&engineRtPhase()<0;i++)frame(i%14<3?1:0);if(i>=v[0])printf("line %d: no real-time fight\n",line);}
    else if(q=="beside"){ /* area, two kinds of ground from..to: stand on free ground and look at such a square */int at=-1,face=0;if(enter(v[0],v[1])){readNav();u32 b=R4(SB);auto D=distTo(S2(b+2)*nav.w+S2(b),{});for(int j=0;j<nav.w*nav.h&&at<0;j++){if(nav.cell[j]>>10&3||D[j]<0||nav.bad.count(j)||nav.beh[j]>=v[2])continue;for(int d=0;d<4;d++){int X=j%nav.w+DX[d]*(v[4]+1),Y=j/nav.w+DY[d]*(v[4]+1);if(X<1||Y<1||X>=nav.w-1||Y>=nav.h-1)continue;int t=nav.beh[Y*nav.w+X];if(t>=v[2]&&t<=v[3]){at=j;face=d;}}}}if(at<0||!jump(v[0],v[1],-1,at%nav.w,at/nav.w))printf("line %d: no such place\n",line);else{for(int i=0;i<30;i++)frame(0);frame(KEY[face]);frame(KEY[face]);for(int i=0;i<16;i++)frame(0);}}
    else if(q=="party")engineTestParty(a);else if(q=="mon")engineTestMon(a);else if(q=="hold"){engineWrite(0x02021D18,4,v[1]);engineCall(0x0804037C,0x02024284+100*v[0],12,0x02021D18);}   // SLOT ITEM: one of the team holds it
    else if(q=="hp")engineTestHealth(a);else if(q=="name")engineTestName(a);   // the hero's name, for films
    else if(q=="item")engineCall(0x0809A084,v[0],n>1?v[1]:1);else if(q=="flag")engineCall(0x0806E680,v[0]);
    else if(q=="badges"){for(int i=0x820;i<0x830;i++)engineCall(0x0806E680,i);}
    else if(q=="ground"){const int is=engineTestGround();if(is!=v[0]){printf("line %d: WRONG, the ground of the fight is %s\n",line,is?"there":"gone");snap("wrong");}}   // 1: the ground of a leader or a legendary creature has opened, also after the bag
    else if(q=="expect"){const int is=engineRtPhase()>=0;if(is!=v[0]){printf("line %d: WRONG, real-time fight is %d\n",line,is);snap("wrong");}}   // 1: a real-time fight goes on, 0: not
    else if(q=="only"){for(int i=100;i<600;i+=4)engineWrite(0x02024284+i,4,0);engineWrite(0x02024029,1,1);}   // a team of one
    else if(q=="seen"){int i=0;float hi=9;for(;i<300&&engineRtPhase()==0;i++){frame(0);if(i%4==0){EngineView w{BW,BH,0,0,(float)BW,(float)BH,1.5f,0};freed(w);engineRender(BF_,w,TOD,0,0);}if(i>30&&i<55)hi=std::min(hi,engineRtHigh());}if(hi<v[0]/100.f||hi>.9f){printf("line %d: WRONG, the hero is behind the strip: %.2f\n",line,hi);snap("hidden");}else printf("  the hero stands at %.2f\n",hi);}   // lowest part of the picture the strip covers, in hundredths
    else if(q=="passage"){   // the last door, stairs or cave: at least and at most so many pictures from the first dark one until the hero can walk
      int o[3];engineTestPassage(o);printf("  passage: %d pictures for %d of the game\n",o[0],o[1]);
      if(o[0]<v[0]||o[0]>v[1]){printf("line %d: WRONG, a passage of %d pictures\n",line,o[0]);snap("wrong");}}
    else if(q=="alive"){   // wild creatures in the picture: at least, at most; since the last "alive" at most so many appeared or vanished before one's eyes
      frame(0);printf("  alive: %d in the picture, %d all together, %d popped\n",living[0],living[1],popped);
      if(living[0]<v[0]||(n>1&&living[0]>v[1])||popped>(n>2?v[2]:0)){printf("line %d: WRONG, the meadow is not as it should be\n",line);snap("wrong");}
      const std::string f=engineWildFault();if(!f.empty()){printf("line %d: WRONG, %s\n",line,f.c_str());snap("wrong");}popped=0;}
    else if(q=="calm"){u32 fl=R4(SB)+0xEE0;for(int i=0xA0;i<0x100;i++)engineWrite(fl+i,1,255);}
    else if(q=="call")printf("  call gives %x\n",engineCall(v[0],v[1],v[2],v[3]));
    else if(q=="script")engineCall(0x08069AE4,v[0]);
    else if(q=="gives"){ /* what a function of the game must give back: wanted, function, up to three numbers */const int is=engineCall(v[1],v[2],v[3],v[4])&0xffff;if(is!=v[0]){printf("line %d: WRONG, %x(%x) gives %d, not %d\n",line,v[1],v[2],is,v[0]);snap("wrong");}}
    else if(q=="boot"){ /* from the title into the stored game (--save file), or through the professor's speech into a new one */int ok=0,i=0;for(;i<v[0]&&ok<120;i++){step(i%24<4?(worldOn()||R1(0x0203adfa)?2:1):0);ok=i>300&&worldOn()&&!locked()&&!R1(0x0203adfa)?ok+1:0;}if(ok<120)printf("line %d: STUCK, no game begins\n",line);}
    else if(q=="nobody"){for(int i=0;i<16;i++){const u32 o=0x02036E38+0x24*i;if((R1(o)&1)&&R1(o+8)==v[2]&&R1(o+9)==v[1]&&R1(o+10)==v[0]){printf("line %d: WRONG, person %d of %d.%d is here\n",line,v[2],v[0],v[1]);snap("wrong");}}}
    else if(q=="write")engineWrite(v[0],v[1],v[2]);else if(q=="read")printf("  %x: %x\n",v[0],R4(v[0]));
    else if(q=="self")engineRtSelf(v[0]);   // 1: from the next fight on the stick moves the creature itself
    else if(q=="choosing"){ /* 1: the team must be laid out to choose from and the fight stand still for a while; 0: it must not be */
      const bool is=engineRtChoosing();
      if(is!=(v[0]!=0)){printf("line %d: WRONG, choosing is %d\n",line,is);snap("wrong");}
      if(is){const float was=engineRtSum();for(int i=0;i<90;i++)frame(0);if(engineRtSum()!=was){printf("line %d: WRONG, the fight goes on behind the choice\n",line);snap("wrong");}}}
    else if(q=="fighter"){ /* which of the team must be fighting now, and at least how many of the team have fallen */const int is=engineRtFighter();if(is!=v[0]){printf("line %d: WRONG, number %d of the team fights\n",line,is);snap("wrong");}}
    else if(q=="rt")engineRealtime(v[0],v[0]>1);else if(q=="roam")engineWild(v[0],v[1]);
    else if(q=="pic")snap(a);else if(q=="say")say(a);
    else if(q=="every"){char nm[40];int every,most;if(sscanf(a,"%39s %d %d",nm,&every,&most)==3)for(int i=0;i<most;i++){frame(0);if(i%every==every-1)snap(nm);}}
    else if(q=="mate"){const int is=engineTestMate();if(is==-1&&v[0]==1&&!engineTestRoom())printf("  no side of the hero is free, the companion waits\n");else if(is!=v[0]){printf("line %d: WRONG, companion %d (-1 not out, 0 out but unseen, 1 seen)\n",line,is);snap("wrong");}}
    else if(q=="trainer"){if(!engineTestTrainer(v[0]))printf("line %d: nobody there\n",line);}   // the nearest trainer who still wants to fight walks up
    else if(q=="evo"){   // SPECIES HOW [SLOT]: somebody changes the shape in our ceremony. HOW 0: nobody presses, the list must wait; 1: stopped with B; 2: every step shortened; 3: B although a stone was used
      int i=0,at=0,slot=0,last=0;bool read=false;const auto on=[&]{return engineTestEvo(at,slot,read);};
      for(;i<4000&&!on();i++)frame(engineRtPhase()<0&&i%40<3?1:0);   // outside a real-time fight the sentences before it are tapped away
      if(!on()){printf("line %d: WRONG, nobody changes the shape\n",line);snap("wrong");continue;}
      const auto tap=[&](bool yes){RtInput r{};(yes?r.go:r.back)=true;engineRtInput(r);frame(0);engineRtInput(RtInput{});};
      engineRealtime(true,false);engineRtInput(RtInput{});int len=0,waits=0,pics=0;const int how=v[1];
      for(;len<3600&&on();len++){
        if(at/100!=last&&pics<14&&(at>=(last=at/100)*100)&&last%2==1){snap("evo"+std::to_string(last));pics++;}
        if((how==1||how==3)&&len==200)tap(false);
        else if(how==2&&len%40==39)tap(true);
        else if(read&&how!=2){if(++waits==420)tap(true);else frame(0);}
        else frame(0);}
      engineRealtime(true,true);
      const int is=engineCall(0x0803FBE8,0x02024284+100*slot,11)&0xffff;printf("  the change took %d frames, number %d of the team is %d now\n",len,slot,is);
      if(is!=v[0]||(n>2&&slot!=v[2])){printf("line %d: WRONG, number %d of the team is %d\n",line,slot,is);snap("wrong");}
      if(len>=3600)printf("line %d: STUCK, the change does not end\n",line);
      if((how==0||how==3)&&waits<420)printf("line %d: WRONG, the list does not wait\n",line);
      if(how==2&&len>420)printf("line %d: WRONG, presses do not shorten it: %d frames\n",line,len);}
    else if(q=="rec"){char nm[200]="";int w_=1280,h_=720;const int k=sscanf(a,"%199s %d %d",nm,&w_,&h_);if(REC.on){recClose();REC.on=false;}if(k>0){REC.w=w_;REC.h=h_;REC.im.resize(w_*h_*4);target(REC.t,REC.f,w_,h_);REC.on=recOpen(nm,w_,h_);if(!REC.on)printf("line %d: WRONG, no film\n",line);}}
    else if(q=="hurry"){int i=0;for(;i<v[0]&&engineRtPhase()>=0;i++){RtInput r{};r.dodge=(engineRtPhase()==0||engineRtPhase()==2)&&i%45<4;engineRealtime(true,!(engineRtPhase()==0||engineRtPhase()==2));engineRtInput(r);frame(0);}engineRtInput(RtInput{});engineRealtime(true,true);if(engineRtPhase()>=0)printf("line %d: fight does not end\n",line);}   // somebody who taps through the opening and the prizes
    else if(q=="speed"){   // N: so many pictures in the shape of HD_SHAPE while the scene goes on, and how long one takes. Only alone on the computer worth anything
      EngineView w{BW,BH,0,0,(float)BW,(float)BH,1,0};freed(w);engineWhy();std::vector<double> d;for(int i=0;i<v[0];i++){step(0);double t=ms();engineRender(BF_,w,TOD,1,false);glFinish();if(i>8)d.push_back(ms()-t);}
      if(d.size()){std::sort(d.begin(),d.end());printf("  one picture of %dx%d: usually %.1f ms, slowest %.1f%s%s\n",BW,BH,d[d.size()/2],d.back(),getenv("HD_PROF")?"; ms in all: ":"",getenv("HD_PROF")?engineWhy().c_str():"");}}
    else if(q=="first"){   // choosing the first creature: what must be seen now (see engineTestStarter), or after at most so many frames; a third number: the button pressed until then, 1 = A, 2 = B
      const int key=n>2?v[2]:0;int is=engineTestStarter();for(int i=0;n>1&&i<v[1]&&is!=v[0];i++){frame(i%16<3?key:0);is=engineTestStarter();}if(is!=v[0]){printf("line %d: WRONG, the first creature: %d instead of %d\n",line,is,v[0]);snap("wrong");}}
    else if(q=="healing"){   // CUT RELOAD: the healing of the team. CUT: a press after so many frames (0: nobody presses). RELOAD: after so many frames the state is kept and loaded again
      const auto well=[&]{for(int i=0;i<R1(0x02024029);i++)if(R2(0x02024284+100*i+0x56)!=R2(0x02024284+100*i+0x58))return false;return true;};
      int i=0;for(;i<900&&!engineHealing();i++)frame(i%16<3?1:0);
      if(!engineHealing()){printf("line %d: WRONG, the healing does not begin\n",line);continue;}
      for(int k=0;k<20;k++)frame(0);
      int len=20;const int most=v[0]?v[0]+110:460;
      // the companion lies in its ball with the others (a third number: it must have been out), and all bars are full at the same moment
      const bool out=engineTestHealMate()>=0;bool seen=false;int uneven=0;
      if(n>2&&v[2]&&!out)printf("line %d: WRONG, the companion did not go into its ball\n",line);
      for(;len<900&&engineTestHeal()>=0;len++){
        if(len%50==0||(v[0]&&len>v[0]&&(len-v[0])%20==0))snap("heal"+std::to_string(len));
        if(v[1]&&len==v[1]){engineState((OUT+"/mid.state").c_str(),true);engineState((OUT+"/mid.state").c_str(),false);}
        {int f,h;engineTestHealBars(f,h);uneven+=f>0&&f<h;}if(out&&len>45&&len<150&&(!v[0]||len<v[0])&&engineTestHealMate()==1)seen=true;
        frame(v[0]&&len==v[0]?1:0);}
      if(seen){printf("line %d: WRONG, the companion stands there while it is healed\n",line);snap("wrong");}
      if(uneven>5)printf("line %d: WRONG, the bars are not full together\n",line);
      printf("  the healing took %d frames\n",len);
      if(len>most&&!v[1])printf("line %d: WRONG, the healing took %d frames, at most %d\n",line,len,most);
      int wait=0;for(;wait<900&&!well();wait++)frame(0);
      if(!well())printf("line %d: WRONG, the team was not healed\n",line);
      else if(wait>90&&!v[1])printf("line %d: WRONG, the talk goes on only %d frames later\n",line,wait);
      const auto stays=[&]{int n=0;for(int k=0;k<64;k++){const u32 o=0x0202063C+0x44*k,cb=R4(o+0x1C)&~1u;if((R1(o+0x3E)&1)&&(cb==0x080841D8||cb==0x0808424C||cb==0x08083E70)){n++;last=cb==0x0808424C?"the screen":"a ball";}}return n;};int left=1;for(int k=0;k<150&&(left=stays());k++)frame(0);if(left)printf("  %s stays\n",last.c_str());
      if(left)printf("line %d: WRONG, %d pictures of the healing were left behind\n",line,left);snap("after");
      if(out&&!v[1]){int is=-1;for(int k=0;k<240&&(is=engineTestMate())!=1;k++)frame(0);if(is!=1){printf("line %d: WRONG, the companion did not come out again\n",line);snap("wrong");}}}
    else if(q=="pace"){   // FRAMES: every moment of a healing drawn twice, without it and with it, at the size of HD_SHAPE: fair also on a busy computer
      std::vector<double> t[2];auto draw=[&]{EngineView w{BW,BH,0,0,(float)BW,(float)BH,.55f,0};glFinish();const double b=ms();engineRender(BF_,w,TOD,1,false);glFinish();return ms()-b;};
      for(int i=0;i<v[0];i++){frame(0);if(engineTestHeal()<0)continue;double d[2];for(int k=0;k<2;k++){const int on=(i+k)&1;engineTestHealSeen(on);d[on]=draw();}engineTestHealSeen(true);if(i>=10)for(int k:{0,1})t[k].push_back(d[k]);}
      for(int k:{0,1})if(auto&a=t[k];a.size()){std::sort(a.begin(),a.end());printf("  picture %s: quickest %.1f ms, usually %.1f, 95 of 100 under %.1f, slowest %.1f (%d)\n",k?"with the healing":"without        ",a[a.size()/20],a[a.size()/2],a[a.size()*95/100],a.back(),(int)a.size());}}
    else if(q=="waits"){   // most frames of the fight, frames at the list: nobody presses, so the list stays; the game itself, the people and the camera stand still, but the world behind the list lives on. Then "Continue"
      int i=0;RtPadInfo p;float S[8],E[8];
      auto look=[&]{EngineView w{BW,BH,0,0,(float)BW,(float)BH,1.5f,0};freed(w);std::vector<u8> a(BW*BH*4);for(int i=0;i<16;i++)engineRender(BF_,w,TOD,1,false);glPixelStorei(GL_PACK_ALIGNMENT,1);glBindFramebuffer(GL_FRAMEBUFFER,BF_);glReadPixels(0,0,BW,BH,GL_BGRA,GL_UNSIGNED_BYTE,a.data());return a;};
      auto game=[&]{u32 h=0;for(int k=0;k<16*0x24;k+=4)h=h*31+R4(0x02036E38+k);return h*31+R4(R4(0x0300500C)+0xE);};
      for(;i<v[0]&&engineRtPhase()>=0;i++){engineRtPad(p);if(p.phase==2&&p.go[2]>0)break;engineRealtime(true,engineRtPhase()!=2);engineRtInput(RtInput{});frame(0);}
      const int before=LOUD;engineRealtime(true,false);
      if(i>=v[0]||engineRtPhase()!=2){printf("line %d: WRONG, the list does not wait\n",line);snap("wrong");}
      else{
        for(int k=0;k<90;k++)frame(0);   // the camera has come to rest by then
        const auto A=look();const u32 g=game();engineTestStand(S);int loud=0;
        for(int k=0;k<v[1]&&engineRtPhase()==2;k++){frame(0);if(k==v[1]/2)LOUD=0;}
        loud=LOUD;const auto Z=look(),Z2=look();/* the same moment twice: what differs there is only the grain of the picture */engineTestStand(E);printf("  music behind the list: %d, before it %d\n",loud,before);snap("waiting");
        if(loud<200)printf("line %d: WRONG, the music stops behind the list\n",line);
        if(engineRtPhase()!=2)printf("line %d: WRONG, the list went away by itself\n",line);
        if(g!=game())printf("line %d: WRONG, the game went on behind the list\n",line);
        for(int k=0;k<8;k++)if(std::fabs(S[k]-E[k])>.06f){printf("line %d: WRONG, somebody or the camera moves behind the list (%d: %.2f to %.2f)\n",line,k,S[k],E[k]);break;}
        int lives=0,grain=0;const int x1=BW>BH*.85f?BW*45/100:BW,y1=BW>BH*.85f?BH:BH*36/100;
        for(int y=0;y<y1;y++)for(int x=0;x<x1;x++){const u8*m=&A[((BH-1-y)*BW+x)*4],*n=&Z[((BH-1-y)*BW+x)*4],*o=&Z2[((BH-1-y)*BW+x)*4];grain+=std::abs(o[0]-n[0])+std::abs(o[1]-n[1])+std::abs(o[2]-n[2])>24;lives+=std::abs(m[0]-n[0])+std::abs(m[1]-n[1])+std::abs(m[2]-n[2])>24;}
        printf("  behind the list %d dots changed, %d of them grain\n",lives,grain);if(lives<2*grain+8000)printf("line %d: WRONG, the picture behind the list is frozen\n",line);
        RtInput r{};r.go=true;engineRtInput(r);frame(0);engineRtInput(RtInput{});for(int k=0;k<240&&engineRtPhase()==2;k++)frame(0);
        if(engineRtPhase()==2)printf("line %d: WRONG, Continue does nothing\n",line);}
      engineRealtime(true,true);}
    else if(q=="tune"){   // FRAMES [1]: nothing hurries the music, whatever the hidden game does: in every picture it goes on by about one count. 1: "Continue" is pressed as soon as it can be
      u32 song=0,was=0;u32 at=engineTestTune(was);int fast=0,songs=0;RtPadInfo p;
      for(int i=0;i<v[0];i++){if(n>1&&v[1]){engineRtPad(p);if(p.phase==2&&p.go[2]>0){RtInput r{};r.go=true;engineRtInput(r);}else engineRtInput(RtInput{});}
        frame(0);const u32 now=engineTestTune(song);if(song!=was){songs++;was=song;}else if(now>at+2)fast++;at=now;}
      engineRtInput(RtInput{});printf("  %d songs begun, %d pictures in which the music hurried\n",songs,fast);
      if(fast>3)printf("line %d: WRONG, the music hurries in %d pictures\n",line,fast);}
    else if(q=="badge"){const int b=engineTestBadge();if(b!=v[0]){printf("line %d: WRONG, badge %d in the case, not %d\n",line,b,v[0]);snap("wrong");}}   // a leader was beaten: this one was put into the case (0: nobody opened it)
    else if(q=="hall"){ /* the Hall of Fame from its first step to the day after: everybody comes out, it is saved, and the original goes on. A number: the button is pressed all the time */int i=0,out=0,cover=0;const int all=R1(0x02024029);for(;i<2400&&engineHall()<0;i++)frame(i%30<3?1:0);if(i>=2400)printf("line %d: WRONG, no hall\n",line);snap("begins");int pics=0;for(i=0;i<4200&&engineHall()>=0;i++){const int h=engineHall();if(h<9)out=std::max(out,h);else cover++;frame(h>=9?0:v[0]?(i%24<3?1:0):out>=all&&i>1500&&i%60<3?1:0);if(i%(v[0]?90:240)==200%(v[0]?90:240)&&pics++<9)snap("hall");}
      if(i>=4200){printf("line %d: STUCK, the hall does not end\n",line);snap("stuck");}else if(out<all)printf("line %d: WRONG, only %d of %d came out\n",line,out,all);else if(!cover)printf("line %d: WRONG, nothing was written down\n",line);for(i=0;i<900&&!worldOn();i++)frame(0);step(0,60);if(i>=900||engineHall()>=0)printf("line %d: STUCK, no way on after the hall\n",line);snap("after");}
    else if(q=="prize"){std::string w=engineTestPrize();if(!w.empty()){printf("line %d: WRONG, list of prizes: %s\n",line,w.c_str());snap("wrong");}}   // what a beaten trainer gave is what was shown
    else if(q=="people"){ /* right after a fight: everybody stands where they stand a moment later. Whoever flashes up somewhere else is a ghost */std::vector<std::vector<InspSpr>> S;for(int i=0;i<12;i++){std::vector<InspSpr> o,z;engineInspect(CW,CH,o);for(auto&t:o)if(t.key&&(t.key&255)!=255&&t.cls==5)z.push_back(t);S.push_back(z);frame(0);}int bad=0,seen=0;for(size_t i=0;i+1<S.size();i++)for(auto&t:S[i]){seen++;bool ok=false;for(auto&u:S.back())ok|=u.key==t.key&&std::fabs(u.wx-t.wx)+std::fabs(u.wz-t.wz)<.6f;bad+=!ok;}printf("  people seen %d\n",seen);if(bad){printf("line %d: WRONG, somebody flashes up elsewhere for %d pictures\n",line,bad);snap("wrong");}}
    else if(q=="arena"){int is=shownArena;for(int i=0;i<v[1]&&is==v[0];i++){frame(0);is=shownArena;}if(is!=v[0]){printf("line %d: WRONG, our arena is shown: %d\n",line,is);snap("wrong");}}   // 1: the picture is our fight arena, 0: a screen of its own. A second number: it stays so for that many pictures
    // for films: FROM TO FRAMES: the camera goes slowly nearer (below 1) or away; slow motion; how well the test player plays; other luck
    else if(q=="near"){float x=1,y=1;int n_=1;sscanf(a,"%f %f %d",&x,&y,&n_);REC.nearA=x;REC.nearB=y;REC.nearN=std::max(1,n_);REC.nearI=0;}
    else if(q=="slow")engineTestPace(atof(a));else if(q=="skill")engineTestSkill(atof(a));else if(q=="luck")srand(v[0]);else if(q=="hours")engineTestDay(atof(a));else if(q=="round")engineTestRound(v[0]);else if(q=="music")engineTestMusic(v[0]);   // music 0: only the other sounds, for a film with its own music
    else if(q=="fades"){   // FRAMES: every one is drawn; while a screen of the game goes dark, only ours may be seen
      const int was=engineTestLost();for(int i=0;i<v[0];i++){frame(0);EngineView w{BW,BH,0,0,(float)BW,(float)BH,1,0};engineRender(BF_,w,TOD,0,0);if(i==5)snap("fades");}
      const int lost=engineTestLost()-was;if(lost)printf("line %d: WRONG, the original is seen for %d pictures\n",line,lost);}
    else if(q=="shelter"){if(!engineTestShelter())printf("line %d: WRONG, no tree to stand behind\n",line);}   // the creature stands behind a tree now
    else if(q=="catching"){   // SHAKES: from the throw to the list (4: it holds) or back to the fight (0..3; 5: any of these). Pictures at the throw, in the shakes and at the end
      int i=0,shone=0,behind=0,looked=0,hidden=0,least=1<<20;float near=99;int nearAt=0;
      for(;i<1400&&engineRtPhase()!=9;i++)frame(0);
      if(i==1400){printf("line %d: WRONG, the ball is not thrown here\n",line);snap("wrong");continue;}
      for(i=0;i<1500&&engineRtPhase()==9;i++){frame(0);shone+=engineTestShine();{const float f=engineTestFace();if(f<near){near=f;nearAt=i;}}behind+=engineTestBehind();
        if(i%12==6&&engineTestBall(false)){   // is the ball really to be seen? the same picture without it tells
          EngineView w{CW,CH,0,0,(float)CW,(float)CH,1};freed(w);std::vector<u8> a(CW*CH*4),b(a.size());glPixelStorei(GL_PACK_ALIGNMENT,1);
          for(auto*o:{&a,&b}){engineTestBall(o==&b);for(int k=0;k<8;k++)engineRender(TF,w,TOD,1,false);glBindFramebuffer(GL_FRAMEBUFFER,TF);glReadPixels(0,0,CW,CH,GL_BGRA,GL_UNSIGNED_BYTE,o->data());}
          engineTestBall(false);int dots=0;for(size_t k=0;k<a.size();k+=4)dots+=std::abs(a[k]-b[k])+std::abs(a[k+1]-b[k+1])+std::abs(a[k+2]-b[k+2])>60;
          looked++;least=std::min(least,dots);hidden+=dots<60;if(dots<60&&hidden==1)snap("hidden");}
        if(i%60==59)snap("ball"+std::to_string(i/60));}
      const int got=engineTestShakes();printf("  %d shakes, %d pictures, nearest head %.1f (picture %d)\n",got,i,near,nearAt);
      printf("  the ball: seen in %d of %d pictures, at least %d dots\n",looked-hidden,looked,least);if(hidden>1)printf("line %d: WRONG, the ball is hidden in %d of %d pictures\n",line,hidden,looked);
      if(behind>30)printf("line %d: WRONG, somebody stands in front of the ball in %d pictures\n",line,behind);
      if(near<4)printf("line %d: WRONG, a head fills the picture: %.1f from the camera\n",line,near);
      if(v[0]==5?got==4:got!=v[0])printf("line %d: WRONG, %d shakes\n",line,got);
      if(shone)printf("line %d: WRONG, the ball shines in %d pictures while it only rocks\n",line,shone);
      if(engineRtPhase()!=(got==4?2:1)){printf("line %d: WRONG, after the ball comes phase %d\n",line,engineRtPhase());snap("wrong");}}
    else if(q=="must"){   // ADDRESS LENGTH VALUE: this must be in the game's memory now
      const uint32_t is=v[1]==1?R1(v[0]):v[1]==2?R2(v[0]):R4(v[0]);
      if(is!=(uint32_t)v[2]){printf("line %d: WRONG, at %x is %x\n",line,v[0],is);snap("wrong");}}
    else if(q=="movie"){char nm[200]="";int W=1280,H=800;movie.close();if(sscanf(a,"%199s %dx%d",nm,&W,&H)>0)movie.open(nm,W,H);}
    else if(q=="film"){char nm[40]="";filmN=filmT=0;if(sscanf(a,"%39s %d",nm,&filmN)==2)film=nm;}   // from here on a picture every n frames, "film" alone stops it
    else if(q=="duel"){char m[150]="",e[150]="";sscanf(a,"%149s %149s",m,e);engineDuel(m,e);}
    else if(q=="fight"){int i=0;for(;i<v[0]&&engineRtPhase()>=0;i++)frame(0);say("after fight");if(engineRtPhase()>=0)printf("line %d: fight does not end\n",line);}
    else if(q=="press"){RtInput r{};if(a[0]>='1'&&a[0]<='4')r.move=a[0]-'0';r.bag=!strncmp(a,"bag",3);r.go=!strncmp(a,"go",2);r.name=!strncmp(a,"name",4);r.run=!strncmp(a,"run",3);r.dodge=!strncmp(a,"dodge",5);r.back=!strncmp(a,"back",4);r.no=!strcmp(a,"no");if(!strncmp(a,"card",4))r.pick=atoi(a+4);r.my=!strcmp(a,"down")?1:!strcmp(a,"up")?-1:0;r.mx=!strcmp(a,"right")?1:!strcmp(a,"left")?-1:0;for(int i=0;i<4;i++){engineRtInput(r);frame(0);}engineRtInput(RtInput{});for(int i=0;i<30;i++)frame(0);}
    else if(q=="says"){if(!engineTestSays(a)){printf("line %d: WRONG, nowhere on the screen: %s\n",line,a);snap("wrong");}}   // words in a window (without spaces, as the game writes them); *WORDS: and the bar stands on them
    else if(q=="screen"){if(R4(CB)!=(u32)strtoul(a,nullptr,16)){printf("line %d: WRONG, another screen: %x\n",line,R4(CB));snap("wrong");}}
    else if(q=="tap"||q=="swipe"){   // a finger on the game's own windows, in the original's 240 x 160 dots: tap x y, swipe x y dx dy
      float o[3];auto px=[&](int t){engineTestTouchArea(o);return o[1]+t*o[0];};auto py=[&](int t){engineTestTouchArea(o);return o[2]+t*o[0];};/* photos and checks are drawn at different sizes */
      if(movie.w){for(int i=0;i<40;i++)frame(0);movie.fx=px(v[0]);movie.fy=py(v[1]);movie.finger=22;for(int i=0;i<8;i++)frame(0);}
      if(!engineTouch(0,px(v[0]),py(v[1])))printf("line %d: WRONG, nothing to touch\n",line);
      if(q=="swipe")for(int i=1;i<=10;i++){movie.fx=px(v[0]+v[2]*i/10);movie.fy=py(v[1]+v[3]*i/10);movie.finger=22;engineTouch(1,px(v[0]+v[2]*i/10),py(v[1]+v[3]*i/10));frame(0);for(int w=0;w<90&&engineTestTouching();w++)frame(0);}
      engineTouch(2,px(v[0]+(q=="swipe"?v[2]:0)),py(v[1]+(q=="swipe"?v[3]:0)));for(int w=0;w<300&&engineTestTouching();w++)frame(0);for(int w=0;w<20;w++)frame(0);}
    else if(q=="palm"){engineHand(v[0]);engineHandScale(n>1?v[1]:0);}   // STYLE [dots for a point]: the menus made for a hand. The next four want a "movie": there is one size of picture only
    else if(q=="touch"||q=="pull"||q=="carry"){   // KIND I: a tap on that thing (kinds: hand.h). pull KIND I DX DY PICTURES HOLD: a finger moves by so many points. carry KIND I KIND2 I2 PICTURES: held, brought to another thing, let go
      float o[2],e[2];if(!engineTestHandBox(v[0],v[1],o)){printf("line %d: WRONG, thing %d %d is not on the screen\n",line,v[0],v[1]);continue;}
      auto at=[&](int ph,float x,float y){movie.fx=x;movie.fy=y;movie.finger=12;engineTouch(ph,x,y);};
      const bool tap_=q=="touch",carry_=q=="carry";const int m=tap_?5:v[4],hold=tap_?0:carry_?26:v[5];e[0]=o[0];e[1]=o[1];
      if(!tap_&&!carry_){const float k=engineTestHandScale();e[0]+=v[2]*k;e[1]+=v[3]*k;}
      at(0,o[0],o[1]);frame(0);for(int i=0;i<hold;i++){at(1,o[0],o[1]);frame(0);}
      float x=o[0],y=o[1];for(int i=1;i<=m;i++){if(carry_&&!engineTestHandBox(v[2],v[3],e)){printf("line %d: WRONG, nowhere to bring it\n",line);break;}const float f=i/(float)m,g=tap_?0:q=="pull"?f:f*f*(3-2*f);x=o[0]+(e[0]-o[0])*g;y=o[1]+(e[1]-o[1])*g;at(1,x,y);frame(0);}
      if(carry_)for(int i=0;i<14;i++){at(1,x,y);frame(0);}
      at(2,x,y);frame(0);}
    else if(q=="markis"){int o[2];engineTestHandMark(o);if(o[0]!=v[0]||o[1]!=v[1])printf("line %d: WRONG, the mark is on %d %d\n",line,o[0],o[1]);}   // KIND NUMBER, as in hand.h: where the mark of the keys stands
    else if(q=="palmis"){int o[6];engineTestHand(o);for(int i=0;i<n;i++)if(v[i]>=0&&o[i]!=v[i]){printf("line %d: WRONG, the menu is %d %d %d %d %d %d\n",line,o[0],o[1],o[2],o[3],o[4],o[5]);break;}}   // open (2: the original's own screen), page, pocket, busy, open line, creatures; -1: any
    else if(q=="k"){const char*nm="ABsSRLUDrl";for(char*w=strtok(a," ");w;w=strtok(nullptr," ")){const char*z=strchr(nm,w[0]);u32 k=z?1u<<(z-nm):0;for(int i=0;i<atoi(w+1);i++)frame(k);}}
    else if(q=="mash"){for(int i=0;i<v[0];i++)frame(i%14<3?(n>1&&i/14%v[1]==v[1]-1?2:1):0);}
    else if(q=="loose")engineFree(v[0]);   // 1: the hero walks freely with the stick
    else if(q=="stick"){float x=0,y=0;int m=0,run=0;sscanf(a,"%f %f %d %d",&x,&y,&m,&run);for(int i=0;i<m;i++){engineStick(x,y);frame(run?2:0);std::string e=engineFreeFault();if(!e.empty()){printf("line %d: WRONG, %s\n",line,e.c_str());break;}}engineStick(0,0);printf("  %s\n",engineFreeLine().c_str());}
    else if(q=="light"){ /* 0: remember how bright the hero is; a number: now he must have at least so many hundredths of that */static int was=0;EngineView w{BW,BH,0,0,(float)BW,(float)BH,1,0};freed(w);for(int i=0;i<12;i++){step(0);engineRender(BF_,w,TOD,1,false);}const int is=capLight(BW,BH);if(!v[0])was=is;printf("  the hero's cap: %d\n",is);if(is<1||(v[0]&&is*100<was*v[0])){printf("line %d: WRONG, the hero goes dark, %d after %d\n",line,is,was);snap("dark");}}
    else if(q=="towards"){ /* x y [frames [how]]: with the stick straight towards a place, corners and all; how 1: running, 2: do not let go at the end (for films: no picture stands still between two of these), 3: both */float x=0,y=0,o[4]={0};int m=200,run=0;sscanf(a,"%f %f %d %d",&x,&y,&m,&run);for(int i=0;i<m;i++){engineFreeAt(o);float dx=x-o[0],dy=y-o[1],l=std::sqrt(dx*dx+dy*dy);if(l<.08f||!worldOn()||locked()||engineRtPhase()>=0)break;engineStick(dx/l,dy/l);frame(run&1?2:0);std::string e=engineFreeFault();if(!e.empty()){printf("line %d: WRONG, %s\n",line,e.c_str());break;}}if(!(run&2)){engineStick(0,0);frame(0);}printf("  %s\n",engineFreeLine().c_str());}
    else if(q=="flow"){   // X Y FRAMES RUN JUMPS: with the stick held like this the hero never slows down, and goes down so many ledges on the way
      float x=0,y=0,o[4],b[4];int m=0,run=0,want=0,was[2],is[2];sscanf(a,"%f %f %d %d %d",&x,&y,&m,&run,&want);
      EngineView w{CW,CH,0,0,(float)CW,(float)CH,1,0};
      float usual=0,least=9,most=0;int slow=0;engineTestLeaps(was);engineFreeAt(o);
      for(int i=0;i<m;i++){
        engineStick(x,y);frame(run?2:0);sketch(TF,w);engineFreeAt(b);
        const float mv=std::hypot(b[0]-o[0],b[1]-o[1]);std::copy(b,b+4,o);
        const std::string e=engineFreeFault();if(!e.empty())printf("line %d: WRONG, %s\n",line,e.c_str());
        if(i<3)continue;   // the first pictures: the hero sets out
        usual=std::max(usual,i==3?mv:0.f);least=std::min(least,mv);most=std::max(most,mv);if(mv<usual*.62f){slow++;printf("  slow: %.1f, %s\n",mv*60,engineFreeLine().c_str());}}
      engineStick(0,0);
      engineTestLeaps(is);printf("  %d ledges, squares a second: at first %.1f, slowest %.1f, quickest %.1f\n",is[0]-was[0],usual*60,least*60,most*60);
      if(slow)printf("line %d: WRONG, the hero comes to a stop for %d pictures\n",line,slow);
      if(is[0]-was[0]!=want)printf("line %d: WRONG, %d ledges, not %d\n",line,is[0]-was[0],want);
      if(is[1]!=was[1])printf("line %d: WRONG, the hero is lost in the air for %d pictures\n",line,is[1]-was[1]);}
    else if(q=="ledges")printf("%s",engineTestLedges().c_str());
    else if(q=="where"){const int is=area()==(v[0]<<8|v[1]);u32 b=R4(SB);if(!is||(n>2&&(S2(b)!=v[2]||S2(b+2)!=v[3]))){printf("line %d: WRONG, now in %s at %d,%d\n",line,areaName().c_str(),S2(b),S2(b+2));snap("wrong");}}
    else if(q=="locked"){if((int)locked()!=v[0]){printf("line %d: WRONG, locked is %d\n",line,(int)locked());snap("wrong");}}
    else if(q=="newcomers")engineTestNewcomers();
    else if(q=="night")engineTestNight(v[0],v[1]);   // 1: evening and night; a second 1: nobody comes but newcomers
    else if(q=="smash"){   // what is under a broken rock, again and again until somebody comes out
      int i=0;for(;i<60;i++){engineWrite(0x020370D0,2,0);engineCall(0x08082E54);if(R2(0x020370D0)==1)break;frame(0);}
      if(i==60)printf("line %d: nobody under the rock\n",line);}
    else if(q=="clock"){engineClockSet(atof(a));TOD=3;sketch(TF,EngineView{CW,CH,0,0,(float)CW,(float)CH,1});}   // the minute of the day, 0..60; from here on time passes
    else if(q=="fish"){   // the rod is already the chosen thing in the bag: casts again until something bites, as a player would; the game's own dice decide
      auto wait=[&](int most){for(int i=0;i<most&&engineRtPhase()<0&&(i<60||!worldOn()||locked());i++)frame(i%30<3?1:0);return engineRtPhase()>=0;};bool got=wait(900);
      for(int n=0;n<12&&!got;n++){step(0,30);step(8,3);step(0,40);step(1,3);step(0,150);step(1,3);step(0,60);step(1,3);step(0,60);got=wait(900);}
      if(!got){printf("line %d: WRONG, nothing bites\n",line);snap("wrong");}}
    else if(q=="asked"){   // presses A until the nurse asks how she may help (her words lie in the script of rest.h), then lets her finish the sentence
      int i=0;auto at=[&]{const uint32_t p=R4(0x03000EB8);return p>=0x08F00000&&p<0x08F00400;};for(;i<2400&&!at();i++)frame(i%40<3?1:0);
      if(!at()){printf("line %d: WRONG, the nurse does not ask\n",line);snap("wrong");}for(int i=0;i<260;i++)frame(0);}
    else if(q=="have")for(int i=0;i<n;i++){engineCall(0x08088E74,v[i],2);engineCall(0x08088E74,v[i],3);}   // numbers of the public list: the Pokédex says "caught"
    else if(q=="unflag")engineCall(0x0806E6A8,v[0]);else if(q=="var")engineWrite(R4(SB)+0x1000+2*(v[0]-0x4000),2,v[1]);else if(q=="noreplay")engineWrite(0x020386DC,1,0);
    else if(q=="flagged"){const int is=engineCall(0x0806E6D0,v[0])&255;if(is!=v[1]){printf("line %d: WRONG, the mark %x is %d\n",line,v[0],is);snap("wrong");}}
    else if(q=="legend"){if(n>1&&v[1])engineWrite(0x020386DC,1,0);/* going somewhere by force leaves the game thinking that it replays the last visit */const std::string w=engineTestLegend(n>1&&v[1]);printf("line %d: %s\n",line,w.c_str());if((w[0]!='-')!=(v[0]!=0)){printf("line %d: WRONG, a legendary creature is%s here\n",line,v[0]?" not":"");snap("wrong");}}   // 1: one waits here (0: none does); a second 1: touch it
    else if(q=="script")engineCall(0x08069AE4,v[0]);   // runs one of the game's own scripts from this place
    else if(q=="part"){const int is=engineClockPart();if(is!=v[0]){printf("line %d: WRONG, the time of day is %d\n",line,is);snap("wrong");}}   // 0 morning, 1 day, 2 evening, 3 night
    else if(q=="foe"){   // the creature one fights must be one of these
      const int sp=engineCall(0x0803FBE8,0x0202402C,11)&0xffff;bool ok=false;for(int i=0;i<n;i++)ok|=v[i]==sp;
      printf("  the other one is %d level %d\n",sp,R1(0x0202402C+0x54));if(!ok){printf("line %d: WRONG, the other one is %d\n",line,sp);snap("wrong");}}
    else if(q=="lead"){   // species and level of the first of the team: what it must be now
      const int sp=engineCall(0x0803FBE8,0x02024284,11)&0xffff,lv=R1(0x02024284+0x54);
      if(sp!=v[0]||(n>1&&lv!=v[1])){printf("line %d: WRONG, the first of the team is %d level %d\n",line,sp,lv);snap("wrong");}}
    else if(q=="last"){   // the last of the team must be one of these species (a catch)
      const int c=R1(0x02024029),sp=engineCall(0x0803FBE8,0x02024284+100*(c-1),11)&0xffff;bool ok=false;for(int i=0;i<n;i++)ok|=v[i]==sp;
      printf("  the last of the team is %d\n",sp);if(!ok){printf("line %d: WRONG, it is %d\n",line,sp);snap("wrong");}}
    else if(q=="keep")engineState(a,true);
    else if(q=="menu"){int i=0;for(;i<v[0]&&(R4(0x03004FE0)&~1u)!=0x0802E438;i++)frame(i%14<3?1:0);if(i>=v[0])printf("line %d: STUCK, no menu of the original fight\n",line);for(i=0;i<20;i++)frame(0);}   // the original's own fight: up to "what will you do"
    else if(q=="marks"){   // what the story remembers: every mark that is set, the outcome of the last fight, how many creatures and which came last
      const u32 b=R4(SB)+0xEE0;std::string o;for(int i=0;i<0x900;i++)if(R1(b+i/8)>>(i&7)&1)o+=fmt(" %x",i);printf("  marks: %s outcome %d party %d place %s |%s\n",a,R1(0x02023E8A),R1(0x02024029),areaName().c_str(),o.c_str());}
    else if(q=="save"){for(int i=0;i<4;i++)step(8);step(0,40);for(int i=0;i<9;i++){const int at=R1(0x020370f4);if(R1(0x020370f6+at)==4)break;for(int j=0;j<4;j++)step(128);step(0,8);}for(int i=0;i<40;i++){step(1,4);step(0,40);if(i>8&&worldOn()&&!locked())break;}step(0,60);}   // through the game's own menu
    else if(q=="home"){   // FILE WHAT: the app's button "Main screen": the place is kept in FILE, then the list (2) or, without a saved game, the title (1)
      char nm[200]="";int want=2;sscanf(a,"%199s %d",nm,&want);if(engineBegun()&&!engineKeep(nm))printf("line %d: WRONG, the place could not be kept\n",line);const double t1=ms();const int got=engineTitle();printf("  main screen: %d in %.0f ms\n",got,ms()-t1);if(got!=want||engineBegun()){printf("line %d: WRONG, the main screen gave %d\n",line,got);snap("wrong");}step(0,30);}
    else if(q=="back"){char nm[200]="";sscanf(a,"%199s",nm);if(!engineBack(nm))printf("line %d: WRONG, no way back\n",line);if(!engineRomStill())printf("line %d: WRONG, the game moved to another place in memory, prepared areas read at the old one\n",line);step(0,20);}
    else if(q=="shows"){   // a window of the game with a picture on it (a creature to choose, a fossil) is on the screen, and the picture can be seen; a number: at least so many dots
      EngineView w{BW,BH,0,0,(float)BW,(float)BH,1.5f,0};freed(w);engineRender(BF_,w,TOD,0,0);const int dots=engineTestPics(),want=n>0?v[0]:300;
      if(dots<want){printf("line %d: WRONG, only %d dots of a picture on the windows\n",line,dots);snap("nopicture");}else printf("  a picture of %d dots\n",dots);}
    else printf("line %d: unknown %s\n",line,c);if(ms()-t0>8000)printf("line %d took %.0f s\n",line,(ms()-t0)/1000);}
  fclose(f);fprintf(LOG,"{\"kind\":\"done\",\"frames\":%d,\"worst\":%.1f}\n",FR,s.worst);fflush(LOG);say("end");}
#include "steady.h"
int checkMain(int argc,char**argv,const char*start){setvbuf(stdout,nullptr,_IOLBF,0);   // nothing printed gets lost in a crash
  if(const char*c=getenv("HD_CLOCK")){engineClockSet(atof(c));TOD=3;}   // any check at this minute of the day (0..60, clock.h), with time passing
  std::string mode="walk",areas="3.19";int frames=2400;for(int i=1;i+1<argc;i++)if(!strcmp(argv[i],"--check")&&!strcmp(argv[i+1],"load")){int ok=0;for(int i=0;i<9000&&ok<120;i++){step(i%24<4?(worldOn()||R1(0x0203adfa)?2:1):0);ok=i>300&&worldOn()&&!locked()&&!R1(0x0203adfa)?ok+1:0;if(getenv("HD_CHK")&&i%60==0){u32 b=R4(SB);printf("%d cb %x locked %d recap %d ptr %x %s %d,%d ok %d\n",i,R4(CB),locked(),R1(0x0203adfa),b,areaName().c_str(),S2(b),S2(b+2),ok);}}step(0,60);where("loaded");return worldOn()?0:1;}OUT="shots/check";for(int i=1;i+1<argc;i++){std::string a=argv[i];if(a=="--check")mode=argv[i+1];if(a=="--areas")areas=argv[i+1];if(a=="--out")OUT=argv[i+1];if(a=="--frames")frames=atoi(argv[i+1]);if(a=="--time")TOD=atoi(argv[i+1]);}
  // walking, doors, fights: small pictures nobody looks at. Their shadows may be coarser, everything else is drawn as always. The graphics chip is what these checks wait for
  if(getenv("HD_LOOSE"))engineFree(true);   // every check again with the hero who walks freely
  {const char*q=getenv("HD_Q");static const std::set<std::string> coarse{"walk","doors","pop","bout","monkey","stay","save","cut","wild","loose","folk","lean"};if(q||coarse.count(mode))engineQuality(q?atoi(q):1);}
  if(const char*z=getenv("HD_SHAPE")){int a=0,b=0;if(sscanf(z,"%dx%d",&a,&b)==2&&a>99&&b>99){const int f=getenv("HD_FOLD")?atoi(getenv("HD_FOLD")):0;CH=f?338*(b-f)/b:338;CW=a*338/b;BW=a;BH=b;}}   // pictures in the shape of another screen
  engineCalm(mode=="play"||mode=="steady"||mode=="pace");
  target(TT,TF,CW,CH);target(BT,BF_,BW,BH);const std::string top=OUT;bool each=false;for(int i=1;i<argc;i++)each|=!strcmp(argv[i],"--each");   // --each: every area has a folder of its own
  auto open_=[&]{if(LOG)fclose(LOG);LOG=fopen((OUT+"/log.jsonl").c_str(),"w");return LOG!=nullptr;};if(!each&&!open_()){puts("no output folder");return 1;}
  if(mode=="moves"){std::vector<u32> s;int w=0,h=0;double slow=0;if(!engineMovesOn()){puts("moves: no file with the walking creatures");return 1;}const int bad=engineTestMoves(OUT.empty()?nullptr:&s,&w,&h,&slow);if(s.size()){for(auto&c:s)c=(c&0xff00ff00)|(c&255)<<16|(c>>16&255);std::vector<u32> t(s.size());for(int y=0;y<h;y++)std::copy(&s[y*w],&s[y*w]+w,&t[(h-1-y)*w]);bmp(OUT+"/moves.bmp",w,h,(const u8*)t.data());}printf("moves: not whole %d, slowest %.1f ms\n",bad,slow);engineQuiet();return bad?1:0;}
  if(mode=="play"){if(getenv("HD_START"))engineState(getenv("HD_START"),false);step(0,20);playScene(getenv("HD_PLAY"));engineQuiet();return 0;}
  for(auto&a:parseAreas(areas)){if(each){OUT=top+"/"+std::to_string(a.first)+"."+std::to_string(a.second);if(!open_()){puts("no output folder");return 1;}count_.clear();PHOTO=0;}engineState(start,false);step(0,20);if(!enter(a.first,a.second)){fprintf(LOG,"{\"area\":\"%d.%d\",\"kind\":\"unreachable\",\"text\":\"could not go there\"}\n",a.first,a.second);fflush(LOG);continue;}
    if(mode=="walk"){free_();walkArea(a.first,a.second,frames);}
    else if(mode=="pop"||mode=="pace"){PACE=mode=="pace";free_();popArea(a.first,a.second,frames);}
    else if(mode=="bout"){free_();bout(a.first,a.second,frames);}
    else if(mode=="arena")arenas(a.first,a.second,start);
    else if(mode=="wild")wildLife(a.first,a.second,frames);
    else if(mode=="sizes"){for(int sp=1;sp<412;sp++)if(sp<252||sp>276){float s[3];int n=engineMonSize(sp,s);printf("size %d %.4f %.1f %.1f\n",n,s[0],s[1],s[2]);}break;}
    else if(mode=="edge"){free_();NOTREES=true;edges(a.first,a.second);}
    else if(mode=="steady"){free_();steadyArea(a.first,a.second,frames);}
    else if(mode=="folk"){free_();WATCH=true;looseArea(a.first,a.second,frames);}
    else if(mode=="loose"){free_();looseArea(a.first,a.second,frames);}
    else if(mode=="lean"){free_();leanArea(a.first,a.second);}
    else if(mode=="cut"){free_();cuts(a.first,a.second);}
    else if(mode=="spot")spot(a.first,a.second);
    else if(mode=="doors"){free_();engineModern(getenv("HD_MODERN"));doorsOf(a.first,a.second);}
    else if(mode=="menu"){free_();/* the game's own look: the modern windows differ on purpose, tools/ui.sh shows them */engineModern(getenv("HD_MODERN"));menus(a.first,a.second);}
    else if(mode=="stay"){stay(a.first,a.second);}
    else if(mode=="monkey"){free_();monkey(a.first,a.second,frames,getenv("HD_SEED")?atoi(getenv("HD_SEED")):a.first*100+a.second);}
    else if(mode=="save"){free_();where("before");int n=(int)R1(0x020370f5);(void)n;for(int i=0;i<4;i++)step(8);step(0,40);for(int i=0;i<9;i++){int at=R1(0x020370f4);if(R1(0x020370f6+at)==4)break;for(int j=0;j<4;j++)step(128);step(0,8);}for(int i=0;i<40;i++){step(1,4);step(0,40);if(i>8&&worldOn()&&!locked())break;}step(0,200);where("saved");engineClose();return 0;}
    else if(mode=="look"){   // the whole area from the usual camera, screen by screen, beside the original drawing
      engineSigns(false);free_(500);EngineView v{BW,BH,0,0,(float)BW,(float)BH,1.5f};for(int i=0;i<2;i++){step(0);engineRender(BF_,v,TOD,1,false);}FILE*f=fopen((OUT+"/area.json").c_str(),"w");if(f){engineDumpArea(f);fclose(f);}f=fopen((OUT+"/area.geo").c_str(),"wb");if(f){engineDumpGeo(f);fclose(f);}f=fopen((OUT+"/area.house").c_str(),"w");if(f){engineDumpHouses(f);fclose(f);}FILE*vf=fopen((OUT+"/views.txt").c_str(),"w");
      std::vector<u32> m;int w,h;engineMapPicture(m,w,h);std::vector<u8> q((size_t)w*h*4);for(int y=0;y<h;y++)for(int x=0;x<w;x++){u32 c=m[(size_t)(h-1-y)*w+x];u8*d=&q[((size_t)y*w+x)*4];d[0]=c>>16;d[1]=c>>8;d[2]=c;d[3]=255;}bmp(OUT+"/map.bmp",w,h,q.data());
      int mw=w/16,mh=h/16;u32 s=R4(SB);float hx=S2(s)+.5f,hy=S2(s+2)+.5f;int nx=std::max(1,(int)std::ceil((mw-.4f)/8.8f)),ny=std::max(1,(int)std::ceil((mh-1)/8.f));{int most=getenv("HD_VIEWS")?atoi(getenv("HD_VIEWS")):22;nx=std::min(nx,most);ny=std::min(ny,most);}std::vector<u8> a(BW*BH*4);
      std::map<std::pair<int,int>,std::array<float,3>> stray,back;std::map<u32,std::array<float,5>> feet;for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){float cx=nx==1?mw*.5f:std::min(4.1f,mw*.4f)+(mw-2*std::min(4.1f,mw*.4f))*(float)i/(nx-1),cy=ny==1?mh*.5f:4.5f+(mh-7)*(float)j/(ny-1);enginePan(cx-hx,cy-hy);engineRender(BF_,v,TOD,1,false);glBindFramebuffer(GL_FRAMEBUFFER,BF_);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,BW,BH,GL_BGRA,GL_UNSIGNED_BYTE,a.data());char nm[64];snprintf(nm,64,"/v_%d_%d.bmp",j,i);bmp(OUT+nm,BW,BH,a.data());{std::vector<InspSpr> q;if(engineInspect(BW,BH,q,nullptr))for(auto&t:q)if(t.cls==2||t.cls==5)feet[t.key?t.key:(u32)(t.who+100)]={t.wx,t.up,t.wz,(float)t.w,(float)t.h};}{std::vector<u8> c(a.size());engineNobody(true);engineRender(BF_,v,TOD,1,false);glBindFramebuffer(GL_FRAMEBUFFER,BF_);glReadPixels(0,0,BW,BH,GL_BGRA,GL_UNSIGNED_BYTE,c.data());engineNobody(false);if(c!=a){nm[1]='n';bmp(OUT+nm,BW,BH,c.data());}}engineStray(BW,BH,stray,back);if(vf){float m[16];engineView(m);fprintf(vf,"v_%d_%d",j,i);for(float q:m)fprintf(vf," %g",q);fputc('\n',vf);}}if(vf)fclose(vf);enginePan(0,0);if(FILE*sf=fopen((OUT+"/area.feet").c_str(),"w")){for(auto&q:feet)fprintf(sf,"%x %.3f %.3f %.3f %d %d\n",q.first,q.second[0],q.second[1],q.second[2],(int)q.second[3],(int)q.second[4]);fclose(sf);}if(FILE*sf=fopen((OUT+"/area.back").c_str(),"w")){for(auto&q:back)fprintf(sf,"%d %d %.1f %.1f %d\n",q.first.first,q.first.second,q.second[0]/q.second[2],q.second[1]/q.second[2],(int)q.second[2]);fclose(sf);}if(FILE*sf=fopen((OUT+"/area.stray").c_str(),"w")){for(auto&q:stray)fprintf(sf,"%d %d %.1f %.1f %d\n",q.first.first,q.first.second,q.second[0]/q.second[2],q.second[1]/q.second[2],(int)q.second[2]);fclose(sf);}
      fprintf(LOG,"{\"area\":\"%s\",\"kind\":\"done\",\"frames\":1}\n",areaName().c_str());fflush(LOG);}
    else if(mode=="dump"){free_(300);for(int i=0;i<3;i++){step(0);EngineView v{CW,CH,0,0,(float)CW,(float)CH,1};engineRender(TF,v,TOD,1,false);}FILE*f=fopen((OUT+"/"+areaName()+".json").c_str(),"w");if(f){engineDumpArea(f);fclose(f);}}}
  if(LOG)fclose(LOG);return 0;}

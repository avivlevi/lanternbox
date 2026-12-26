#include <deque>
#include <array>
#include <atomic>
#include <ctime>
#include <memory>
// Personal-use HD diorama renderer: runs the user's own game file and redraws its overworld in 3D. No game data is stored here.
#define GL_SILENCE_DEPRECATION
#include "engine.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <map>
#include <mutex>
#include "jobs.h"
#include <set>
#include <string>
#include <vector>
#include <algorithm>
#include <functional>
extern "C" {
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <mgba/core/serialize.h>
#include <mgba/core/blip_buf.h>
#include <mgba/internal/gba/gba.h>
#include <mgba-util/vfs.h>
#ifdef _WIN32   // words that windows.h takes away from everybody
#undef near
#undef OUT
#undef IN
#undef VOID
#undef IGNORE
#undef TRANSPARENT
#undef OPAQUE
#undef ERROR
#undef far
#undef small
#undef min
#undef max
#endif
}
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
// ---------- math ----------
struct V3{float x,y,z;}; static V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};} static V3 operator-(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};} static V3 operator*(V3 a,float s){return{a.x*s,a.y*s,a.z*s};}
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;} static V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} static V3 norm(V3 a){return a*(1/std::sqrt(dot(a,a)));}
struct M4{float m[16]={0};};
static M4 mul(const M4&a,const M4&b){M4 r;for(int c=0;c<4;c++)for(int i=0;i<4;i++)for(int k=0;k<4;k++)r.m[c*4+i]+=a.m[k*4+i]*b.m[c*4+k];return r;}
static M4 look(V3 e,V3 t){V3 f=norm(t-e),s=norm(cross(f,{0,1,0})),u=cross(s,f);M4 r;float q[16]={s.x,u.x,-f.x,0,s.y,u.y,-f.y,0,s.z,u.z,-f.z,0,-dot(s,e),-dot(u,e),dot(f,e),1};memcpy(r.m,q,64);return r;}
static M4 persp(float fy,float as,float n,float f){M4 r;float t=1/std::tan(fy/2);r.m[0]=t/as;r.m[5]=t;r.m[10]=(f+n)/(n-f);r.m[11]=-1;r.m[14]=2*f*n/(n-f);return r;}
static M4 ortho(float s,float n,float f){M4 r;r.m[0]=1/s;r.m[5]=1/s;r.m[10]=-2/(f-n);r.m[14]=-(f+n)/(f-n);r.m[15]=1;return r;}
static u32 hsh(int x,int y,int s=0){u32 h=x*374761393u+y*668265263u+s*2246822519u;h=(h^(h>>13))*1274126177u;return h^(h>>16);} static float rnd(int x,int y,int s){return(hsh(x,y,s)&0xffff)/65535.f;}
// ---------- game core ----------
static mCore* C; static std::string romPath; static std::vector<color_t> fb(256*160); static mLogger lg; static void quiet(mLogger*,int,mLogLevel,const char*,va_list){}
static u32 r32(u32 a){return C->busRead32(C,a);} static u16 r16(u32 a){return C->busRead16(C,a);} static u8 r8(u32 a){return C->busRead8(C,a);}
static GBA* gba(){return(GBA*)C->board;} static u16 io(u32 a){return gba()->memory.io[a>>1];}
enum{SB1=0x03005008,VMAP=0x03005040,MAPHDR=0x02036DFC,CB2=0x030030F4,CB2_WORLD=0x080565B5,PAL_RAW=0x020371F8,PAL_FADED=0x020375F8};
// ---------- geometry ----------
static long drawnV[2],drawnN[2];   // how many corners and how many calls: 0 shadow, 1 scene
static const bool prof=getenv("HD_PROF")!=nullptr;   // HD_PROF=1 times every stage
struct Vtx{float p[3],n[3],uv[2],c[4];}; typedef std::vector<Vtx> Mesh;   // c.w: 0 tile art, 1 model, 2 water, 3 foliage, 4 character
static std::map<std::string,std::vector<float>> models;
static void loadModel(const std::string& dir,const char* n){FILE* f=fopen((dir+"/"+n+".mesh").c_str(),"rb");if(!f){printf("missing model %s\n",n);return;}u32 c=0;fread(&c,4,1,f);auto&v=models[n];v.resize(c*9);fread(v.data(),4,c*9,f);fclose(f);}
static void putModel(Mesh& o,const std::string& n,V3 at,float s,float rot,float kind,V3 tint={1,1,1},float wide=1){auto mi=models.find(n);if(mi==models.end())return;auto&v=mi->second;float c=cos(rot),d=sin(rot);for(size_t i=0;i+8<v.size();i+=9){float q[9];memcpy(q,&v[i],36);q[0]*=wide;o.push_back({{at.x+s*(q[0]*c+q[2]*d),at.y+s*q[1],at.z+s*(-q[0]*d+q[2]*c)},{q[3]*c+q[5]*d,q[4],-q[3]*d+q[5]*c},{at.x+at.z,q[1]*s},{q[6]*tint.x,q[7]*tint.y,q[8]*tint.z,kind}});}}
static const float AW=512,AH=1536;
struct UV{float u0,v0,u1,v1;}; static UV cellUV(int m,int var){float x=(m%32)*16,y=(m/32)*16+var*512;return{(x+.02f)/AW,(y+.02f)/AH,(x+15.98f)/AW,(y+15.98f)/AH};}
static void quad(Mesh& o,V3 a,V3 b,V3 c,V3 d,UV t,float kind=0,float shade=1){V3 n=norm(cross(b-a,d-a));Vtx q[4];V3 p[4]={a,b,c,d};float u[4]={t.u0,t.u1,t.u1,t.u0},v[4]={t.v1,t.v1,t.v0,t.v0};for(int i=0;i<4;i++)q[i]={{p[i].x,p[i].y,p[i].z},{n.x,n.y,n.z},{u[i],v[i]},{shade,shade,shade,kind}};int k[6]={0,1,2,0,2,3};for(int i:k)o.push_back(q[i]);}
// a figure (kind 4) that stands at p: every corner knows the way from there, so the whole figure takes the light of that one place
static void standAt(Mesh& o,size_t from,V3 p){for(size_t i=from;i<o.size();i++)for(int k=0;k<3;k++)o[i].n[k]=o[i].p[k]-(&p.x)[k];}
static void blade(Mesh& o,float x,float y,float z,float h,float w,float a,float lean,float r){float cx=cos(a)*w*.5f,cz=sin(a)*w*.5f,lx=-sin(a)*lean+cos(a)*lean*.4f,lz=cos(a)*lean;V3 p[5]={{x-cx,y,z-cz},{x+cx,y,z+cz},{x-cx*.72f+lx*.35f,y+h*.55f,z-cz*.72f+lz*.35f},{x+cx*.72f+lx*.35f,y+h*.55f,z+cz*.72f+lz*.35f},{x+lx,y+h,z+lz}};float t[5]={0,0,.55f,.55f,1};int tall=h>.3f;int ia[9]={0,1,3,0,3,2,2,3,4},ib[3]={0,1,4};int n=tall?9:3;for(int i=0;i<n;i++){int k=tall?ia[i]:ib[i];o.push_back({{p[k].x,p[k].y,p[k].z},{0,1,0},{h,t[k]},{x,z,r,8}});}}
static void tuft(Mesh& o,float x,float y,float z,int n,float h,float spread,int seed){for(int i=0;i<n;i++){float a=rnd(seed,i,31)*6.283f,d=std::sqrt(rnd(seed,i,32))*spread;blade(o,x+cos(a)*d,y,z+sin(a)*d,h*(.65f+.7f*rnd(seed,i,33)),.05f+.035f*rnd(seed,i,34)+h*.05f,rnd(seed,i,35)*3.14f,h*(.25f+.5f*rnd(seed,i,36))*(rnd(seed,i,37)<.5f?-1:1),rnd(seed,i,38));}}
static float wob(float x,int s){float i=std::floor(x),f=x-i;f=f*f*(3-2*f);return rnd((int)i,s,71)*(1-f)+rnd((int)i+1,s,71)*f;}
static int mapW,mapH; static u32 curLayout,curTs1,curTs2; static int EXT=16;static std::vector<u16> grid;static bool indoor;static std::vector<u8> lastKind;static std::vector<short> lastBase;static std::vector<float> elev;static u32 pal[512];   // copies of what the rest needs of the area the hero stands in
static float panX,panZ;
// ---------- live textures ----------
static u32 rgb(u16 c){u32 r=c&31,g=c>>5&31,b=c>>10&31;return 0xff000000|(b<<3|b>>2)<<16|(g<<3|g>>2)<<8|(r<<3|r>>2);}
static const float SPRH=2048;/* the sheet: 512 x 512 for the game's own small pictures, below it a field of 128 x 128 for each creature that walks (steps.h), and from 1408 on the small pictures of the wild ones (slotTop) */static bool slotsLost=false;static GLuint spriteTex,hudTex,frameTex,dynVao,dynVbo; static std::vector<u32> sprites(512*512),hud(240*160);
static void tile8(u32* dst,int stride,const u8* t,const u32* p,bool hf,bool vf){for(int y=0;y<8;y++)for(int x=0;x<8;x++){int sx=hf?7-x:x,sy=vf?7-y:y;int v=t[sy*4+sx/2]>>(4*(sx&1))&15;if(v)dst[y*stride+x]=p[v];}}
#include "look.h"
#include "bodies.h"
#include "pack.h"
#include "world.h"
static const u8* winCtl=nullptr;   // in a fight: which layers may show at each dot (the shape of a creature cuts the waves of a changed strength)
static void drawLayer(int n){u16 dc=io(0),bg=io(8+2*n);if(!(dc>>(8+n)&1)||(bg>>7&1))return;const u8* vr=(u8*)gba()->video.vram;const u8* ch=vr+(bg>>2&3)*0x4000;const u16* mp=(u16*)(vr+(bg>>8&31)*0x800);int sz=bg>>14,W=sz&1?511:255,H=sz&2?511:255,sx=io(0x10+4*n)&511,sy=io(0x12+4*n)&511;u16 bl=io(0x50);u32 al=(bl>>6&3)==1&&(bl>>n&1)?std::min(255,(io(0x52)&31)*16):255;if(!al)return;
  for(int y=0;y<160;y++)for(int x=0;x<240;x++){if(winCtl&&!(winCtl[y*240+x]>>n&1))continue;int X=(x+sx)&W,Y=(y+sy)&H,sb=(X>>8)+(Y>>8)*(sz==3?2:1);u16 e=mp[sb*1024+((Y&255)>>3)*32+((X&255)>>3)];int px=X&7,py=Y&7;if(e>>10&1)px=7-px;if(e>>11&1)py=7-py;u32 a=(bg>>2&3)*0x4000+(e&1023)*32+py*4+px/2;if(a>=0x10000)continue;int v=vr[a]>>(4*(px&1))&15;if(v)hud[y*240+x]=(pal[(e>>12)*16+v]&0xffffff)|al<<24;}}
static bool signs=true;void engineSigns(bool on){signs=on;}
static void updateHud(){std::fill(hud.begin(),hud.end(),0);if(signs)drawLayer(0);}
static const int OW[3][4]={{8,16,32,64},{16,32,32,64},{8,8,16,32}},OHH[3][4]={{8,16,32,64},{8,8,16,32},{16,32,32,64}};
static float fogAmt=0;   // how thick the game's own fog is right now (0..1)
enum{S_DROP,S_FLAT,S_STAND,S_BUBBLE,S_MIRROR,S_CHAR,S_FOG};struct Spr{int x,y,w,h,slot;float base;int id=-1,who=-1;float up=0,wx=0,wz=0;int cls=S_STAND,hop=0;u32 key=0;float dx=0,dy=0,sink=0;}; static std::vector<Spr> sprs;   // id: the game's sprite, who: its map character (-1 = an effect), up/wx/wz: where it was drawn in 3D
// The picture on screen was laid out from the sprite table as it stood one frame earlier, so that one is kept.
struct GSpr{int x,y,w,h,tile,y2;u32 cb,tpl;bool used;};static GSpr gspr[64],gold[64];static int gwho[64];
static void readSprites(){memcpy(gold,gspr,sizeof gspr);const u8* w=(u8*)gba()->memory.wram;auto s16=[&](u32 a){return (int)*(int16_t*)(w+(a&0x3ffff));};int ox=s16(0x02021bc8),oy=s16(0x02021bca);for(int i=0;i<64;i++){u32 a=0x0202063c+0x44*i;GSpr&g=gspr[i];u8 f=w[(a+0x3e)&0x3ffff];g.used=(f&1)&&!(f&4);int cx=(int8_t)w[(a+0x28)&0x3ffff],cy=(int8_t)w[(a+0x29)&0x3ffff];g.y2=s16(a+0x26);g.w=-2*cx;g.h=-2*cy;g.x=s16(a+0x20)+s16(a+0x24)+cx+(f&2?ox:0);g.y=s16(a+0x22)+g.y2+cy+(f&2?oy:0);g.tile=s16(a+4)&1023;g.cb=*(u32*)(w+((a+0x1c)&0x3ffff))&~1u;g.tpl=*(u32*)(w+((a+0x14)&0x3ffff));gwho[i]=-1;}
  for(int i=0;i<16;i++){u32 o=0x02036E38+0x24*i;if(w[o&0x3ffff]&1){int q=w[(o+4)&0x3ffff];if(q<64)gwho[q]=i;}}}
static int ownerOf(int x,int y,int w,int h,int tile,const GSpr*tab=gspr){int best=-1,bd=99;for(int i=0;i<64;i++){const GSpr&g=tab[i];if(!g.used||x<g.x||y<g.y||x+w>g.x+g.w||y+h>g.y+g.h||tile<g.tile||tile>=g.tile+std::max(1,g.w*g.h/64))continue;int d=std::abs(x-g.x)+std::abs(y-g.y);if(d<bd){bd=d;best=i;}}return best;}
// What an effect picture is: a shadow or a tuft over the feet (we have our own), something drawn on the ground, a bubble over a head, a mirror image in water, or a thing that stands.
static int classOf(int id){const GSpr&g=gspr[id];switch(g.cb){case 0x080db280:case 0x080db3ec:case 0x080db69c:case 0x080db8ac:case 0x080dc2fc:return S_DROP;case 0x080dbafc:return S_FLAT;case 0x080dcd1c:return g.tpl==0x083a5b74?S_STAND:S_FLAT;case 0x080826a8:return S_BUBBLE;case 0x080daf50:return S_MIRROR;case 0x0807caec:case 0x0807d29c:return S_FOG;}return g.tpl==0x083a5604?S_FLAT:g.tpl==0x083a5c34?S_DROP:S_STAND;}
// Pictures the game lays over everything: a creature or a fossil in its own window, the arrows of a list. They are part of the hud, but the modern look needs them by themselves: it wipes the window under them.
static std::vector<u32> hudPics(240*160);
static bool heroJumps();   // the original's hero goes down a ledge, unseen behind ours
static void updateSprites(){
  std::fill(hudPics.begin(),hudPics.end(),0);
  bool fog=false;sprs.clear();std::fill(sprites.begin(),sprites.end(),0);const u16* o=(u16*)&gba()->video.oam;const u8* vr=(u8*)gba()->video.vram+0x10000;
  for(int i=0;i<128&&sprs.size()<64;i++){u16 a=o[i*4],b=o[i*4+1],c=o[i*4+2];if((a>>8&3)==2||(a>>14)==3||(a>>13&1))continue;int w=OW[a>>14][b>>14],h=OHH[a>>14][b>>14],x=b&511,y=a&255;if(x>=256)x-=512;if(y>=160)y-=256;bool aff=a>>8&1,twice=aff&&(a>>9&1);if(twice){x+=w/2;y+=h/2;}if(x<=-w||x>=240||y<=-h||y>=160)continue;
    int pr=c>>10&3,n=c&1023;const u32* p=pal+256+(c>>12)*16;bool hf=!aff&&(b>>12&1),vf=!aff&&(b>>13&1);
    int id=ownerOf(x,y,w,h,n);const GSpr*tab=gspr;if(id<0){id=ownerOf(x,y,w,h,n,tab=gold);}if(id<0&&heroJumps()){const int q=r8(0x02036E38+0x24*r8(0x02037078+5)+4)&63;if(w==gspr[q].w&&h==gspr[q].h&&n==gspr[q].tile&&std::abs(x-gspr[q].x)<9)id=q,tab=gspr;}/* its jump is hurried, so its picture is a few dots away from where it is said to be */int who=id<0?-1:gwho[id];if(who>=0&&pr==0)pr=1;   // a character high up on a bridge is still a character, not a label
    int cls=id<0?S_STAND:who>=0?S_CHAR:classOf(id);if(id<0&&(a>>10&3)==1&&w==64&&h==64)cls=S_FOG;if(cls==S_FOG){fog=true;continue;}   // twenty big pictures of mist over the whole screen: the last shader draws the mist, as thick as the game blends it
    if(cls==S_DROP)continue;
    int slot=(int)sprs.size();u32* d=pr==0?nullptr:&sprites[(slot/8)*64*512+(slot%8)*64];
    for(int ty=0;ty<h/8;ty++)for(int tx=0;tx<w/8;tx++){int t=(n+ty*(w/8)+tx)&1023;int dx=(hf?w/8-1-tx:tx)*8,dy=(vf?h/8-1-ty:ty)*8;
      if(d)tile8(d+dy*512+dx,512,vr+t*32,p,hf,vf);else for(int yy=0;yy<8;yy++)for(int xx=0;xx<8;xx++){int sx=hf?7-xx:xx,sy=vf?7-yy:yy;int v=vr[t*32+sy*4+sx/2]>>(4*(sx&1))&15,X=x+dx+xx,Y=y+dy+yy;if(v&&X>=0&&Y>=0&&X<240&&Y<160)hud[Y*240+X]=hudPics[Y*240+X]=p[v];}}
    if(!d)continue;Spr q{x,y,w,h,slot,0};q.id=id;q.who=who;q.cls=cls;
    if(who>=0){const GSpr&g=tab[id];q.base=g.y+g.h-(y+h);q.hop=-g.y2;}   // a piece of a bigger picture keeps its place in it; a hop is height, not distance
    // dots of a character that the original itself covers (a roof, a counter) are marked, all others may shine through whatever hides them from our camera
    {const u16* hw=(const u16*)gba()->video.palette+256+(c>>12)*16;static u8 see[4096];int on=0,yes=0;for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){u8&k=see[yy*w+xx];k=0;if(!(d[yy*512+xx]>>24)||who<0)continue;int X=x+xx,Y=y+yy;if(X<0||Y<0||X>=240||Y>=160){k=2;continue;}int sx=hf?w-1-xx:xx,sy=vf?h-1-yy:yy,t=(n+(sy>>3)*(w/8)+(sx>>3))&1023;u16 e=hw[vr[t*32+(sy&7)*4+((sx&7)>>1)]>>(4*(sx&1))&15];u32 f=((u32*)fb.data())[Y*256+X];k=(f>>3&31)==(e&31u)&&(f>>11&31)==(e>>5&31u)&&(f>>19&31)==(e>>10&31u);on++;yes+=k;}
      bool most=yes*2>=on;for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){u32&k=d[yy*512+xx];if(k>>24&&!(see[yy*w+xx]==1||(see[yy*w+xx]==2&&most)))k=(k&0xffffff)|200u<<24;}}
    sprs.push_back(q);}
  fogAmt=fog?std::min(1.f,(io(0x52)&31)/16.f):0;
  for(auto&s:sprs)if(s.cls==S_BUBBLE){const Spr*u=nullptr;for(auto&t:sprs)if(t.cls==S_CHAR&&abs(s.x+s.w/2-t.x-t.w/2)<=6&&t.y>s.y&&t.y<s.y+36&&(!u||t.y<u->y))u=&t;if(u){s.base=u->y+u->h+u->base-(s.y+s.h);s.hop=u->hop;}}
}
static void sendSprites(){if(sprs.empty())return;glBindTexture(GL_TEXTURE_2D,spriteTex);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,512,((int)sprs.size()+7)/8*64,GL_RGBA,GL_UNSIGNED_BYTE,sprites.data());}
// ---------- shaders ----------
static GLuint prog(const char* vs,const char* fs,const char* lib="",const char* def=""){GLuint p=glCreateProgram();const char* s[2]={vs,fs};for(int i=0;i<2;i++){GLuint h=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char* src[4]={SHADER_HEAD,def,i?lib:"",s[i]};glShaderSource(h,4,src,0);glCompileShader(h);GLint ok;glGetShaderiv(h,GL_COMPILE_STATUS,&ok);if(!ok){char b[2048];glGetShaderInfoLog(h,2048,0,b);printf("shader: %s\n",b);exit(1);}glAttachShader(p,h);}glLinkProgram(p);return p;}
static const char* WVS=R"(layout(location=0)in vec3 p;layout(location=1)in vec3 n;layout(location=2)in vec2 t;layout(location=3)in vec4 c;uniform mat4 vp,lvp;uniform float time;uniform int pass;uniform vec3 eye;uniform vec4 hero,off;uniform vec4 low[6];uniform int lowN;uniform vec2 jit;out vec3 wp,wn;out vec2 uv;out vec4 col;out vec4 lp;
#ifdef GROUND
uniform vec4 ring;uniform float open,high;uniform vec4 put,turn;uniform vec3 dye;out float folded;vec3 spun(vec3 v){return v+2.*cross(turn.xyz,cross(turn.xyz,v)+turn.w*v);}
#endif
void main(){vec3 q=p+vec3(off.x,0.,off.y),m=n;
#ifdef GROUND
if(put.w!=0.){vec3 z=vec3(sign(put.w),high,1.);q=spun(p*z)*abs(put.w)+put.xyz;m=normalize(spun(n/z));}
#endif
if(c.a>2.5&&c.a<3.5){for(int i=0;i<lowN;i++){float m=length(q.xz-low[i].xy-vec2(0.,.15));if(low[i].w>0.&&q.y<1.1&&m<low[i].z)q.y*=1.-.85*low[i].w*min(1.,(1.-m/low[i].z)*3.);}/* flowers bend away from a fight, too */float s=max(t.y,0.)*.028;q.x+=sin(time*1.4+t.x*.7)*s;q.z+=cos(time*1.1+t.x)*s*.6;}if(c.a>7.5&&c.a<8.5){float b=t.y*t.y;vec2 r=c.xy+off.xy,G=r+off.zw;float g=sin(dot(G,vec2(.55,.32))+time*1.5)*.6+sin(G.x*2.3+G.y*1.1+time*2.9)*.25;q.xz+=vec2(1.,.35)*g*b*t.x*.28;vec2 d=r-hero.xy;float l=length(d);if(l<hero.z){q.xz+=d/max(l,.05)*(1.-l/hero.z)*b*t.x*.75;q.y-=(1.-l/hero.z)*b*t.x*.35;}for(int i=0;i<lowN;i++){vec2 e=r-low[i].xy;float m=length(e);if(m<low[i].z&&low[i].w<0.){float k=1.-m/low[i].z;q.xz-=vec2(sin(time*17.+r.x*9.),cos(time*13.+r.y*7.)*.5)*k*b*t.x*.30*low[i].w;}else if(m<low[i].z){float k=1.-m/low[i].z;k=min(1.,k*2.2);q.xz+=e/max(m,.05)*k*b*t.x*.30*low[i].w;q.y-=k*t.y*t.x*.86*low[i].w;}}}
#ifdef GROUND
folded=0.;if(open>0.&&c.a!=6.){   // the ground of a fight opens: whatever stands on it folds flat, from the middle outwards, and what is in front of it is cut low
vec2 e=max(ring.xy-q.xz,q.xz-ring.zw);float d=max(e.x,e.y),far=length(q.xz-(ring.xy+ring.zw)*.5),k=(1.-smoothstep(.03,.35,d))*smoothstep(0.,1.6,open*10.-far);
folded=k;q.y=mix(q.y,min(q.y,0.)-.05,k);if(q.z>ring.w&&e.x<1.5)q.y=mix(q.y,min(q.y,.25+(q.z-ring.w)*.8),smoothstep(.3,1.,open));}
#endif
wp=q;wn=m;uv=t;col=c;
#ifdef GROUND
if(put.w!=0.)col.rgb*=dye;
#endif
if(c.a>7.5&&c.a<8.5)col.xy+=off.xy+off.zw;bool man=c.a>3.5&&c.a<4.5;lp=lvp*vec4(man?q-n:q+m*.03,1);/* a figure is lit as one, by the light where it stands: its n is the way from its feet to this corner */gl_Position=(pass==1?lvp:vp)*vec4(q,1);if(pass!=1&&!man)gl_Position.xy+=jit*gl_Position.w;if(pass==3){vec4 f=vp*vec4(q+normalize(eye-q)*.012,1);gl_Position.z=f.z/f.w*gl_Position.w;}})";
static const char* SFS=R"(in vec3 wp,wn;in vec2 uv;in vec4 col;in vec4 lp;uniform sampler2D atlas,spr;out vec4 o;
#ifdef GROUND
in float folded;uniform vec4 ring,pit;uniform float open;
#endif
void main(){
#ifdef GROUND
if(pit.z>pit.x&&wp.x>pit.x&&wp.x<pit.z&&wp.z>pit.y&&wp.z<pit.w)discard;if(folded>.01&&wp.y>.03)discard;if(open>0.&&wp.y>.012&&wp.x>ring.x+.02&&wp.x<ring.z-.02&&wp.z>ring.y+.02&&wp.z<ring.w-.02&&open*10.-length(wp.xz-(ring.xy+ring.zw)*.5)>1.7)discard;
#endif
int k=int(col.a+.5);if(k==6||k==10||k==13||k==14)discard;if(k==4){if(texture(spr,uv).a<.5)discard;}else if(k==0||k==2||k==5||k==7){if(texture(atlas,uv).a<.5)discard;}o=vec4(1);})";
// Noise painted once into textures (it repeats every 128 squares for the meadow, 64 for the clouds)
static const char* NFS=R"(in vec2 uv;uniform int what;out vec4 o;float h(vec3 p){return fract(sin(dot(p,vec3(12.98,78.23,37.71)))*43758.54);}
float vn(vec2 p,float r){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);float a=h(vec3(mod(i,r),1.)),b=h(vec3(mod(i+vec2(1,0),r),1.)),c=h(vec3(mod(i+vec2(0,1),r),1.)),d=h(vec3(mod(i+vec2(1,1),r),1.));return mix(mix(a,b,f.x),mix(c,d,f.x),f.y);}
vec3 meadow(vec2 p){float a=vn(p*.3125,40.),b=vn(p*1.3515625+7.,173.),c=vn(p*5.+3.,640.);vec3 g=mix(vec3(.25,.44,.19),vec3(.52,.67,.27),clamp(a*.62+b*.46-.06,0.,1.));g=mix(g,vec3(.60,.66,.30),smoothstep(.66,.9,vn(p*.703125+21.,90.))*.45);return g*(.90+.18*c);}
void main(){o=what==0?vec4(meadow(floor(uv*2048.)/16.),1):vec4(vn(uv*64.,64.));})";
static const char* WFS=R"(in vec3 wp,wn;in vec2 uv;in vec4 col;in vec4 lp;uniform sampler2D atlas,spr;uniform sampler2DShadow shadow;uniform vec3 sun,sunCol,sky,gnd,eye;uniform float time,glow,dapple;uniform vec4 lampPos[8];uniform vec3 lampCol[8];uniform float lampAmt;uniform vec4 room;uniform vec4 beam[4];uniform int beamN;uniform vec4 off;uniform float cloud;uniform vec4 hole[3];uniform vec2 scr;uniform int lampN;uniform vec4 feet[12];uniform int feetN;uniform int pass;uniform float roll,wide,least;out vec4 o;
#ifdef GROUND
in float folded;uniform vec4 ring,pit;uniform float dark,open;
#endif
float h(vec3 p){return fract(sin(dot(p,vec3(12.98,78.23,37.71)))*43758.54);}
bool glass(vec3 q){return q.b-q.r>.16&&q.b>.58&&q.g>q.r+.04;}
// the dot of the drawing d dots away, as long as it lies in the same square of the drawing; otherwise the dot itself
vec3 dotAt(sampler2D t,vec2 u,vec2 d){vec2 z=vec2(512.,1536.),a=floor(u*z),b=a+d;if(floor(a/16.)!=floor(b/16.))b=a;return texture(t,(b+.5)/z).rgb;}
uniform sampler2D mead,cln;uniform sampler2DShadow dsh;float vn(vec2 p){return texture(cln,p/64.).r;}vec3 meadow(vec2 p){return texture(mead,p/128.).rgb;}
void main(){
#ifdef GROUND
if(pit.z>pit.x&&wp.x>pit.x&&wp.x<pit.z&&wp.z>pit.y&&wp.z<pit.w)discard;
if(open>0.&&wp.y>.012&&wp.x>ring.x+.02&&wp.x<ring.z-.02&&wp.z>ring.y+.02&&wp.z<ring.w-.02&&open*10.-length(wp.xz-(ring.xy+ring.zw)*.5)>1.7)discard;   // a face half folded away leaves a splinter
#endif
vec3 a;int k=int(col.a+.5);if(k==4){vec4 t=texture(spr,uv);if(t.a<(pass==3?.9:.5))discard;a=t.rgb*col.rgb;if(pass==3){float b=fract(52.98*fract(dot(floor(gl_FragCoord.xy*.5),vec2(.0671,.00584)))+roll);if(b>.62)discard;o=vec4(pow(a,vec3(2.2))*.85,1);return;}}else if(pass==3)discard;else 
#ifdef GROUND
if(k==12){o=vec4(col.rgb,1);return;}else 
#endif
if(k==1||k==3||k==15)a=col.rgb;else if(k==16)a=vec3(.05,.07,.10);else if(k==8){vec3 m=meadow(col.xy);a=mix(m*.74,m*1.16+vec3(.09,.10,.01),uv.y)*(.90+.22*col.z);}else if(k==9)a=meadow(wp.xz+off.zw);else{vec4 t=texture(atlas,uv);if(t.a<.5&&k!=13&&k!=14)discard;a=t.rgb*col.rgb;if((look&2)>0&&inside==1&&(k==0||k==11)&&wp.y<.02&&max(t.r,max(t.g,t.b))<.01)discard;if(k==13)t=vec4(1);if(k==7){float gm=smoothstep(.03,.09,min(t.g-t.r,(t.g-t.b)*1.7));float lu=dot(t.rgb,vec3(.3,.59,.11));a=mix(a,col.rgb*meadow(wp.xz+off.zw)*(1.+.42*smoothstep(.74,.90,lu)-.10*smoothstep(.62,.45,lu)),gm);}}
if(k==10){vec2 q=uv*2.-1.;float f=max(0.,1.-dot(q,q));if(f<.02)discard;o=vec4(col.rgb*(.35+f),1);return;}
if(pass==0&&hole[0].w>0.&&wp.y>.30&&k!=4&&k!=8&&!((k==9||k==1)&&wn.y>.99&&wp.y<1.45)){float d=9.;for(int i=0;i<3;i++)if(hole[i].w>0.&&wp.z+.18*wp.y>hole[i].z+.06)d=min(d,length((gl_FragCoord.xy/scr-hole[i].xy)*vec2(scr.x/scr.y,1.))/hole[i].w);float b=fract(52.98*fract(dot(floor(gl_FragCoord.xy*.5),vec2(.0671,.00584)))+roll);if(d<.62+.38*b)discard;}
if(k==14){vec2 e=max(abs(wp.xz-room.xy)-room.zw,vec2(0.));float q=length(e);o=vec4(vec3(.034,.030,.040)*exp(-q*.42)*smoothstep(room.y-room.w-1.,room.y+room.w*.2,wp.z),1);return;}
if(k==6){float u=clamp(wp.y/15.,0.,1.);o=vec4(mix(sky*1.9+sunCol*.22,sky*1.05+vec3(.0,.03,.10)*sunCol.b,sqrt(u)),1);return;}
vec3 N=k==4?vec3(0.,.503,.864):normalize(wn);if(!gl_FrontFacing&&k!=4&&k!=8)N=-N;if(k==1||k==3){float r=h(floor((wp+vec3(off.z,0.,off.w))*12.));a*=.95+.10*r;a=max(a,vec3(.03));}
a=pow(a,vec3(2.2));vec3 s=lp.xyz/lp.w*.5+.5;vec2 e2=vec2(.00042,-.00042);float zz=s.z-.0011,sh;if(k==4){/* from sun to shade step by step, and in the shade still easy to see: a figure that goes dark at once seems to flash */sh=0.;for(int i=0;i<12;i++){float t=float(i)*2.39996;sh+=texture(shadow,vec3(s.xy+vec2(cos(t),sin(t))*sqrt((float(i)+.5)/12.)*wide,zz-.0015));}sh=mix(least,1.,sh/12.);}else{sh=(texture(shadow,vec3(s.xy+e2.xx,zz))+texture(shadow,vec3(s.xy+e2.xy,zz))+texture(shadow,vec3(s.xy+e2.yx,zz))+texture(shadow,vec3(s.xy+e2.yy,zz)))*.25;if(sh>0.){float d2=(texture(dsh,vec3(s.xy+e2.xx,zz))+texture(dsh,vec3(s.xy+e2.xy,zz))+texture(dsh,vec3(s.xy+e2.yx,zz))+texture(dsh,vec3(s.xy+e2.yy,zz)))*.25;sh=min(sh,d2);}}if(s.x<0.||s.x>1.||s.y<0.||s.y>1.||k==11)sh=1.;
float d=k==4?.85:max(dot(N,sun),0.);if(k==3)d=d*.8+.12;vec3 amb=mix(gnd,sky,N.y*.5+.5);if(dapple>0.){vec2 q=(wp.xz+off.zw)*.55+wp.y*.3;float n=sin(q.x*2.1+sin(q.y*1.7+time*.15))*sin(q.y*2.3+sin(q.x*1.9))+.5*sin(q.x*5.3+q.y*4.1+time*.2);sh*=mix(1.,smoothstep(-.35,.75,n)*1.5+.12,dapple);}
vec3 L=vec3(0);for(int i=0;i<lampN;i++){vec3 v=lampPos[i].xyz-wp;float q=dot(v,v);if(q>=30.)continue;/* its light ends there */float nd=k==4?((look&1)>0&&lampCol[i].r>4.?.22:.8):max(dot(N,v/sqrt(q)),0.)*.8+.2;L+=lampCol[i]*nd/(1.+q*.62)*smoothstep(30.,8.,q)*lampPos[i].w;}
if(wp.y<.8&&(k==0||k==1||k==7||k==8||k==9)){float s=1.;for(int i=0;i<feetN;i++){vec2 v=(wp.xz-feet[i].xy)*vec2(1.,1.5);s*=1.-.52*smoothstep(feet[i].z,.05,length(v))*smoothstep(.8,.0,wp.y);}amb*=s;sh*=mix(1.,s,.7);}
if(k==8){amb*=mix(.62,1.12,uv.y);d*=mix(.55,1.1,uv.y);}
if(cloud>0.)sh*=mix(1.,.52,cloud*smoothstep(.52,.72,vn((wp.xz+off.zw)*.085+vec2(time*.035,time*.018))*.7+vn((wp.xz+off.zw)*.21+vec2(time*.05,0.))*.3));

#ifdef GROUND
amb*=1.-dark*(k==4?.55:1.);d*=1.-dark*(k==4?.55:1.);
#endif
if((look&1)>0&&inside==1){   // a room: darker towards its walls, daylight falls in through doors and windows
 vec2 e=abs(wp.xz-room.xy)/room.zw;float far=max(e.x,e.y);float k2=mix(1.,.42,smoothstep(.30,1.08,far));amb*=k2;sh*=mix(1.,k2,.6);
 float up=wp.y*.45;for(int i=0;i<beamN;i++){vec4 m=beam[i];float dir=sign(m.w),len=abs(m.w);float t=(wp.z+up*dir-m.y)*dir/len;if(t<=-.02||t>=1.)continue;/* outside it is dark, and the lines below would divide nothing by nothing */vec2 q=vec2((wp.x-m.x-t*len*.22)/(m.z*(1.+t*.35)),t);
  float w=step(-.03,(wp.z-m.y)*dir)*smoothstep(1.08,.90-.25*t,abs(q.x))*smoothstep(-.02,.05,q.y)*smoothstep(1.,.25,q.y);if(dir>0.)w*=mix(1.,.35,smoothstep(.10,.05,abs(q.x))+smoothstep(.05,.02,abs(q.y-.42)));L+=vec3(1.55,1.20,.74)*w*max(k==4?.55:N.y,.25)*((look&64)>0?1.15:1.5);}}
if((look&8)>0&&k==5){float low=smoothstep(.0,.42,wp.y);amb*=mix(.60,1.,low);d*=mix(.80,1.,low);}
if(k==15){vec2 q=vec2(wp.x+off.z,wp.y);float u=fract((q.x*.9+q.y*.8)*.62);a=mix(vec3(.06,.17,.32),vec3(.22,.54,.80),smoothstep(.2,1.6,wp.y))+vec3(.30,.42,.50)*(smoothstep(.40,.43,u)*smoothstep(.58,.55,u)+.6*smoothstep(.64,.66,u)*smoothstep(.71,.69,u));}
vec3 li=amb+sunCol*d*sh+L*lampAmt*1.35;if(k==4&&(look&64)>0){float m=max(li.r,max(li.g,li.b));li*=min(1.,(.80+.20*min(m,1.6)/1.6)/max(m,.001))*mix(1.,.97,step(1.,m));}/* a person takes the colour of the light, never more brightness than the drawing has */vec3 c=a*li;float mat_=k==4?0.:1.;
if((look&8)>0&&k==5&&abs(N.y)<.2){vec3 q=texture(atlas,uv).rgb;   // glass lies deeper than the wall: the frame throws a shadow on it from above and from the side of the sun, the sill below catches light
 if(glass(q)){float dk=1.;if(!glass(dotAt(atlas,uv,vec2(0,-1))))dk=.42;else if(!glass(dotAt(atlas,uv,vec2(0,-2))))dk=.66;if(!glass(dotAt(atlas,uv,vec2(-1,0))))dk=min(dk,.55);c*=dk;float s=col.a>5.2?0.:fract((wp.x*.9+wp.y*.8+off.z)*.42);c+=vec3(.55,.66,.75)*(smoothstep(.40,.46,s)*smoothstep(.60,.54,s)+.5*smoothstep(.66,.69,s)*smoothstep(.76,.73,s))*dk*(.25+.75*sunCol.r)*.34*smoothstep(.22,.30,wp.y);}
 else if(glass(dotAt(atlas,uv,vec2(0,-1))))c*=1.32;}
if((look&16)>0&&k==0&&inside==1&&N.y>.9&&abs(wp.y)<.03){float hi=max(a.r,max(a.g,a.b)),lo=min(a.r,min(a.g,a.b));mat_=(hi-lo)<.55*hi+.02?2.:1.;}
if((look&1)>0&&inside==1&&k!=4)c*=1.-.42*smoothstep(1.1,2.9,wp.y);
if(k==4){float e=1.-texture(spr,uv+vec2(sun.x<0.?-1.:1.,-1.)/vec2(512.,2048.)).a;c+=e*sunCol*a*((look&64)>0?.12:.34)*sh+e*sky*.10;}if(k==1&&col.r>1.5)c=vec3(1.,.80,.52)*(.55+glow*3.4);
if(k==15){c+=sky*.16;c=mix(c,vec3(2.0,1.15,.45)*(.7+.3*sin(floor(wp.x+off.z)*7.)),clamp(glow*.85,0.,1.));}
if(k==5&&glow>0.&&abs(N.y)<.2&&wp.y>.15){vec3 q=texture(atlas,uv).rgb;float w=smoothstep(.12,.3,q.b-q.r)*step(.6,q.b);c+=vec3(2.3,1.25,.42)*w*glow*(.75+.25*q.g);}
if(k==2){vec2 g=floor((wp.xz+off.zw)*16.)/16.;float w=sin(g.x*5.+time*1.3+sin(g.y*3.+time))*sin(g.y*7.-time*.9);c=mix(c,sky*.55,.22)+sunCol*sh*.55*smoothstep(.86,.98,w);}
if((look&128)>0&&k==2&&inside==0){   // deep blue far out, clear and green at the shore (col.r: 0 beside land), waves in dots of the drawing's size
 vec2 w=wp.xz+off.zw;vec2 g=floor(w*16.)/16.;float dp=smoothstep(0.,1.,col.r);
 float n1=vn(g*1.1+vec2(time*.22,time*.10)),n2=vn(g*2.3-vec2(time*.17,time*.26)+9.),n3=vn(g*vec2(1.6,4.6)+vec2(time*.4,-time*.15)+31.);
 vec3 deep=vec3(.010,.085,.21),mid=vec3(.02,.24,.36),shore=vec3(.07,.33,.33);vec3 b=mix(shore,mix(mid,deep,smoothstep(.45,1.,dp)),smoothstep(.0,.55,dp));
 float ridge=1.-abs(n1+n2-1.)*2.;b*=.80+.45*smoothstep(.35,.95,n3);
 b+=vec3(.05,.17,.18)*smoothstep(.90,.97,ridge)*mix(1.,.25,dp);                                  // light that dances on the ground
 float sp=smoothstep(.90,.96,n2*.55+n3*.6)*step(.45,h(vec3(g*16.,3.)));c=b*(amb*1.5+sunCol*(.30+.55*sh));c+=sunCol*sh*sp*.6;
 float edge=col.r+.10*(n1-.5)+.05*sin(time*.9+g.x*1.3+g.y);c=mix(c,vec3(.74,.86,.90)*(amb*1.1+sunCol*(.10+.36*sh)),clamp((1.-smoothstep(.06,.09,edge))*step(.42,n2+.25*n1)+(1.-smoothstep(.012,.02,abs(edge-.22)))*step(.60,n3),0.,1.)*.85);}
if((look&144)>0&&((k==2&&inside==0)||k==16))mat_=3.;if(k==16)c=c*.35+vec3(.010,.018,.030);
if(k==13){vec2 g=floor((uv+vec2(0.,.001))*vec2(16.,9.))/vec2(16.,9.);float e=.30+.16*sin(time*.8+g.x*.30)+.09*sin(g.x*2.3+time*.5)+.05*sin(g.x*7.1);float q=h(vec3(floor((wp.xz+off.zw)*16.),2.));bool crest=abs(g.y-e)<.075,wash=g.y<e-.07&&q>.80+.5*g.y;if(!crest&&!wash)discard;c=vec3(.86,.94,1.)*(amb*1.2+sunCol*sh*.75);}
#ifdef GROUND
if(open>.5&&wp.y>.03&&dot(a,vec3(1))<.09&&max(max(ring.x-wp.x,wp.x-ring.z),max(ring.y-wp.z,wp.z-ring.w))<2.5)discard;   // nor does the darkness behind a wall stand up as a black splinter
#endif
o=vec4(c,mat_);})";
static const char* QVS=R"(out vec2 uv;uniform vec4 rect;void main(){vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1);uv=q;gl_Position=vec4(mix(rect.xy,rect.zw,q),0,1);})";
static const char* BFS=R"(in vec2 uv;uniform sampler2D a;uniform vec2 dir;uniform int bright;out vec4 o;void main(){vec3 c=vec3(0);float w=0.;for(int i=-6;i<=6;i++){float g=exp(-float(i*i)/14.);vec4 s_=texture(a,uv+dir*float(i));vec3 s=s_.rgb;if(bright==2)s*=min(s_.a,1.);/* people and creatures do not glow */if(bright>0){float l=max(s.r,max(s.g,s.b));s*=smoothstep(.62,1.2,l);}c+=s*g;w+=g;}o=vec4(c/w,1);})";
// Light that hangs in the air: from the eye to what is seen, how much of the way lies in the sun? A few steps at a quarter of the size, the blur of the glow hides them.
static const char* RFS=R"(in vec2 uv;uniform sampler2D dep;uniform sampler2DShadow shadow;uniform mat4 lvp;uniform vec4 pj;uniform vec3 eye,vx,vy,vz,tint;uniform vec3 ax,ay,at;uniform sampler2D cln;uniform float time;out vec4 o;const float n=1.,f=120.;float ld(vec2 u){float z=texture(dep,u).r*2.-1.;return 2.*n*f/(f+n-z*(f-n));}
float ray(vec3 p){p+=at;vec2 q=vec2(dot(p,ax),dot(p,ay));return smoothstep(.60,.88,texture(cln,q*.021+vec2(time*.0006,0.)).r*.62+texture(cln,q*.052+.37).r*.5);}   // seen along the sun every shaft is a spot: the same pattern all the way down
void main(){float z=ld(uv);vec2 q=(uv*2.-1.+pj.zw)/pj.xy;vec3 r=vx*q.x+vy*q.y-vz;float far=min(z,60.);float t0=max(0.,(4.6-eye.y)/min(r.y,-.05));if(t0>far){o=vec4(0,0,0,1);return;}float j=fract(52.98*fract(dot(gl_FragCoord.xy,vec2(.0671,.00584))));float s=0.;for(int i=0;i<16;i++){float t=mix(t0,far,(float(i)+j)/16.);vec3 p=eye+r*t;vec4 l=lvp*vec4(p,1);vec3 k=l.xyz*.5+.5;float d=smoothstep(4.6,2.4,p.y)*smoothstep(-.2,.7,p.y);if(k.x>0.&&k.x<1.&&k.y>0.&&k.y<1.)s+=texture(shadow,vec3(k.xy,k.z-.0015))*d*ray(p);}s=s/16.*(far-t0);o=vec4(tint*s,1);})";
static const char* AFS=R"(in vec2 uv;uniform sampler2D dep;uniform vec4 pj;uniform int taps;uniform float reach,roll;out vec4 o;const float n=1.,f=120.;float ld(vec2 u){float z=texture(dep,u).r*2.-1.;return 2.*n*f/(f+n-z*(f-n));}vec3 P(vec2 u){vec2 k=vec2(textureSize(dep,0));u=(floor(u*k+.01)+.5)/k;float z=ld(u);vec2 q=(u*2.-1.+pj.zw)*z/pj.xy;return vec3(q,-z);}
void main(){vec3 p=P(uv);vec3 N=normalize(cross(dFdx(p),dFdy(p)));float R=reach,a=0.,r0=fract(52.98*fract(dot(gl_FragCoord.xy,vec2(.0671,.00584)))+roll)*6.283;if(taps==0){o=vec4(1);return;}for(int i=0;i<taps;i++){float s=(float(i)+.5)/float(taps);float t=float(i)*2.39996+r0;vec2 d=vec2(cos(t),sin(t))*sqrt(s)*R*pj.xy*.5/-p.z;vec3 v=P(uv+d)-p;float q=dot(v,v);a+=max(0.,dot(v,N)-.018)/(q+.02)*step(q,R*R*1.6);}o=vec4(clamp(1.-a*1.84/float(taps),0.,1.));})";
static const char* DEPTHFN=R"(const float n=1.,f=120.;uniform sampler2D dep;uniform float focus,dead;float ld(vec2 u){float z=texture(dep,u).r*2.-1.;return 2.*n*f/(f+n-z*(f-n));}uniform float soft;float coc(float d){float e=d-focus;return sign(e)*clamp((abs(e)-dead)/(e>0.?10.+4.*soft:8.+9.*soft),0.,1.);}
)";
static const char* HFS=R"(in vec2 uv;uniform sampler2D a;out vec4 o;void main(){vec4 t=texture(a,uv);o=vec4(min(t.rgb,vec3(12)),coc(ld(uv))*mix(1.,min(t.a,1.),soft));})";   // half-size colour + how blurred (minus = nearer than the focus)
static const char* DFS=R"(in vec2 uv;uniform sampler2D a;uniform vec2 px;uniform int taps;out vec4 o;void main(){vec4 m=texture(a,uv);float c0=abs(m.a),mc=c0;for(int i=0;i<6;i++){float t=float(i)*1.047;mc=max(mc,abs(texture(a,uv+vec2(cos(t),sin(t))*px*(i%2==0?10.:5.)).a));}if(mc<.03||taps<2){o=vec4(m.rgb,0);return;}
vec3 s=m.rgb;float w=1.,cov=0.;for(int i=1;i<taps;i++){float r=sqrt(float(i)/float(taps))*(mc<.35?.40:1.);float t=float(i)*2.39996;vec4 q=texture(a,uv+vec2(cos(t),sin(t))*r*px*11.);float c=abs(q.a);float k=smoothstep(r-.12,r+.02,min(c,max(c0,c*.55)));s+=q.rgb*k;w+=k;if(q.a<0.)cov+=smoothstep(r-.12,r+.02,c*.55);}o=vec4(s/w,clamp(cov/float(taps)*2.5,0.,1.));})";
static const char* PFS=R"(in vec2 uv;uniform sampler2D a,blm,aot,dof;uniform vec2 apx;uniform float haze,crease;uniform float fade,white,sat,night;uniform vec4 fog;uniform float asp;uniform int steps;uniform vec4 pj;uniform vec2 tilt;uniform float time;out vec4 o;
vec3 P(vec2 u){float z=ld(u);return vec3((u*2.-1.+pj.zw)*z/pj.xy,-z);}
float fh(vec2 p){return fract(sin(dot(p,vec2(12.98,78.23)))*43758.54);}float fn(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(fh(i),fh(i+vec2(1,0)),f.x),mix(fh(i+vec2(0,1)),fh(i+vec2(1,1)),f.x),f.y);}
// what a polished floor or the water mirrors: along the reflected line of sight until something stands in the way. tilt: up, seen from the camera
vec4 mirror(vec3 p,vec3 n,float reach,float r0){vec3 r=reflect(normalize(p),n);for(int i=0;i<steps;i++){float t=reach*(float(i)+r0+.35)/float(steps);t*=.35+.65*t/reach;vec3 q=p+r*t;vec2 u=((q.xy*pj.xy)/-q.z-pj.zw)*.5+.5;if(u.x<0.||u.x>1.||u.y<0.||u.y>1.)break;float g=-q.z-ld(u);if(g>.02&&g<.45)return vec4(min(texture(a,u).rgb,vec3(3)),1.-t/reach);}return vec4(0);}
void main(){float d=ld(uv),c0=abs(coc(d));vec4 b=texture(dof,uv);vec4 s4=texture(a,uv);float man=soft>.5?min(s4.a,1.):1.;vec3 s=mix(s4.rgb,b.rgb,max(smoothstep(.02,.22,c0)*man,b.a*mix(.25,1.,man)));
if((look&144)>0&&calmed==0){float m=texelFetch(a,ivec2(uv*vec2(textureSize(a,0))),0).a;if(m>1.5){vec3 p=P(uv),n=normalize(vec3(0.,tilt));float r0=fract(52.98*fract(dot(gl_FragCoord.xy,vec2(.0671,.00584))));if(m>2.5){n=normalize(n+vec3(.014*sin(uv.y*120.+time*1.6+uv.x*9.),0.,.010*sin(uv.y*70.-time*1.2)));vec4 q=mirror(p,n,3.0,r0);s=mix(s,q.rgb*vec3(.62,.80,.95),((look&128)>0?.72:.42)*smoothstep(0.,.6,q.a));}else{vec4 q=mirror(p,n,1.9,r0);s=mix(s,q.rgb,.30*smoothstep(0.,.8,q.a));}}}
float ao=calmed>0?1.:.25*(texture(aot,uv+apx*vec2(.8,.8)).r+texture(aot,uv+apx*vec2(-.8,.8)).r+texture(aot,uv+apx*vec2(.8,-.8)).r+texture(aot,uv+apx*vec2(-.8,-.8)).r);ao=mix(1.,ao,(1.-.6*c0)*crease);
vec3 c=s*mix(vec3(.20,.17,.26),vec3(1),ao)+texture(blm,uv).rgb*((look&64)>0?.24:.42)*((look&1)>0?mix((look&64)>0?.0:.35,1.,min(s4.a,1.)):1.);c=mix(c,vec3(.62,.74,.86),clamp((d-focus-7.)/60.,0.,.22)*haze);
c*=1.08;c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);c=pow(clamp(c,0.,1.),vec3(1./2.2));float l=dot(c,vec3(.3,.59,.11));c=mix(vec3(l),c,sat);c=mix(c,c*vec3(1.05,1.0,.94),smoothstep(.3,.9,l));
if(fog.w>0.){vec2 p=(uv-.5)*vec2(asp,1.)*vec2(3.2,5.5)+vec2(fog.x,-fog.y)*vec2(.22,.30);p.x+=fog.z*.16;float n=fn(p)*.55+fn(p*2.1+vec2(fog.z*.10,7.))*.30+fn(p*4.3+3.)*.15;c=mix(c,vec3(.84,.85,.92),clamp(fog.w*(.10+.95*smoothstep(.25,.85,n))+clamp((d-focus)/40.,-.08,.25)*fog.w,0.,.82)*(d>100.?.4:1.));}
if((look&64)>0){float g=dot(c,vec3(.3,.59,.11));c=mix(c,c*c*(3.-2.*c),.55);c=mix(c*vec3(.86,.97,1.16),c*vec3(1.08,1.01,.88),smoothstep(.18,.62,g));}
if(night>0.)c*=mix(vec3(1),vec3(.80,.90,1.15)*(1.-night),smoothstep(.0,.9,min(s4.a,1.))*(1.-smoothstep(.72,.95,max(c.r,max(c.g,c.b)))));vec2 v=(uv-.5)*vec2(1.,.9);c*=1.-dot(v,v)*.62;c=mix(c*fade,vec3(1),white);o=vec4(c,1);})";
static const char* TFS=R"(in vec2 uv;uniform sampler2D a;uniform float mulc;out vec4 o;void main(){vec4 t=texture(a,vec2(uv.x,1.-uv.y));o=vec4(t.rgb*mulc,t.a);})";
static GLuint tex(int w,int h,GLint in,GLenum f,GLenum t,GLint fl){GLuint x;glGenTextures(1,&x);glBindTexture(GL_TEXTURE_2D,x);glTexImage2D(GL_TEXTURE_2D,0,in,w,h,0,f,t,0);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,fl);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,fl);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);return x;}
static GLuint fbo(GLuint c,GLuint d){GLuint f;glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);if(c)glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,c,0);else{GLenum none=GL_NONE;glDrawBuffers(1,&none);glReadBuffer(GL_NONE);}if(d)glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,d,0);if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)puts("framebuffer incomplete");return f;}
#define U(p,n) ([&](GLuint q){static GLuint P=0;static GLint L=-1;if(P!=q){P=q;L=glGetUniformLocation(q,n);}return L;}(p))
static void attribs(){int s=sizeof(Vtx);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,0,s,(void*)0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,0,s,(void*)12);glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,0,s,(void*)24);glEnableVertexAttribArray(3);glVertexAttribPointer(3,4,GL_FLOAT,0,s,(void*)32);}

struct Shown{std::shared_ptr<Area> a;int part,x,y;};
static struct{bool on=false,world=false;M4 vp,lvp;int dyn=0,builds=0;float hole[12];float eyeZ=0;std::vector<struct Shown> drawn;}insp;   // for the test tools
#include "scenery.h"
struct Fighter{float cx,cy,m[4];int slot;}; static std::vector<Fighter> fighters;
static void hudSprite(int i,u8* mask=nullptr,u8 mv=0){const u16* o=(u16*)&gba()->video.oam;const u8* vr=(u8*)gba()->video.vram+0x10000;u16 a=o[i*4],b=o[i*4+1],c=o[i*4+2];int w=OW[a>>14][b>>14],h=OHH[a>>14][b>>14],x=b&511,y=a&255;if(x>=256)x-=512;bool aff=a>>8&1;int bw=w,bh=h;if(aff&&(a>>9&1)){bw*=2;bh*=2;}if(y+bh>256)y-=256;
  int pa=256,pb=0,pc=0,pd=256;if(aff){int q=(b>>9&31)*16;pa=(int16_t)o[q+3];pb=(int16_t)o[q+7];pc=(int16_t)o[q+11];pd=(int16_t)o[q+15];}else{if(b>>12&1)pa=-256;if(b>>13&1)pd=-256;}u32 al=(a>>10&3)==1?std::min(255,std::max(90,(io(0x52)&31)*16)):255;const u32* p=pal+256+(c>>12)*16;
  if(w==32&&h==8&&!mask){int col=-1;for(int t=0;t<128&&col>-2;t++){u8 q=vr[(((c&1023)+t/32)&1023)*32+(t&31)];for(int v:{q&15,q>>4})if(v)col=col==-1||col==v?v:-2;}if(col>-2){for(int yy=0;yy<8;yy++)for(int xx=0;xx<32;xx++){float u=(xx-15.5f)/16,q=(yy-3.5f)/4,r=1-u*u-q*q;int X=x+xx,Y=y+yy;if(r>0&&X>=0&&Y>=0&&X<240&&Y<160)hud[Y*240+X]=0x181018|(u32)(105*std::min(1.f,r*1.6f))<<24;}return;}}   // the flat drawn shadow becomes a soft one
  for(int yy=0;yy<bh;yy++)for(int xx=0;xx<bw;xx++){int X=x+xx,Y=y+yy;if(X<0||Y<0||X>=240||Y>=160)continue;int dx=2*xx-bw+1,dy=2*yy-bh+1,tx=((pa*dx+pb*dy)/256+w-1)>>1,ty=((pc*dx+pd*dy)/256+h-1)>>1;if(tx<0||ty<0||tx>=w||ty>=h)continue;int t=((c&1023)+(ty>>3)*(w/8)+(tx>>3))&1023,v=vr[t*32+(ty&7)*4+((tx&7)>>1)]>>(4*(tx&1))&15;if(v&&mask)mask[Y*240+X]=mv;else if(v)hud[Y*240+X]=(p[v]&0xffffff)|al<<24;}}
bool modernOn=true;   // the look of the game's own windows (modern.h)
// the plates with name and life in the game's own battle: which sprites they are. We draw them anew, so their sprites stay out of the picture.
struct LifeBox{bool on;float x,y;u32 pals;};static LifeBox lifeBox[4];static u32 lifePals=0;
static void findLifeBoxes(){lifePals=0;int n=r8(0x02023BCC);for(int i=0;i<4;i++){LifeBox&q=lifeBox[i];q={};if(i>=n||n>4)continue;const int id=r8(0x03004FF0+i);if(id>=64)continue;const u32 a=0x0202063C+0x44*id;const int f=r8(a+0x3E);if(!(f&1))continue;q.x=(int16_t)(r16(a+0x20)+r16(a+0x24));q.y=(int16_t)(r16(a+0x22)+r16(a+0x26));q.pals=1u<<(r16(a+4)>>12);const int bar=r16(a+0x38);if(bar<64&&(r8(0x0202063C + 0x44*bar + 0x3E)&1))q.pals|=1u<<(r16(0x0202063C+0x44*bar+4)>>12);lifePals|=q.pals;q.on=!(f>>2&1);}}
static void updateBattle(){
  findLifeBoxes();if(!modernOn)lifePals=0;
  std::fill(hud.begin(),hud.end(),0);std::fill(sprites.begin(),sprites.end(),0);fighters.clear();const u16* o=(u16*)&gba()->video.oam;const u8* vr=(u8*)gba()->video.vram+0x10000;
  static std::vector<u8> ctl(240*160);winCtl=nullptr;if(u16 dc=io(0);dc>>15&1){u16 wi=io(0x48),wo=io(0x4a);std::fill(ctl.begin(),ctl.end(),(u8)(wo&63));bool shape=false;for(int i=127;i>=0;i--){u16 a=o[i*4];if((a>>10&3)==2&&(a>>8&3)!=2&&(a>>14)!=3){shape=true;hudSprite(i,ctl.data(),(u8)(wo>>8&63));}}
    for(int q=1;q>=0;q--)if(dc>>(13+q)&1){int h=io(0x40+2*q),v=io(0x44+2*q),x0=h>>8,x1=h&255,y0=v>>8,y1=v&255;if(x1>240||x1<x0)x1=240;if(y1>160||y1<y0)y1=160;for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)ctl[y*240+x]=(u8)(wi>>(8*q)&63);}if(shape)winCtl=ctl.data();}   // without a shape it is only the opening curtain, and ours is a fade
  drawLayer(2);drawLayer(1);{static bool slides=false;int full=0,any=0;for(int y=40;y<112;y++){int row=0;for(int x=0;x<240;x++){u32 q=hud[y*240+x]>>24;row+=q>200;any+=q>0;}full+=row>=236;}if(!any)slides=false;else if(full&&!r8(0x02037ee1))slides=true;if(slides)std::fill(hud.begin(),hud.begin()+112*240,0);}/* the grass that slides by while a fight opens is only as wide as the old screen; our meadow has its own */std::vector<int> top;bool objs=io(0)>>12&1;
  for(int i=127;i>=0&&objs;i--){u16 a=o[i*4],b=o[i*4+1],c=o[i*4+2];if((a>>8&3)==2||(a>>14)==3||(a>>13&1)||(a>>10&3)==2)continue;if(lifePals>>(c>>12)&1)continue;int pr=c>>10&3,x=b&511,y=a&255;if(x>=256)x-=512;bool big=(a>>14)==0&&(b>>14)==3;
    if(big&&pr>=2&&fighters.size()<8){bool aff=a>>8&1;int box=aff&&(a>>9&1)?128:64;if(y+box>256)y-=256;Fighter f;f.cx=x+box/2;f.cy=y+box/2;f.slot=(int)fighters.size();f.m[0]=1;f.m[1]=0;f.m[2]=0;f.m[3]=1;
      if(aff){int q=(b>>9&31)*16;float A=(int16_t)o[q+3]/256.f,B=(int16_t)o[q+7]/256.f,Cc=(int16_t)o[q+11]/256.f,D=(int16_t)o[q+15]/256.f,dt=A*D-B*Cc;if(std::fabs(dt)<1e-4f)continue;f.m[0]=D/dt;f.m[1]=-B/dt;f.m[2]=-Cc/dt;f.m[3]=A/dt;}else{if(b>>12&1)f.m[0]=-1;if(b>>13&1)f.m[3]=-1;}
      if(f.cx<-64||f.cx>304||f.cy<-64||f.cy>200)continue;u32* d=&sprites[(f.slot/8)*64*512+(f.slot%8)*64];for(int ty=0;ty<8;ty++)for(int tx=0;tx<8;tx++)tile8(d+ty*8*512+tx*8,512,vr+(((c&1023)+ty*8+tx)&1023)*32,pal+256+(c>>12)*16,false,false);fighters.push_back(f);}
    else if(pr==0)top.push_back(i);else hudSprite(i);}
  drawLayer(0);winCtl=nullptr;for(int i:top)hudSprite(i);
  glBindTexture(GL_TEXTURE_2D,spriteTex);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,512,512,GL_RGBA,GL_UNSIGNED_BYTE,sprites.data());slotsLost=true;}
static GLuint arenaVao,arenaVbo;static int arenaKind=-1,arenaCount=0;
static void flat(Mesh& o,V3 a,V3 b,V3 c,V3 d,V3 col,float kind=1){size_t f=o.size();quad(o,a,b,c,d,{0,0,0,0},kind);for(;f<o.size();f++){o[f].c[0]=col.x;o[f].c[1]=col.y;o[f].c[2]=col.z;}}
static void buildArena(int kind,V3 foe,V3 own){ // 0 field, 1 forest, 2 rock, 3 hall
  arenaKind=kind;Mesh o;const char* st[4]={"stage_field","stage_forest","stage_rock","stage_hall"};putModel(o,st[kind],foe,1.18f,0,1);putModel(o,st[kind],own,.92f,2,1);V3 g[4]={{.44f,.67f,.31f},{.25f,.42f,.22f},{.66f,.54f,.41f},{.70f,.55f,.40f}};
  if(kind<3){for(int pass=0;pass<2;pass++){const int s=pass?1:6;for(int z=pass?-6:-60;z<(pass?8:-6);z+=s)for(int x=pass?-18:-60;x<(pass?18:60);x+=s)flat(o,{(float)x,0,(float)z+s},{(float)x+s,0,(float)z+s},{(float)x+s,0,(float)z},{(float)x,0,(float)z},g[kind],kind==2?1:9);if(pass)for(int z=-6;z<8;z+=2)for(int x:{-60,-46,-32,18,32,46})flat(o,{(float)x,0,z+2.f},{x+14.f,0,z+2.f},{x+14.f,0,(float)z},{(float)x,0,(float)z},g[kind],kind==2?1:9);}   // small squares near the camera: a huge triangle that passes behind it was dropped by the software renderer (a hole in the ground)
    flat(o,{-90,-2,-62},{90,-2,-62},{90,30,-62},{-90,30,-62},{1,1,1},6);
    auto clear=[&](float x,float z){return std::hypot(x-foe.x,z-foe.z)>2.7f&&std::hypot(x-own.x,z-own.z)>2.1f&&z<6.6f;};
    for(int i=0;i<(kind==2?110:1900);i++){float x=(rnd(i,1,kind)-.5f)*(i%3?26:46),z=(i%5?4:6.5f)-rnd(i,2,kind)*(i%5?17:4);if(clear(x,z))tuft(o,x,0,z,5,.22f+.16f*rnd(i,3,kind),.14f,i+kind*999);}
    for(int i=0;i<46;i++){float x=(rnd(i,4,kind)-.5f)*26,z=3-rnd(i,5,kind)*14;if(!clear(x,z))continue;float q=rnd(i,6,kind);const char* n=kind==0?(q<.45f?"flowers":q<.7f?"pebbles":q<.85f?"bush":"rock"):kind==1?(q<.45f?"fern":q<.65f?"mushrooms":q<.78f?"stump":"bush"):(q<.45f?"rock":q<.8f?"pebbles":"bush");putModel(o,n,{x,0,z},.9f,i*2.f,n[0]=='r'||n[0]=='p'||n[0]=='s'||n[0]=='m'?1:3);}
    if(kind==0){for(int i=0;i<31;i++)putModel(o,"fence",{-29.6f+i*2.1f,0,-9.4f},2.1f,0,1);for(int i=0;i<62;i++){float x=-48+i*1.6f+rnd(i,7,0),z=-12.5f-rnd(i,8,0)*7;const char* n=i%3==0?"tree_pine":i%3==1?"oak_0":"tree_round";putModel(o,n,{x,0,z},1.7f+.7f*rnd(i,9,0),i,3);}}
    if(kind==1)for(int i=0;i<110;i++){float a=rnd(i,10,1),x=(a-.5f)*76,z=-8.6f-rnd(i,11,1)*13;if(i<14){x=(i%2?1:-1)*(8.f+rnd(i,12,1)*4);z=2-i*.8f;}putModel(o,"oak_"+std::to_string(i%3),{x,0,z},1.7f+.8f*rnd(i,13,1),i,3,{.8f,.9f,.8f});}
    if(kind==2){for(int i=0;i<26;i++)putModel(o,"crag_"+std::to_string(i%3),{-37.5f+i*3.f,0,-11.f-1.2f*rnd(i,14,2)},3.0f+.8f*rnd(i,15,2),0,1);for(int i=0;i<12;i++){float x=(i%2?1:-1)*(5.5f+rnd(i,16,2)*5),z=2-i*.95f;putModel(o,"boulder",{x,0,z},1.f+rnd(i,17,2)*1.3f,i,1,{1.f,.86f,.72f});}}
    if(kind!=1){for(int i=0;i<4;i++)putModel(o,i%2?"hill_1":"hill_0",{-27.f+i*17,-.3f,-34.f-3*(i%2)},1.7f,0,1);for(int i=0;i<3;i++)putModel(o,i%2?"peak_1":"peak_0",{-26.f+i*24,-.5f,-52},2.5f+.5f*(i%2),i,1);for(int i=0;i<6;i++)putModel(o,"cloud",{-34.f+i*13+4*rnd(i,18,0),11.5f+3*rnd(i,19,0),-50.f-3*(i%2)},2.6f+rnd(i,20,0),0,1);}
  }else{
    for(int z=-8;z<6;z++)for(int x=-24;x<24;x++){float v=(x+z)&1?1.f:.86f;flat(o,{x*1.6f,0,z*1.6f+1.6f},{x*1.6f+1.6f,0,z*1.6f+1.6f},{x*1.6f+1.6f,0,z*1.6f},{x*1.6f,0,z*1.6f},{.78f*v,.66f*v,.52f*v});}
    float w=-11.6f;flat(o,{-38,1.5f,w},{38,1.5f,w},{38,12,w},{-38,12,w},{.80f,.76f,.70f});flat(o,{-38,0,w+.1f},{38,0,w+.1f},{38,1.5f,w+.1f},{-38,1.5f,w+.1f},{.46f,.33f,.26f});flat(o,{-38,1.5f,w+.16f},{38,1.5f,w+.16f},{38,1.66f,w+.16f},{-38,1.66f,w+.16f},{.88f,.74f,.46f});
    for(int i=0;i<19;i++)putModel(o,"column",{-36.f+i*4.f,0,w+.9f},1.75f,0,1);for(int i=0;i<18;i++)putModel(o,"banner",{-34.f+i*4.f,.9f,w+.75f},1.45f,0,1);for(int i=0;i<6;i++)putModel(o,"planter",{(i%2?1:-1)*(5.2f+i*1.1f),0,-7.f+i*1.2f},1.5f,i,1);
    putModel(o,"crate",{-7.2f,0,-8.4f},1.7f,.3f,1);putModel(o,"crate",{-8.3f,0,-8.0f},1.4f,.9f,1);putModel(o,"barrel",{7.4f,0,-8.6f},1.6f,0,1);putModel(o,"barrel",{8.5f,0,-8.2f},1.5f,0,1);}
  arenaCount=(int)o.size();glBindBuffer(GL_ARRAY_BUFFER,arenaVbo);glBufferData(GL_ARRAY_BUFFER,o.size()*sizeof(Vtx),o.data(),GL_STATIC_DRAW);}

static float T;
// Small living things around the player: butterflies by day, seeds and leaves on the wind, fireflies after dark.
static float roomBox[4]={0,0,1,1};   // the room the hero is in: its middle, half its width and depth
// motes of dust in rooms and caves, slow and small
static void dust(Mesh& o,V3 f,bool cave){auto wrap=[](float v,float c,float r){float q=std::fmod(v-c+r,2*r);if(q<0)q+=2*r;return c-r+q;};
  for(int i=0;i<34;i++){const float a=rnd(i,1,601),b=rnd(i,2,601),c=rnd(i,3,601),t=T*(.25f+.25f*a),s=.012f+.010f*b,g=.35f+.65f*std::max(0.f,std::sin(t*2+c*9));const V3 p{wrap(a*40+.7f*std::sin(t+b*6),f.x,8),.3f+1.5f*c+.25f*std::sin(t*.8f+c*6),wrap(b*40+.5f*std::cos(t*.7f+a*6),f.z-1,7)},u{s,0,0},v{0,s*.76f,-s*.64f};if(!cave&&(std::fabs(p.x-roomBox[0])>roomBox[2]-.4f||p.z>roomBox[1]+roomBox[3]-1.6f||p.z<roomBox[1]-roomBox[3]+2.6f))continue;size_t z=o.size();quad(o,p-u-v,p+u-v,p+u+v,p-u+v,{0,0,1,1},10);const V3 q=(cave?V3{.55f,.75f,1.f}:V3{1.1f,.98f,.74f})*g;for(;z<o.size();z++){o[z].c[0]=q.x;o[z].c[1]=q.y;o[z].c[2]=q.z;}}}
// leaves that sail down, and butterflies over open meadows
static void leaves(Mesh& o,V3 f,bool wood){auto wrap=[](float v,float c,float r){float q=std::fmod(v-c+r,2*r);if(q<0)q+=2*r;return c-r+q;};auto paint=[&](size_t a,V3 c){for(;a<o.size();a++){o[a].c[0]=c.x;o[a].c[1]=c.y;o[a].c[2]=c.z;o[a].n[0]=0;o[a].n[1]=1;o[a].n[2]=0;}};
  static const V3 C[4]={{.55f,.68f,.22f},{.80f,.70f,.24f},{.86f,.50f,.20f},{.42f,.60f,.24f}};
  for(int i=0;i<(wood?30:12);i++){const float a=rnd(i,1,701),b=rnd(i,2,701),c=rnd(i,3,701),fall=std::fmod(T*(.10f+.05f*a)+c,1.f),sw=std::sin(T*1.7f+c*9);const V3 p{wrap(a*40+T*.45f+.5f*sw,f.x,13),3.4f*(1-fall)+.03f,wrap(b*40+.4f*std::cos(T*1.3f+b*9),f.z-2,11)};const float s=.075f+.035f*b,w=T*(1.2f+a)+c*9;const V3 u{s*std::cos(w),s*.55f*sw,s*std::sin(w)},v{-s*.6f*std::sin(w),s*.25f*std::cos(T*2+a*6),s*.6f*std::cos(w)};size_t z=o.size();quad(o,p-v,p+u*.5f,p+v,p-u*.5f,{0,0,0,0},1);quad(o,p+v,p+u*.5f,p-v,p-u*.5f,{0,0,0,0},1);paint(z,C[i&3]);}
  if(!wood)for(int i=0;i<4;i++){const float a=rnd(i,1,711),b=rnd(i,2,711),t=T*(.6f+.2f*a)+b*20,beat=.25f+.9f*std::fabs(std::sin(T*9+i*2));const V3 p{wrap(a*40+1.8f*std::sin(t*.7f)+T*.2f,f.x,10),.55f+.25f*std::sin(t*1.9f),wrap(b*40+1.4f*std::cos(t*.5f),f.z,8)};const float s=.12f;const V3 c=i&1?V3{1.f,.93f,.55f}:V3{.70f,.82f,1.f};for(int k:{-1,1}){const V3 e{k*s*std::cos(beat),s*std::sin(beat),0};size_t z=o.size();quad(o,p+V3{0,0,.07f},p+e+V3{0,0,.09f},p+e+V3{0,0,-.09f},p+V3{0,0,-.05f},{0,0,0,0},1);quad(o,p+V3{0,0,-.05f},p+e+V3{0,0,-.09f},p+e+V3{0,0,.09f},p+V3{0,0,.07f},{0,0,0,0},1);paint(z,c);}}}
static float speckFade=1;   // while the evening goes over into the night the ones in the air grow smaller, then the others come
static void specks(Mesh& o,V3 f,int tod,bool wood){if(looks(L_LIFE)&&tod!=2)leaves(o,f,wood);auto wrap=[](float v,float c,float r){float q=std::fmod(v-c+r,2*r);if(q<0)q+=2*r;return c-r+q;};
  auto dot2=[&](V3 p,float s,V3 c){V3 u{s,0,0},v{0,s*.76f,-s*.64f};size_t a=o.size();quad(o,p-u-v,p+u-v,p+u+v,p-u+v,{0,0,1,1},10);for(;a<o.size();a++){o[a].c[0]=c.x;o[a].c[1]=c.y;o[a].c[2]=c.z;}};
  int n=tod==2?46:wood?44:22;for(int i=0;i<n;i++){float a=rnd(i,1,501),b=rnd(i,2,501),c=rnd(i,3,501),t=T*(.5f+.5f*a);V3 p{wrap(a*40+T*(tod==2?.08f:.35f)+.9f*std::sin(t*.8f+b*6),f.x,13),.35f+1.7f*c+.3f*std::sin(t*1.3f+c*6),wrap(b*40+.8f*std::cos(t*.6f+a*6),f.z-2,11)};
    if(tod==2){float g=std::max(0.f,std::sin(t*1.9f+c*9));dot2(p,(.035f+.03f*g)*speckFade,V3{1.5f,1.55f,.45f}*(.25f+2.1f*g));}else dot2(p,(.022f+.014f*b)*speckFade,wood?V3{1.15f,1.12f,.70f}:V3{1.05f,1.05f,.95f});}
  if(tod!=2)for(int i=0;i<(wood?4:7);i++){float a=rnd(i,4,502),b=rnd(i,5,502),t=T*(.7f+.3f*a)+a*50;V3 p{wrap(a*60+2.2f*std::sin(t*.55f)+T*.10f,f.x,12),.45f+.28f*std::sin(t*2.1f)+.3f*b,wrap(b*60+1.8f*std::cos(t*.43f),f.z-1,9)};float fl=std::fabs(std::sin(T*11+i*2))*1.1f+.1f,s=.105f*speckFade,dir=t*.55f;V3 ax{std::cos(dir)*.7f,.15f,std::sin(dir)*.5f},sd=norm(cross(ax,{0,1,0}));static const V3 col[4]={{.98f,.80f,.30f},{.96f,.95f,.90f},{.52f,.66f,.96f},{.98f,.60f,.45f}};
    for(int w=-1;w<=1;w+=2){V3 e=sd*(w*s*std::cos(fl))+V3{0,s*std::sin(fl),0};size_t q=o.size();quad(o,p-ax*(s*.55f),p-ax*(s*.75f)+e,p+ax*(s*.95f)+e,p+ax*(s*.55f),{0,0,0,0},1);for(;q<o.size();q++){o[q].c[0]=col[i&3].x;o[q].c[1]=col[i&3].y;o[q].c[2]=col[i&3].z;o[q].n[0]=0;o[q].n[1]=1;o[q].n[2]=.3f;}}}}
// HD_PROF=1 times every stage (test runs only: waiting for the graphics chip after each stage is slow)
static double profT[12];static int profN;
static double nowMs(){timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static double lap0;static void lap(int k,bool gpu=false){if(!prof)return;if(gpu)glFinish();double n=nowMs();if(k>=0)profT[k]+=n-lap0;lap0=n;}
// what the last picture spent its time on, longest first (test tools; needs HD_PROF)
std::string engineWhy(){static double was[12];static const char* n[12]={"scenery","tile art","text","people","moving mesh","shadow","scene","ao","bloom","finish","overlay","hashes"};std::vector<std::pair<double,int>> v;for(int i=0;i<12;i++){v.push_back({was[i]-profT[i],i});was[i]=profT[i];}std::sort(v.begin(),v.end());std::string o;char b[48];for(int i=0;i<(prof?6:3);i++){snprintf(b,48,"%s%s %.1f",i?", ":"",n[v[i].second],-v[i].first);o+=b;}return o;}
void engineProfile(){if(!prof||!profN)return;const char* n[12]={"world build","tile atlas","text layer","characters","moving mesh","shadow","scene","ao","bloom","finish","overlay","hashes"};for(int i=0;i<12;i++)printf("  %-12s %.2f ms\n",n[i],profT[i]/profN);printf("  corners: shadow %ld, scene %ld; calls: %ld, %ld\n",drawnV[0]/profN,drawnV[1]/profN,drawnN[0]/profN,drawnN[1]/profN);}
// ---------- engine interface ----------
// The big shaders exist in several versions, each with only what its place needs, because even a part that is switched off costs time in every dot:
// look (the new one or as before) and inside (a room) are fixed words in them, GROUND is there only in a leader's fight. A version is made when it is first needed.
static std::map<int,GLuint> worldP,finishP;static GLuint shadeP[2];
static GLuint shadeClosed;static GLuint worldShader(bool ground,bool inside);static GLuint finishShader(int look);
static GLuint pr_,ps,ph1,pd,hcT,hcF,dfT,dfF,meadT,cldT,dsTex,dsF;static const int DS=1536;static GLuint pa,aoT,aoF,pw,pb,pp,pt,softTex,shTex,shF,dummyTex,emptyVao,colT,depT,scF,b1T,b2T,b1F,b2F;static int curW,curH,RW,RH;static int SM=2560,qual=2;static M4 heldLvp;static float heldHalf=0;static V3 heldOrg;static int shAge=0;
static int seenLayout=0;   // the area whose scenery is on screen; 0 after a state was loaded
static float camX,camY;static bool have;static u32 worldHash,texHash;static std::string assetDir;
#include "doors.h"
static bool atDoor;   // the hero stands in a doorway: the lintel hides his cap, he does not shine through it
#include "folk.h"
static void newcomersInit(const std::string& path);static void restInit();static void legendsInit(const std::string& path);
static const void* romAt=nullptr;bool engineRomStill(){return C&&gba()->memory.rom==romAt;}   // for the checks: the game still lies where it was after the start
bool engineInit(const char* rom,const char* save,const char* assets,std::string& err){
  lg.log=quiet;mLogSetDefaultLogger(&lg);C=mCoreCreate(mPLATFORM_GBA);C->init(C);mCoreInitConfig(C,nullptr);C->setVideoBuffer(C,fb.data(),256);assetDir=assets;
  if(!mCoreLoadFile(C,rom)){err="cannot open the game file";return false;}romPath=rom;char code[16]={0};C->getGameCode(C,code);if(!strstr(code,"BPRE")||r8(0x080000BC)!=0){err=std::string("unsupported game version ")+code;return false;}
  // The original writes to its own cartridge when it starts (a leftover for its makers), and mGBA then moves the whole game to another place in memory. After a kept place was opened, that
  // happened only at the first "Main screen": every area already prepared went on reading at the old address. One write that changes nothing makes it move now, before anybody holds an address.
  C->rawWrite8(C,0x08000000,-1,r8(0x08000000));romAt=gba()->memory.rom;
  if(save&&*save)mCoreLoadSaveFile(C,save,false);C->reset(C);newcomersInit(assetDir+"/newcomers.txt");restInit();legendsInit(assetDir+"/legends.txt");C->setAudioBufferSize(C,2048);for(int i=0;i<2;i++)blip_set_rates(C->getAudioChannel(C,i),C->frequency(C),48000);
  readPlaces();rulesPath=getenv("HD_RULES")?getenv("HD_RULES"):assetDir+"/rules.txt";/* tools/try.py draws several versions of them at once */rulesOf.clear();for(auto&n:rulesFor(-1,0,0)->ruleModels)loadModel(assetDir,n.c_str());
  for(const char* n:{"tree_round","tree_pine","bush","rock","fence","lamp","grass","flowers","cliff_0","cliff_1","cliff_2","crag_0","crag_1","crag_2","ledge_0","ledge_1","ledge_2","oak_0","oak_1","oak_2","hedge","posts","rail","stump","mushrooms","fern","pebbles","boulder","lily","streetlamp","bench","stage_field","stage_forest","stage_rock","stage_hall","hill_0","hill_1","peak_0","peak_1","cloud","bloom_0","bloom_1","bloom_2","bloom_3","clover","log","woodpile","flowerbox","spire_0","spire_1","crystal","barrel","crate","planter","banner","column","reeds"})loadModel(assetDir,n);return true;}
static void freeReset();
#include "title.h"
static void healForget();static void stForget();static bool stHidesWindow(int,int);
bool engineState(const char* path,bool write){if(const char*e=getenv("HD_TYPES")){/* tests: Pikachu's four moves get these types, so that every type label can be looked at */int v[4]={};sscanf(e,"%d,%d,%d,%d",v,v+1,v+2,v+3);u8*R=(u8*)gba()->memory.rom;const int M[4]={45,39,86,98};if(R)for(int i=0;i<4;i++)R[0x250C04+12*M[i]+2]=v[i];}VFile* f=VFileOpen(path,write?O_CREAT|O_TRUNC|O_RDWR:O_RDONLY);if(!f)return false;bool k=write?mCoreSaveStateNamed(C,f,0):mCoreLoadStateNamed(C,f,0);f->close(f);if(!write&&k){healForget();stForget();}if(!write){have=false;seenLayout=0;engineRtStop();freeReset();begun=!beforeGame(r32(CB2));}return k;}
void engineQuiet(){stopAll=true;jobsDone();}
void engineLook(bool on){static const bool fixed=getenv("HD_LOOK");const int want=on?L_ALL:0;if(fixed||want==lookOn)return;engineRtStop();forget();lookOn=want;seenLayout=0;tplOf.clear();worldHash=0;}
static void bandClose();void engineClose(){engineRtStop();bandClose();seenLayout=0;forget();folks.clear();tplOf.clear();worldHash=0;if(C){C->deinit(C);C=nullptr;}}
static void hallStep(uint32_t);static bool mapOpen=false;static void miniGL();static bool rtHook();static void rtWatch();static void wildStep();static uint32_t wildKeys(uint32_t);static bool wDice();static void wDiceBack();
static void testLog();static void healStep(uint32_t);static void evoWatch();static void stStep();static uint32_t stKeys(uint32_t);
static uint32_t rtGuide(uint32_t);static uint32_t freeKeys(uint32_t);static void freeAfter();static void freeSprites();static void freeReset();static V3 walkAt();static V3 stoodAt();
static void shoesNow();
static u32 touchKeys(u32 keys);   // touch.h
static u32 handKeys(u32 keys);static bool handErrand();static void handStep();static bool handHides();   // hand.h
static void guideRush();static void bandTend();static void bandOff();static void bandClose();
static float lightNow=1;
static bool taskRuns(u32 f);
#include "doorway.h"
static void oneFrame(uint32_t keys);
// One picture's worth of the game: one of its frames, or several while the hero goes through a door
void engineStep(uint32_t keys){
  bandTend();if(rtHook()){wildStep();return;}
  keys=touchKeys(handKeys(keys));if(handErrand())return;
  const float x=camX,y=camY;const bool was=have;
  oneFrame(keys);T+=1/60.f;
  const int more=doorway::more(have);if(doorway::now.on)doorway::now.frames++;
  for(int i=0;i<more;i++){
    if(was&&have&&std::max(std::fabs(camX-x),std::fabs(camY-y))>=doorway::STEP*16)break;   // far enough for one picture
    const u32 cb=r32(CB2);doorway::keep();oneFrame(keys);doorway::now.frames++;
    if(r32(CB2)==CB2_WORLD&&cb!=CB2_WORLD)break;   // the new place is there: a picture of it first
  }
  if(doorway::now.on&&was&&have){doorway::now.walked+=std::min(1.f,(std::fabs(camX-x)+std::fabs(camY-y))/16);}
  wildStep();healStep(keys);stStep();hallStep(keys);rtWatch();evoWatch();handStep();}
static void oneFrame(uint32_t keys){shoesNow();readSprites();C->setKeys(C,stKeys(rtGuide(freeKeys(wildKeys(keys)))));{bool rest=wDice();C->runFrame(C);if(rest)wDiceBack();}guideRush();testLog();
  if(r32(CB2)==CB2_WORLD){begun=true;regrown();u32 s=r32(SB1);int bx=(int16_t)r16(s)*16-112,by=(int16_t)r16(s+2)*16-72;static int wasReg[2],wasBase[2],still[2];static bool was;
    // Follow the game's own scrolling dot by dot; the stored position (which changes a frame before the picture scrolls) only says which square we are near.
    int size[2]={(int)r32(VMAP)-15,(int)r32(VMAP+4)-14};auto fol=[&](int ax,int base,int reg,float prev)->float{int d=((reg-base)%16+16)%16,mv=((reg-wasReg[ax]+128)&255)-128,ob=wasBase[ax];wasReg[ax]=reg;wasBase[ax]=base;still[ax]=mv||ob!=base?0:still[ax]+1;
      // The position moves on at the very start of a step, while the picture still shows the square being left; and whoever stands still stands on a whole square. Both put us right again if we ever lose count.
      if(have&&was&&std::abs(base-ob)==16){int o=((reg-ob)%16+16)%16;return o<8?ob+o:ob+o-16;}
      if(d==0&&still[ax]>=6)return base;
      if(have&&was){float p=prev+mv;if(std::fabs(p-base)<=16&&((int)(p-base-d)%16)==0)return p;}
      if(!have||!was)return d<8?base+d:base+d-16;
      int at=(base+112-(ax?40:0))/16;   // crossed into the next map: we came in over its edge, so the picture still trails behind
      static const bool old=getenv("HD_NOHOP");if(d==0&&old)return at<=0?base-16:at>=size[ax]-1?base+16:base;/* a square off, for the check */if(d==0)return at<0||at>=size[ax]?base/* the stored place still stands on the square before the edge, and the picture with it */:at==0?base-16:at==size[ax]-1?base+16:base;return mv>0||(mv==0&&at<=0)?base+d-16:base+d;};
    camX=fol(0,bx,io(0x14)&255,camX);camY=fol(1,by,io(0x16)&255,camY);was=true;have=true;}else have=false;
  freeAfter();}
static bool rtHush=false;   // the unseen original hurries: nobody should hear that (only without the band)
static bool bandIs();static int bandMix(int16_t*,int);
int engineAudio(int16_t* out,int maxFrames){if(doorway::keeps)return doorway::sound(out,maxFrames);if(bandIs())return bandMix(out,maxFrames);blip_t* L=C->getAudioChannel(C,0);blip_t* R=C->getAudioChannel(C,1);int n=std::min(blip_samples_avail(L),maxFrames);blip_read_samples(L,out,n,1);blip_read_samples(R,out+1,n,1);{static float loud=1;for(int i=0;i<n;i++){loud+=((rtHush?0.f:1.f)-loud)*.004f;if(loud<.999f){out[2*i]*=loud;out[2*i+1]*=loud;}}}return n;}
int engineCameraError(){static int same=0,ox=0,oy=0;if(!have||r32(CB2)!=CB2_WORLD){same=0;return 0;}u32 s=r32(SB1);int bx=(int16_t)r16(s)*16-112,by=(int16_t)r16(s+2)*16-72;static float lx=0,ly=0;same=lx==camX&&ly==camY&&ox==bx&&oy==by?same+1:0;lx=camX;ly=camY;ox=bx;oy=by;return std::fabs(camX-bx)>16||std::fabs(camY-by)>16||(same>3&&(camX!=bx||camY!=by));}
void engineQuality(int q){q=std::max(0,std::min(2,q));if(q==qual)return;qual=q;SM=q==2?2560:q==1?1536:384;shAge=0;if(shTex){glBindTexture(GL_TEXTURE_2D,shTex);glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,SM,SM,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,0);}}
void enginePan(float x,float z){panX=x;panZ=z;}
static bool nobody=false;void engineNobody(bool on){nobody=on;}   // photos for the checks are taken without the characters
bool engineReport(const char* path){FILE* f=fopen(path,"w");if(!f||lastKind.empty()){if(f)fclose(f);return false;}int W=mapW+2*EXT;std::map<int,std::map<int,int>> use;std::map<int,int> kinds;std::map<std::pair<int,std::string>,int> doubt;
  for(int y=EXT;y<EXT+mapH;y++)for(int x=EXT;x<EXT+mapW;x++){int i=y*W+x,m=grid[i]&0x3ff,k=lastKind[i];use[m][k]++;kinds[k]++;auto K=[&](int X,int Y){return (int)lastKind[Y*W+X];};u32 art[256]={0};int op=0;if(k==3||k==4||k==9){here->cutArt(m,art,16);for(u32 p:art)op+=p!=0;}
    if((k==3||k==9)&&op>=236)doubt[{m,"stands up as a full square"}]++;if((k==3||k==9)&&op<12)doubt[{m,"almost nothing left after the cut-out"}]++;
    if(k==4&&!indoor){if(K(x-1,y)!=4&&K(x+1,y)!=4)doubt[{m,"building part one tile wide"}]++;int a=y;while(a>0&&K(x,a-1)==4)a--;int b=y;while(b<mapH+2*EXT-1&&K(x,b+1)==4)b++;if(b-a>7)doubt[{m,"very tall building column"}]++;auto top=[&](int X){int q=y;while(q>0&&K(X,q-1)==4)q--;return q;};if(K(x+1,y)==4&&std::abs(top(x+1)-a)>2)doubt[{m,"roof height jumps between neighbours"}]++;}}
  for(auto&u:use)if(u.second.size()>2)doubt[{u.first,"same tile treated in several ways"}]=(int)u.second.size();
  u32 s=r32(SB1);fprintf(f,"{\"map\":\"%d.%d\",\"primary\":\"%04x\",\"secondary\":\"%04x\",\"w\":%d,\"h\":%d,\"indoor\":%d,\"kinds\":{",r8(s+4),r8(s+5),curTs1&0xffff,curTs2&0xffff,mapW,mapH,(int)indoor);bool c=false;for(auto&q:kinds){fprintf(f,"%s\"%s\":%d",c?",":"",KINDS[q.first],q.second);c=true;}fprintf(f,"},\"doubts\":[");c=false;for(auto&d:doubt){fprintf(f,"%s[\"%03x\",\"%s\",%d]",c?",":"",d.first.first,d.first.second.c_str(),d.second);c=true;}fprintf(f,"]}\n");fclose(f);return true;}
#include <deque>
#include "letters.h"
#include "realtime.h"
#include <functional>
#include "clock.h"
#include "newcomers.h"
#include "wild.h"
#include "free.h"
#include "heal.h"
#include "evolve.h"
#include "evoui.h"
static bool stays(){return (rt.walkIn||(rt.won&&mate.who))&&palOn&&rt.mi==mate.mi&&rt.me.hp>0;}
static bool rtHook(){testMusic();if(!rt.on){if(rtVeil>0)rtVeil-=1/22.f;rtTail(1/60.f);return false;}if((!rt.stop||!stillList())&&!choosing())T+=rtGo()/60.f;rtStep();return true;}
static void rtWatch(){static bool was=false;
#if !TARGET_OS_IPHONE
  {static int n=0;const char* p=getenv("HD_SAVEFIGHT");bool b=gameStartsBattle();if(p&&n>=0&&(b||(getenv("HD_SAVEEARLY")&&(n++ +atoi(getenv("HD_SAVEEARLY")))%64==0))){if(b){n=-1;printf("a battle starts\n");}if(!b||!getenv("HD_SAVEEARLY"))engineState(p,true);}}   // test: a state for the phone that opens on an encounter (or a second before one)
#endif
  bool now=rtWanted&&gameStartsBattle();u32 kind=r32(0x02022B4C)&~4u;if(!getenv("HD_NODOUBLE")&&kind==8&&r8(0x0823EAC8+40*r16(0x020386AE)+24))kind|=1;   // two against two: the game itself marks that only later, while it makes the other team
#if !TARGET_OS_IPHONE
  if(now&&!was&&kind==8&&getenv("HD_FOE"))C->busWrite16(C,0x020386AE,atoi(getenv("HD_FOE")));   // test: another trainer's team
#endif
  if(now&&!was&&getenv("HD_RTDBG"))printf("a battle starts: kind %x, area seen %d, on foot %d, first able %d, party %d\n",kind,seenLayout==(int)r32(MAPHDR),r8(0x02037078),nextAble(-1),r8(0x02024029));
  // The very first fight, with the rival in the professor's laboratory, is an ordinary trainer's fight with a lesson laid over it: the professor speaks in between and holds the menu himself.
  // Once the fight is ours that mark is taken away, so the unseen battle behind it is a plain one. What comes after it (a lost fight goes on too, the creature is healed) hangs on the script, not on the mark.
  const u32 LESSON=0x10;static const bool lesson=getenv("HD_LESSON");/* as it was, for the checks */const bool first=kind==(8|LESSON)&&!lesson;
  // Creatures that stand on the map and are met by talking to them: 0x20000 the ones a script starts (Snorlax, Hypno, the electric balls), 0x42000 the legendary ones (0x2000 alone is the ghost of the tower, whose fight is a story of its own and stays as it is). For the battle itself they are ordinary wild creatures;
  // the marks only choose music and opening. What becomes of them afterwards the script decides from the outcome, and that comes from the unseen battle as always.
  static const bool turns=getenv("HD_STANDTURNS");/* as it was, for the checks */const bool standing=!turns&&(kind==0x20000||kind==0x42000),shown=kind==TUTOR&&tutorOn();
  if(now&&!was&&seenLayout&&seenLayout==(int)r32(MAPHDR)&&(kind==0||kind==8||first||standing||shown)&&(r8(0x02037078)&1)&&nextAble(-1)>=0){
    rtTrainer=kind!=0&&!standing&&!shown;
    if(rtBegin(true)){if(standing){rt.special=!getenv("HD_NOSPECIAL");if(rt.self&&rt.special)rt.wits=playSpecial;standEnter();}wildEnter();if(shown)tutorEnter();if(first)w32(0x02022B4C,r32(0x02022B4C)&~LESSON);}}
  was=now;}   // an ordinary wild creature or a single trainer met on foot, and a creature that can fight; everything else keeps the game's own battle, and so does a stored game that opens in the middle of an encounter, before its area was ever drawn
void engineRealtime(bool on,bool autopilot){rtWanted=on;rtBotOn=autopilot;}
void engineRtInput(const RtInput& in){rtIn=in;}
void engineRtSelf(bool on){rtSelfWanted=on;}
#if !TARGET_OS_IPHONE
#include "balance.h"
int engineRtFighter(){return rt.on?rt.mi:-1;}
bool engineRtChoosing(){return choosing();}
float engineRtSum(){float s=rt.T+T;for(const RtMon*m:{&rt.me,&rt.foe}){s+=m->p.x*3+m->p.y*5+m->p.z*7+m->hp+m->t;for(float c:m->cd)s+=c;}return s+rt.shots.size();}
#endif
void engineRtStop(){bandOff();rt=Rt();ctForget();chooseForget();rtVeil=0;kept.on=false;wildClear();wArea=-1;}
void engineWild(bool creatures,bool companion){wildOn=creatures;palOn=companion;}
void engineRtLook(const RtLook* l){rtOwn=l!=nullptr;if(l)rtLk=*l;}
void engineRtPad(RtPadInfo& o){o=RtPadInfo();o.phase=engineRtPhase();if(!rt.on)return;for(int i=0;i<4;i++){o.go[i]=cerBtn[i];o.stop[i]=rt.phase==P_EVO?evoBtn[i]:0;o.name[i]=cerNick[i];}o.team=!rt.trainer?0:rt.self||nextAble(rt.mi)<0?1:2;   // playing as the creature has its own button for the next one
  o.choosing=choosing();o.cards=choose.n;std::copy(&choose.box[0][0],&choose.box[0][0]+24,&o.card[0][0]);std::copy(choose.back,choose.back+4,o.cardBack);o.shows=cerOn();o.vis=rt.phase==P_FIGHT||rt.phase==P_NEXT?1-ease(choose.show):rt.phase==P_INTRO||rt.won?fightVis():rt.phase==P_WIN||(rt.phase==P_LOSE&&!rt.fled)?1-ease((rt.t-.5f)/.4f):0;o.dodge=cl01(rt.self?rt.hopT/std::max(.1f,rt.hopMax):rt.hrollCd);o.back=rt.back;o.buzz=rt.buzz;rt.buzz=0;
  for(int i=0;i<4&&i<(int)rt.me.m.size();i++){auto&q=o.mv[i];const RtMove&m=rt.me.m[i];snprintf(q.name,16,"%s",m.name.c_str());V3 c=TYPEC[m.type%18];q.r=c.x;q.g=c.y;q.b=c.z;q.cd=rt.me.cd[i];q.cdMax=std::max(.1f,rt.me.cdM[i]);q.has=true;q.act=(rt.me.mv==i&&rt.me.st>=S_GO&&rt.me.st<=S_STRIKE)||rt.order==i;}}
void engineTestReport(){u32 a=sub(PARTY,1),q=dec(PARTY,a),w=dec(PARTY,a+4),p=dec(PARTY,a+8);printf("  now: callback %x, creature %d level %d, health %d/%d, condition %x, moves %d/%d %d/%d %d/%d %d/%d, party %d, outcome %d, foe health %d\n",r32(CB2),dec(PARTY,sub(PARTY,0))&0xffff,r8(PARTY+0x54),r16(PARTY+0x56),r16(PARTY+0x58),r32(PARTY+0x50),q&0xffff,p&255,q>>16,p>>8&255,w&0xffff,p>>16&255,w>>16,p>>24,r8(0x02024029),r8(0x02023E8A),r16(BF+0x28));}
void engineTestMon(const char* spec){std::vector<int> v;for(const char*q=spec;q&&*q;){v.push_back(atoi(q));q=strchr(q,',');if(q)q++;}if(v.size()<4)return;const u32 buf=0x02021D18;const char*at=strchr(spec,'@');const u32 PARTY=::PARTY+100*(at?atoi(at+1):0);   /* "@1": the second of the team */auto set=[&](int f,u32 x){C->busWrite32(C,buf,x);callGame(0x0804037C,PARTY,f,buf);};
  int g=r8(0x08254784+28*v[0]+19);set(11,v[0]);callGame(0x0804037C,PARTY,2,0x08245EE0+11*v[0]);set(25,r32(0x08253ae4+404*g+4*(v[1]+1))-v[2]);for(int i=0;i<4;i++){int m=i+4<(int)v.size()?v[i+4]:0;set(13+i,m);set(17+i,m?r8(0x08250C04+12*m+4):0);}callGame(0x0803E47C,PARTY);w16(PARTY+0x56,v[3]?v[3]:r16(PARTY+0x58));if(getenv("HD_STATUS"))w32(PARTY+0x50,atoi(getenv("HD_STATUS")));if(getenv("HD_BALLS"))callGame(0x0809A084,4,atoi(getenv("HD_BALLS")));
  printf("test creature %d level %d, health %d/%d, experience %u\n",dec(PARTY,sub(PARTY,0))&0xffff,r8(PARTY+0x54),r16(PARTY+0x56),r16(PARTY+0x58),monExp(PARTY));}
bool engineTestTrainer(int n){std::vector<std::pair<int,int>> v;u32 me=0x02036E38+0x24*r8(0x02037078+5);int mx=(int16_t)r16(me+0x10),my=(int16_t)r16(me+0x12);for(int i=0;i<16;i++){u32 o=0x02036E38+0x24*i;if(!(r8(o)&1)||o==me||!r8(o+7))continue;int x=(int16_t)r16(o+0x10),y=(int16_t)r16(o+0x12);v.push_back({abs(x-mx)+abs(y-my),i});}std::sort(v.begin(),v.end());for(auto&q:v)if(getenv("HD_RTDBG"))printf("trainer object %d, %d squares away\n",q.second,q.first);if(n>=(int)v.size())return false;int id=v[n].second;
  callGame(0x0805FC38,id);u32 sc=callRet;printf("trainer object %d script %x: %02x type %d number %d\n",id,sc,r8(sc),r8(sc+1),r16(sc+2));if(r8(sc)!=0x5c)return false;callGame(0x08080334,id,sc);return true;}
// test: the way to the nearest trainer who has not fought yet, one step at a time
uint32_t engineTestSeek(){static int n=0,skip=-1;if(skip<0)skip=getenv("HD_SEEK")?atoi(getenv("HD_SEEK")):0;if(r32(CB2)!=CB2_WORLD)return 0;n++;u32 me=0x02036E38+0x24*r8(0x02037078+5);int mx=(int16_t)r16(me+0x10)-7,my=(int16_t)r16(me+0x12)-7;std::map<std::pair<int,int>,int> seen,npc;std::vector<std::pair<int,std::pair<int,int>>> go;if(getenv("HD_LOCAL")){u32 ev=r32(MAPHDR+4),t=r32(ev+4);for(int i=0;i<r8(ev);i++)if(r8(t+24*i)==atoi(getenv("HD_LOCAL")))go.push_back({0,{(int16_t)r16(t+24*i+4),(int16_t)r16(t+24*i+6)}});}for(int i=0;i<16;i++){u32 o=0x02036E38+0x24*i;if(!(r8(o)&1)||o==me)continue;std::pair<int,int> p{(int16_t)r16(o+0x10)-7,(int16_t)r16(o+0x12)-7};npc[p]=1;if(!getenv("HD_LOCAL")&&r8(o+7))go.push_back({abs(p.first-mx)+abs(p.second-my),p});}std::sort(go.begin(),go.end());if((int)go.size()<=skip)return n%14<3?1:0;auto T=go[skip].second;
  static const int DX[4]={1,-1,0,0},DY[4]={0,0,-1,1};static const u32 KEY[4]={16,32,64,128};std::vector<std::pair<int,int>> q{T};seen[T]=0;for(size_t i=0;i<q.size()&&q.size()<4000;i++)for(int d=0;d<4;d++){std::pair<int,int> p{q[i].first+DX[d],q[i].second+DY[d]};if(seen.count(p)||p.first<0||p.second<0||p.first>=mapW||p.second>=mapH)continue;if(p!=std::make_pair(mx,my)&&(npc.count(p)||cellSolid(p.first,p.second)))continue;seen[p]=seen[q[i]]+1;q.push_back(p);}
  int best=1<<20,k=-1;for(int d=0;d<4;d++){std::pair<int,int> p{mx+DX[d],my+DY[d]};if(seen.count(p)&&seen[p]<best){best=seen[p];k=d;}}if(k<0)return n%14<3?1:0;return best==0?(n%24<8?KEY[k]:n%24<14?1:0):KEY[k]|(n%30<3?1:0);}
void engineTestName(const char*n){u32 a=r32(0x0300500C);for(int i=0;i<8;i++){char c=i<(int)strlen(n)?n[i]:0;w8(a+i,!c?0xff:c>=97?c-97+0xD5:c-65+0xBB);if(!c)break;}}
void engineTestHealth(const char*spec){int i=0;for(const char*q=spec;q&&*q&&i<6;i++){if(atoi(q)>=0)w16(PARTY+100*i+0x56,atoi(q));q=strchr(q,',');if(q)q++;}}
void engineTestParty(const char* spec){if(spec&&*spec=='!'){/* only the first stays; and the other boy gets a name */spec++;engineTestName("Red");C->busWrite16(C,r32(0x0300500C)+0x0E,31);w8(r32(0x0300500C)+0x10,42);{const char*nk="CHARIZARD";for(int i=0;i<10;i++)w8(PARTY+8+i,i<9?nk[i]-65+0xBB:0xff);}w8(0x02024029,1);for(int i=100;i<600;i+=4)C->busWrite32(C,PARTY+i,0);printf("rival %s\n",gtext(r32(SB1)+0x3A4C,7).c_str());const u8 nm[5]={0xBC,0xE0,0xE9,0xD9,0xff};for(int i=0;i<5;i++)w8(r32(SB1)+0x3A4C+i,nm[i]);}callCap=20000000;if(const char*kit=getenv("HD_KIT")){for(int fl:{0x828,0x829})callGame(0x0806E680,fl);callGame(0x0809A084,4,12);for(int i=13;i<=30;i+=3)callGame(0x0809A084,i,atoi(kit)+i%5);for(int i:{350,361,289,300,133,140})callGame(0x0809A084,i,2);u32 k=r32(r32(0x0300500C)+0xF20);C->busWrite32(C,r32(SB1)+0x290,24680^k);}if(getenv("HD_POTION"))callGame(0x0809A084,13,atoi(getenv("HD_POTION")));if(getenv("HD_BALLS")){const char*b=getenv("HD_BALLS");callGame(0x0809A084,atoi(b),strchr(b,',')?atoi(strchr(b,',')+1):5);}for(const char*q=spec;q&&*q;){int sp=atoi(q);q=strchr(q,',');int lv=q?atoi(q+1):5;callGame(0x080A011C,sp,lv,0);q=q?strchr(q,';'):nullptr;if(q)q++;}callCap=600000;}
static void testLog(){static bool on=getenv("HD_TLOG");if(!on)return;static u32 cb=0,ctl=0,idx=0,ip=0;static std::string str;static int n=0;n++;u32 a=r32(CB2),b=r32(0x03004FE0),c=r16(0x02023BCE)|r16(0x02023BD0)<<16;u32 i=r32(0x02023D74);std::string s=gtext(0x0202298C,150);if(a!=cb||c!=idx||(b!=ctl&&(b&~1u)!=0x0802E3B4&&a==0x08011101)||s!=str)printf("t%d cb %x ctl %x own %d(%d) foe %d(%d) outcome %d script %x \"%s\"\n",n,a,b,c&0xffff,r16(0x02023BE4+0x28),c>>16,r16(0x02023BE4+0x58+0x28),r8(0x02023E8A),i,s!=str?s.c_str():"");cb=a;ctl=b;idx=c;ip=i;str=s;(void)ip;}
// how much room a fight has: squares the hero can walk to within four and a half, and how much of them the camera sees
bool engineRtRoom(float&squares,float&seen,char*who,int n){if(!rt.on)return false;const V3 m=rt.start;std::set<std::pair<int,int>> had;std::vector<std::pair<int,int>> q{{0,0}};had.insert(q[0]);int ok=0;const int W=RW,H=RH;std::vector<float> z((size_t)W*H);glBindFramebuffer(GL_READ_FRAMEBUFFER,scF);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,W,H,GL_DEPTH_COMPONENT,GL_FLOAT,z.data());
  const M4&v=insp.vp;auto lin=[](float d){d=d*2-1;return 2.f*120/(121-d*119);};int on=0;
  for(size_t i=0;i<q.size();i++){const V3 p=rt.hero+V3{q[i].first*.5f,0,q[i].second*.5f};for(auto d:{std::make_pair(1,0),std::make_pair(-1,0),std::make_pair(0,1),std::make_pair(0,-1)}){std::pair<int,int> t{q[i].first+d.first,q[i].second+d.second};const V3 a=rt.hero+V3{t.first*.5f,0,t.second*.5f};if(had.count(t)||flat(a,m)>4.5f)continue;had.insert(t);heroWalks=true;const bool bad=(inWay(a,.24f,false)&~1)>0;heroWalks=false;if(!bad)q.push_back(t);}
    const V3 h=p+V3{0,.75f,0};float c[4];for(int r=0;r<4;r++)c[r]=v.m[r]*h.x+v.m[4+r]*h.y+v.m[8+r]*h.z+v.m[12+r];const int X=(int)((c[0]/c[3]*.5f+.5f)*W),Y=(int)((c[1]/c[3]*.5f+.5f)*H);if(X<0||Y<0||X>=W||Y>=H)continue;on++;ok+=lin(z[(size_t)Y*W+X])>c[3]-.45f;}
  squares=q.size()*.25f;seen=on?(float)ok/on:0;snprintf(who,n,"%s",rt.bossName.c_str());return true;}
int engineRtPhase(){return rt.on?rt.phase:-1;}
bool engineTestEvo(int& hundredths,int& slot,bool& read){if(!evoOn())return false;hundredths=(int)(ev.t*100);slot=ev.slot;read=cerBtn[2]>0;return true;}
float engineRtApart(){const float t=apartLongest;apartLongest=apartNow=0;return t;}
int engineWalking(){return r32(CB2)!=CB2_WORLD?0:!rt.on&&!wLocked()&&(r8(0x02037078)&1)?2:1;}
// The hero can run from the first step (the owner's wish, 2026-12-24). In the original the professor's helper brings the shoes at the east end of the third town, after the first leader. Here the game is told that this
// has already happened: the mark for the shoes is set, the town's story number goes on from 1 (helper waits) to 2 (helper was here), and the helper's own mark hides him. Nothing else hangs on that meeting.
// It holds for a new game and for any stored one; the numbers are the ones the game itself writes, so a stored game stays an ordinary one. HD_NOSHOES=1 brings the original back, for the checks.
static void shoesNow(){static const bool off=getenv("HD_NOSHOES");const u32 b=r32(SB1);if(off||b>>24!=2||r32(CB2)!=CB2_WORLD)return;
  auto mark=[&](int f){const u32 a=b+0xEE0+f/8;const u8 v=r8(a);if(!(v>>(f&7)&1))w8(a,v|1<<(f&7));};mark(0x82F);const u32 story=b+0x1000+2*0x6C;if(r16(story)!=1||wLocked())return;   // while he is talking (a game kept in the middle of it) he may finish
  w16(story,2);mark(0x92);for(int i=0;i<16;i++){const u32 o=0x02036E38+0x24*i;if(r8(o)&1&&r8(o+8)==7&&r8(o+9)==2&&r8(o+10)==3){callGame(0x0805E4C8,7,2,3);break;}}}   // a game stored while he already stood there: he goes
bool engineShoes(){return r8(r32(SB1)+0xEE0+0x82F/8)>>(0x82F&7)&1;}
void engineDuel(const char* a,const char* b){auto rd=[](const char* s,int&sp,int&lv,std::vector<int>&m){std::vector<int> v;for(const char*q=s;q&&*q;){v.push_back(atoi(q));q=strchr(q,',');if(q)q++;}sp=v.size()?v[0]:0;lv=v.size()>1?v[1]:10;if(v.size()>2)m.assign(v.begin()+2,v.end());};rtTrainer=false;int s1,l1,s2,l2;std::vector<int> m1,m2;rd(a,s1,l1,m1);rd(b,s2,l2,m2);rtBegin(false,s1,l1,m1,s2,l2,m2);rtBGM(298);}
static void blit(GLuint p,GLuint target,int w,int h,float x0,float y0,float x1,float y1,bool over);
#include "calm.h"
static GLuint worldShader(bool ground,bool inside){
  GLuint&p=worldP[lookOn*4+ground*2+inside];
  if(!p)p=prog(WVS,WFS,"",("#define look "+std::to_string(lookOn)+"\n#define inside "+std::to_string((int)inside)+"\n"+(ground?"#define GROUND\n":"")).c_str());
  if(!ground&&inside&&!worldP[lookOn*4+3])worldShader(true,true);   // the first room is entered while the screen is dark: the moment to get ready for a leader's fight as well, and for the original's own fight screen
  if(inside)finishShader(0);
  return p;}
// The same for what is closed all over (pack.h): a shader that never throws a dot away, so that the chip only works on what is seen, and without the kinds that have a drawing with holes
static GLuint closedShader(bool inside){static std::map<int,GLuint> L;GLuint&p=L[lookOn*2+inside];if(p)return p;std::string s=WFS;auto swap=[&](const char*a,const char*b){for(size_t q;(q=s.find(a))!=s.npos;)s.replace(q,strlen(a),b);};
  swap("discard;",";");for(const char*k:{"k==10","k==11","k==12","k==13","k==14","k==0","k==2","k==4","k==5","k==6","k==7"})swap(k,"false");swap("k!=4","true");
  return p=prog(WVS,s.c_str(),"",("#define look "+std::to_string(lookOn)+"\n#define inside "+std::to_string((int)inside)+"\n").c_str());}
static GLuint finishShader(int look){const bool c=calm.on;GLuint&p=finishP[look*2+c];if(!p)p=prog(QVS,PFS,DEPTHFN,("#define look "+std::to_string(look)+"\n#define calmed "+std::to_string((int)c)+"\n").c_str());return p;}   // calmed: corners and mirrors are already in the picture (calm.h)
void engineGL(){rtGL();lettersInit((const u8*)gba()->memory.rom);worldP.clear();finishP.clear();for(int i:{0,1})shadeP[i]=prog(WVS,SFS,"",i?"#define GROUND\n":"");ps=shadeP[0];shadeClosed=prog(WVS,"void main(){}");pw=0;pb=prog(QVS,BFS);pp=finishShader(lookOn);ph1=prog(QVS,HFS,DEPTHFN);pd=prog(QVS,DFS);pa=prog(QVS,AFS);pr_=prog(QVS,RFS);calmGL();pt=prog(QVS,TFS);miniGL();
  glGenVertexArrays(1,&emptyVao);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);{GLuint pn=prog(QVS,NFS);meadT=tex(2048,2048,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,GL_NEAREST);cldT=tex(256,256,GL_R8,GL_RED,GL_UNSIGNED_BYTE,GL_LINEAR);int w=0;for(GLuint t:{meadT,cldT}){GLuint f=fbo(t,0);glUseProgram(pn);glUniform1i(glGetUniformLocation(pn,"what"),w);blit(pn,f,w?256:2048,w?256:2048,-1,-1,1,1,false);glBindTexture(GL_TEXTURE_2D,t);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glDeleteFramebuffers(1,&f);w++;}glDeleteProgram(pn);}
  dsTex=tex(DS,DS,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);dsF=fbo(0,dsTex);shAge=0;
  cellHas.clear();spriteTex=tex(512,(int)SPRH,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,GL_NEAREST);hudTex=tex(240,160,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,GL_NEAREST);frameTex=tex(240,160,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,GL_NEAREST);softTex=tex(240,160,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,GL_LINEAR);
  shTex=tex(SM,SM,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);shF=fbo(0,shTex);dummyTex=tex(1,1,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
  GLuint* v[2]={&dynVao,&arenaVao};GLuint* b[2]={&dynVbo,&arenaVbo};for(int i=0;i<2;i++){glGenVertexArrays(1,v[i]);glGenBuffers(1,b[i]);glBindVertexArray(*v[i]);glBindBuffer(GL_ARRAY_BUFFER,*b[i]);attribs();}worldHash=texHash=0;arenaKind=-1;curW=curH=0;}
// Telling the phone's graphics chip that the old contents do not matter saves it from loading them back
#if defined(GL_ES_VERSION_3_0)
#define FORGET() {GLenum q=GL_COLOR_ATTACHMENT0;glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&q);}
#else
#define FORGET()
#endif
static void blit(GLuint p,GLuint target,int w,int h,float x0,float y0,float x1,float y1,bool over=false){glBindFramebuffer(GL_FRAMEBUFFER,target);const int up=target==finOf?finUp:0;if(!over&&!up)FORGET();glViewport(0,up,w,h);glUseProgram(p);glUniform4f(U(p,"rect"),x0,y0,x1,y1);glBindVertexArray(emptyVao);glDrawArrays(GL_TRIANGLE_STRIP,0,4);}

#include "modern.h"
bool engineTalks(){if(r32(CB2)!=CB2_WORLD||rt.on||!wLocked())return false;for(int i=0;i<32;i++)if((modernOn?mwin[i].on&&!mwin[i].L.empty():mdRead(i))&&!(mwin[i].x<40&&mwin[i].y<24&&mwin[i].h<=24)/* the sign with the name of the place */)return true;return false;}
int engineTestLost(){return mdLost;}
#include "touch.h"
#include "hand.h"
#include "minimap.h"
#include "healui.h"
#include "starter.h"
#include "hall.h"
#include "hallui.h"
EngineInfo engineRender(GLuint fin,const EngineView& v,int mode,float zoom,bool classic){
  clockMode=mode;const int part_=clockPart(),tod=part_==3?2:part_==2?1:0;
  finUp=v.below;finOf=fin;if(finUp){glBindFramebuffer(GL_FRAMEBUFFER,fin);glClearColor(.05f,.07f,.13f,1);glClear(GL_COLOR_BUFFER_BIT);}
  int ww=v.w,wh=v.h;EngineInfo info;u32 cb=r32(CB2);info.fps=0;
  static float curS=0;if(ww!=curW||wh!=curH||v.scale!=curS){curS=v.scale;curW=ww;curH=wh;RW=std::max(16,(int)(ww*v.scale));RH=std::max(16,(int)(wh*v.scale));GLuint ts[]={colT,depT,b1T,b2T,aoT,hcT,dfT},fs[]={scF,b1F,b2F,aoF,hcF,dfF};if(colT){glDeleteTextures(7,ts);glDeleteFramebuffers(6,fs);}aoT=tex(RW/2,RH/2,GL_R8,GL_RED,GL_UNSIGNED_BYTE,GL_LINEAR);aoF=fbo(aoT,0);hcT=tex(RW/2,RH/2,GL_RGBA16F,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR);dfT=tex(RW/2,RH/2,GL_RGBA16F,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR);hcF=fbo(hcT,0);dfF=fbo(dfT,0);colT=tex(RW,RH,GL_RGBA16F,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR);depT=tex(RW,RH,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,GL_NEAREST);scF=fbo(colT,depT);b1T=tex(ww/4,wh/4,GL_RGBA16F,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR);b2T=tex(ww/4,wh/4,GL_RGBA16F,GL_RGBA,GL_HALF_FLOAT,GL_LINEAR);b1F=fbo(b1T,0);b2F=fbo(b2T,0);}
  // the game's own 240x160 area, fitted inside the part of the screen that touch controls leave free
  float fw=v.r-v.l,fh=v.b-v.t,fit=std::min(fh/160.f,fw/240.f);auto region=[&](float k,float ay,float&cx,float&cy,float&hx,float&hy){float s=fit*k;hx=240*s/ww;hy=160*s/wh;cx=(v.l+v.r)/ww-1;float top=1-2*v.t/wh,bot=1-2*v.b/wh;cy=(bot+hy)+(top-bot-2*hy)*ay;};
  bool world=!classic&&(rt.on||(cb==CB2_WORLD&&(r32(MAPHDR)>>24)==8&&(int)r32(VMAP)>14)),battle=!classic&&!rt.on&&cb==0x08011101&&!(io(0)>>7&1)&&(io(0)&7)==0&&!taskRuns(0x08106BE8);/* the page of the book about a creature just caught is a screen of its own, although the fight still runs */info.world=world;info.battle=battle;insp.world=world;glDisable(GL_BLEND);
  float cx,cy,hx,hy;
  lap(-1);profN++;
  if(world||battle){
    double su=1,sf=1;u32 ph=2166136261u;if(!rt.on)for(int i=0;i<512;i++){u16 u=r16(PAL_RAW+2*i),f=r16(PAL_FADED+2*i);pal[i]=rgb(battle?f:u);if(i<208&&(i&15)){su+=(u&31)+(u>>5&31)+(u>>10&31);sf+=(f&31)+(f>>5&31)+(f>>10&31);}ph=(ph^u)*16777619u;}
    static int pale0=0;float ratio=sf/su;if(battle){float mx=0,pale=9;for(int p=0;p<32;p++){float a=0,b=0;for(int i=1;i<16;i++){u16 u=r16(PAL_RAW+2*(p*16+i)),f=r16(PAL_FADED+2*(p*16+i));a+=(u&31)+(u>>5&31)+(u>>10&31);b+=(f&31)+(f>>5&31)+(f>>10&31);}if(a>60)mx=std::max(mx,std::min(1.f,b/a));if(a>60&&a<1000)pale=std::min(pale,cl01((b-a)/(1395-a)));}if(pale<2&&pale>.95f)pale0=40;else if(pale0>0){pale0=pale<.1f?pale0-1:0;if(pale0)pale=1;}ratio=mx;if(pale<2)ratio*=1-ease(pale);}else pale0=0;   /* everything turns white, every colour of it: the original changes to another screen that way. Ours goes dark instead, or the arena would stay behind the white boxes */
    float fade=lightNow=std::min(1.f,ratio),white=ratio>1.02f?std::min(1.0,(sf-su)/(195*93.0-su)):0;if(fade>.97f)fade=1;if(battle)white*=.6f;static int since=0;since=battle?since+1:0;float curtain=1;if(battle&&since<120&&(io(0)>>13&1)){u32 v=io(0x44);float open=((int)(v&255)-(int)(v>>8&255))/70.f;curtain=std::max(0.f,std::min(1.f,open));fade*=curtain;}static const bool blink=getenv("HD_BLINK");/* as up to build 26, for the checks: every real-time fight went black for a moment, since the unseen battle behind it dims its own picture */if((!rt.on||blink)&&(io(0x50)&0xff)==0xff){float dim=1-std::min(16,io(0x54)&31)/16.f;curtain*=dim;fade*=dim;if(!battle)lightNow=fade;}   /* darkened by the hardware, as on the way back from the bag */if(world&&doorway::now.on&&!rt.on){fade=lightNow=doorway::now.light;white=0;}   /* the original opens its picture like a curtain, ours grows brighter over the same time */
    static int mt;if(!rt.on||!here){curLayout=r32(MAPHDR);curTs1=r32(curLayout+0x10);curTs2=r32(curLayout+0x14);mapW=r32(curLayout);mapH=r32(curLayout+4);mt=r8(MAPHDR+0x17);if(mt==8&&curTs2==0x082d4b24)mt=3;if(mt==4&&r32(SB1)&&r16(r32(SB1)+4)==(37<<8|2))mt=3;/* the top of Navel Rock lies under the open sky *//* the harbour lies in the open, although the game calls it a room */if(!world&&(int)curLayout!=(here?(int)here->curLayout:0))seenLayout=0;}Mesh dyn;std::vector<V3> dynFoot;V3 foc,eye,heroAt{0,0,0};static Ground sight;V3 org{0,0,0};M4 vp,prM;float dist,dead=2.6f;int ak=0;
    if(world){
      if(!rt.on||!here){int id=r8(r32(SB1)+4)<<8|r8(r32(SB1)+5);u32 wh2=curLayout*31+id;{int n=r32(VMAP)*r32(VMAP+4);const u16* q=(u16*)((u8*)gba()->memory.wram+(r32(VMAP+8)&0x3ffff));if(n<0x2800)for(int i=0;i<n;i++)wh2=(wh2^q[i])*16777619u;}
      lap(11);if(wh2!=worldHash||!here)worldHash=arrive(id,curLayout)?wh2:0;seenLayout=curLayout;indoor=here->indoor;lap(0);
      }region(.90f,0,cx,cy,hx,hy);
      if(here->gx)org={here->gx-4800.f,0,here->gy-4800.f};const V3 now=walkAt();heroAt=rt.on?V3{rt.hero.x,0,rt.hero.z+.12f}:V3{now.x,0,now.z+.12f};
      foc={now.x+panX,.6f,now.z+.12f+panZ};if(looks(L_BLUR))dead=3.9f;static const float lowIn=getenv("HD_PIN")?atof(getenv("HD_PIN")):.67f,lowOut=getenv("HD_POUT")?atof(getenv("HD_POUT")):.62f;float pitch=looks(L_LOW)?(indoor?lowIn:lowOut):.70f,as=(float)ww/wh;float base=indoor?17.f:21.f;if(rt.on){float k=rt.shake*rt.shake*1.4f;foc={rt.cx+std::sin(rt.T*71)*k,rt.cy+eliteLift+std::sin(rt.T*83)*k*.6f,rt.cz+std::cos(rt.T*64)*k};pitch=rt.pitch;base*=rt.cd/21;dead=rt.phase==P_INTRO&&!rt.trainer&&rt.cer>0&&rt.cer<WILD_OPENS+.3f?7.f:rt.phase==P_INTRO&&isElite()&&ar.t>0?9.f:3.6f;}float yaw=0;if(!rt.on){healCam(foc,pitch,base,as);stCam(foc,pitch,base,yaw);}hallCam(foc,pitch,base,as);dist=base*zoom*std::max(1.f,1.15f/as);rtMid=(v.t+v.b)/2/wh;rtSpan=.479f*dist/std::sin(pitch);eye=foc+V3{std::sin(yaw)*std::cos(pitch)*dist,std::sin(pitch)*dist,std::cos(yaw)*std::cos(pitch)*dist};M4 pr=persp(.47f,as,1,120);pr.m[8]=-((v.l+v.r)/ww-1)*.5f;pr.m[9]=-(1-(v.t+v.b)/wh)*.8f;rtOffX=-pr.m[8];rtOffY=-pr.m[9];prM=pr;vp=mul(pr,look(eye,foc));
      // the piece of ground on the screen
      {V3 f=norm(foc-eye),s=norm(cross(f,{0,1,0})),u=cross(s,f);sight={1e9f,1e9f,-1e9f,-1e9f};for(int i=0;i<4;i++){V3 d=f+s*(((i&1?1:-1)+pr.m[8])/pr.m[0])+u*(((i&2?1:-1)+pr.m[9])/pr.m[5]);float t=d.y<-.01f?-eye.y/d.y:1e9f;t=std::min(t,60/std::sqrt(d.x*d.x+d.z*d.z));float x=eye.x+d.x*t,z=eye.z+d.z*t;sight={std::min(sight.x0,x),std::min(sight.z0,z),std::max(sight.x1,x),std::max(sight.z1,z)};}if(world)seenGround=sight;seenArea=here?here->id:-1;}
      scenery(sight);lap(0);
      u32 th=ph;{const u32* q=(u32*)gba()->video.vram;for(int i=0;i<0x8000/4;i++)th=(th^q[i])*16777619u;}bool all=th!=texHash||(here->stream&&!here->settled);texHash=th;for(auto&s:stand)if(s.a->ready&&(all||!s.a->tex)&&!rt.on)s.a->paint((const u8*)gba()->video.vram,pal,s.a==here);lap(1);
      if(!rt.on){updateHud();lap(2);updateSprites();if(healQuiet()||stHolds()||handHides())std::fill(hud.begin(),hud.end(),0);freeSprites();folk(sight);sendSprites();lap(3);}else std::fill(hud.begin(),hud.end(),0);static const bool lostMate=getenv("HD_LOSTMATE");/* brings the unseen companion back, for the checks */if(slotsLost){slotsLost=false;if(!lostMate){auto kept_=slotKept;for(auto&q:kept_)putSlot(q.first,q.second);}}for(auto&q:rtPend)putSlot(q.first,q.second);rtPend.clear();
      // height of the floor or furniture under a character, blended while it steps from one square to the next
      auto lift=[&](const Spr&s)->float{if(!indoor||elev.empty())return 0;int gridW=mapW+2*EXT;float gx=(camX+s.x+s.dx+s.w*.5f-8)/16,gy=(camY+s.y+s.dy+s.h+s.base+s.hop-16)/16;auto at=[&](int X,int Y){int cx=X+EXT,cy=Y+EXT;size_t j=(size_t)cy*gridW+cx;if(cx<0||cy<0||cx>=gridW||j>=elev.size())return 0.f;return s.h<=16||!(grid[j]>>10&3)?elev[j]:0.f;};int X=(int)std::floor(gx+.02f),Y=(int)std::floor(gy+.02f);float fx=std::max(0.f,gx-X),fy=std::max(0.f,gy-Y);if(fx<.04f)fx=0;if(fy<.04f)fy=0;return at(X,Y)*(1-fx)*(1-fy)+(fx>0?at(X+1,Y)*fx*(1-fy):0)+(fy>0?at(X,Y+1)*(1-fx)*fy:0)+(fx>0&&fy>0?at(X+1,Y+1)*fx*fy:0);};
      auto solidUnder=[&](const Spr&s){int cx=(int)std::floor((camX+s.x+s.dx+s.w*.5f)/16)+EXT,cy=(int)std::floor((camY+s.y+s.dy+s.h+s.base+s.hop-8)/16)+EXT,gw=mapW+2*EXT;size_t j=(size_t)cy*gw+cx;return cx>=0&&cy>=0&&cx<gw&&j<grid.size()&&(grid[j]>>10&3);};
      if(!nobody)for(auto&s:sprs){if(healHides(s)||stHides(s)||hallHides(s.id))continue;UV t{((s.slot%8)*64+.02f)/512,((s.slot/8)*64+.02f)/SPRH,((s.slot%8)*64+s.w-.02f)/512,((s.slot/8)*64+s.h-.02f)/SPRH};float x=(camX+s.x+s.dx)/16,w=s.w/16.f,h=s.h/16.f;size_t f=dyn.size();
        if(s.cls==S_FLAT){float z=(camY+s.y+s.dy)/16,y=.014f+(lastKind.empty()?0:[&]{int cx=(int)std::floor(x+w*.5f)+EXT,cy=(int)std::floor(z+h*.5f)+EXT,gw=mapW+2*EXT;return cx>=0&&cy>=0&&cx<gw&&(size_t)(cy*gw+cx)<lastKind.size()&&lastKind[cy*gw+cx]==2?-.22f:0.f;}());s.wx=x+w*.5f;s.wz=z+h*.5f;quad(dyn,{x,y,z+h},{x+w,y,z+h},{x+w,y,z},{x,y,z},t,4);standAt(dyn,f,{s.wx,y,s.wz});continue;}
        if(s.cls==S_MIRROR){   // lies on the water, upside down, cut to the squares that are water
          float z0=(camY+s.y+s.dy)/16;s.wx=x+w*.5f;s.wz=z0+h*.5f;int gw=mapW+2*EXT;for(int r=0;r<s.h/2;r++)for(int q=0;q<s.w/2;q++){float X=x+q/8.f,Z=z0+r/8.f;int cx=(int)std::floor(X+.06f)+EXT,cy=(int)std::floor(Z+.06f)+EXT;if(cx<0||cy<0||cx>=gw||(size_t)(cy*gw+cx)>=lastKind.size()||lastKind[cy*gw+cx]!=2)continue;UV c;c.u0=((s.slot%8)*64+q*2)/512.f;c.u1=c.u0+1.98f/512;c.v1=((s.slot/8)*64+s.h-r*2-2)/SPRH;c.v0=c.v1+1.98f/SPRH;quad(dyn,{X,-.205f,Z+.125f},{X+.125f,-.205f,Z+.125f},{X+.125f,-.205f,Z},{X,-.205f,Z},c,4,.72f);}
          standAt(dyn,f,{s.wx,-.2f,s.wz});continue;}
        float z=(camY+s.y+s.dy+s.h+s.base+s.hop)/16-.12f,b=(s.base+s.hop)/16*.92f,lean=.18f,e=lift(s);if(e>0&&s.h<=16)z+=solidUnder(s)?e-.06f:0;/* the top of a table lies as far forward as it is high, and so does what lies on it */b+=e;if(s.cls==S_STAND)z+=.03f;b-=s.sink;
        s.up=b;s.wx=x+w*.5f;s.wz=z;quad(dyn,{x,b,z-b*lean},{x+w,b,z-b*lean},{x+w,b+h,z-(b+h)*lean},{x,b+h,z-(b+h)*lean},t,4);standAt(dyn,f,{s.wx,e+.1f,z});}
      if(!nobody&&!hallOn())wildDraw(dyn);healDraw(dyn);stDraw(dyn);hallDraw(dyn);if(rt.on)rtDraw(dyn);if(!indoor)doorsDraw(dyn,foc,T);
      if(indoor&&looks(L_EDGE)&&!(leadOn()&&isElite()&&eliteOpenAir()&&arenaOpen()>.75f))quad(dyn,{foc.x-40,-.5f,foc.z+30},{foc.x+40,-.5f,foc.z+30},{foc.x+40,-.5f,foc.z-40},{foc.x-40,-.5f,foc.z-40},{0,0,1,1},14);if(looks(L_LIFE)&&(indoor||mt==4))dust(dyn,foc,mt==4);if(!indoor&&mt!=4){V3 o{org.x,0,org.z};size_t q=dyn.size();speckFade=looks(L_DRAMA)?std::fabs(2*clockLight(mode,false).night-1):1;specks(dyn,foc+o,tod,curTs2==0x082d4dc4);for(;q<dyn.size();q++){dyn[q].p[0]-=o.x;dyn[q].p[2]-=o.z;}}
    }else{
      updateBattle();region(1.f,.5f,cx,cy,hx,hy);eye={0,2.7f,7.5f};foc={0,1.15f,0};const float t=.325f;M4 pr=persp(.6f,1,1,120);pr.m[0]=hx/(1.5f*t);pr.m[5]=hy/t;pr.m[8]=-cx;pr.m[9]=-cy;prM=pr;vp=mul(pr,look(eye,foc));
      V3 fw3=norm(foc-eye),rt=norm(cross(fw3,{0,1,0})),up=cross(rt,fw3);auto ray=[&](float px,float py){return fw3+rt*((px-120)/80*t)+up*((80-py)/80*t);};auto ground=[&](float px,float py){V3 r=ray(px,py);return eye+r*(-eye.y/r.y);};V3 foe=ground(176,86),own=ground(72,117);
      int tr=r8(0x02022B50);ak=curTs2==0x082d4dc4?1:tr==8||tr>9?3:tr==2||tr==6||tr==7?2:0;{static const char* fa=getenv("HD_ARENA");if(fa)ak=atoi(fa);}if(mt==8)ak=3;indoor=ak==3;if(ak!=arenaKind)buildArena(ak,foe,own);
      for(auto&f:fighters){bool far=f.cy<75;{V3 r=ray(f.cx,80);V3 q=eye+r*(((far?foe.z:own.z)-eye.z)/r.z);dynFoot.push_back({q.x,0,far?foe.z:own.z});}float zp=far?foe.z:own.z,br=1+.010f*std::sin(T*(far?2.1f:2.4f)+(far?1:0));for(int l=2;l>=0;l--){V3 q[4];float cxs[4]={-32,32,32,-32},cys[4]={32,32,-32,-32};for(int i=0;i<4;i++){float X=f.cx+f.m[0]*cxs[i]+f.m[1]*cys[i],Y=f.cy+f.m[2]*cxs[i]+f.m[3]*cys[i];if(cys[i]<0)Y-=64*(br-1);V3 r=ray(X,Y);q[i]=eye+r*((zp-eye.z)/r.z);q[i].z-=l*.03f;if(q[i].y<.02f&&cys[i]>0)q[i].y=std::max(q[i].y,-.35f);}
          UV u{((f.slot%8)*64+.02f)/512,((f.slot/8)*64+.02f)/SPRH,((f.slot%8)*64+63.98f)/512,((f.slot/8)*64+63.98f)/SPRH};size_t g=dyn.size();quad(dyn,q[0],q[1],q[2],q[3],u,4,l?.45f:1);standAt(dyn,g,{(q[0].x+q[1].x)*.5f,.1f,zp});}}
      dist=10.2f;dead=3.4f;foc={0,0,-3};}
    glBindBuffer(GL_ARRAY_BUFFER,dynVbo);glBufferData(GL_ARRAY_BUFFER,std::max<size_t>(1,dyn.size())*sizeof(Vtx),dyn.data(),GL_STREAM_DRAW);
    V3 sun=norm(tod==1?V3{-.95f,.62f,.5f}:tod==2?V3{.5f,.95f,.55f}:V3{-.6f,1.f,.62f}),sc=tod==1?V3{1.55f,.80f,.36f}:tod==2?V3{.13f,.18f,.36f}:V3{1.02f,.90f,.68f},sky=tod==1?V3{.23f,.23f,.40f}:tod==2?V3{.050f,.075f,.18f}:V3{.27f,.35f,.50f},gnd=tod==1?V3{.19f,.13f,.13f}:tod==2?V3{.025f,.035f,.08f}:V3{.17f,.18f,.16f};
    if(indoor){sun=norm({-.25f,1.f,.55f});sc=tod==2?V3{.55f,.40f,.24f}:V3{.72f,.64f,.50f};sky=tod==2?V3{.16f,.15f,.20f}:V3{.36f,.36f,.40f};gnd={.22f,.18f,.15f};}
    if(world&&mt==4){sc=sc*.62f;sky=V3{.25f,.24f,.34f};gnd={.14f,.11f,.12f};}
    const bool lit=looks(L_LIGHT)&&world,inCave=lit&&mt==4;const float evoD=world&&evoOn()?evoDim():1;
    if(lit){   // stronger sun and cooler shade outside, less light from everywhere in rooms, darkness round the hero's lamp in caves
      if(inCave){sc=sc*.34f;sky={.105f,.11f,.19f};gnd={.05f,.045f,.065f};}
      else if(indoor){sc=V3{.74f,.60f,.42f};sky=V3{.27f,.28f,.39f};gnd={.17f,.13f,.13f};}
      else if(tod==0){sun=norm({-.82f,1.f,.55f});sc={1.24f,1.00f,.64f};sky={.23f,.33f,.52f};}
      if(looks(L_DRAMA)){if(inCave){sc=sc*.5f;sky={.055f,.065f,.15f};gnd={.02f,.02f,.04f};}else if(indoor){sc=V3{.62f,.47f,.30f};sky=V3{.15f,.17f,.30f};gnd={.09f,.07f,.09f};}else if(tod==0){sun=norm({-.95f,.70f,.42f});sc={2.05f,1.36f,.62f};sky={.13f,.24f,.50f};gnd=gnd*.7f;}}}
    // Outside the clock has the last word (clock.h); the look up to build 24 knows only its three fixed times
    const bool clocked=lit&&!indoor&&mt!=4&&looks(L_DRAMA);Light now;now.saturation=tod==2?.95f:1.15f;now.glow=tod==2?1.f:tod==1?.45f:0;now.night=tod==2;now.rays=tod==1?V3{1.f,.55f,.28f}:V3{.98f,.96f,.30f};
    if(clocked){now=clockLight(mode,curTs2==0x082d4dc4);sun=now.sun;sc=now.sunCol;sky=now.sky;gnd=now.gnd;}
    if(world&&(healOn()||stLit())){const float d=healOn()?healDim():stDim();sc=sc*d;sky=sky*(.10f+.90f*d);gnd=gnd*d;}
    if(world&&hallOn()){const float d=hallDim();sc=sc*d;sky=sky*(.12f+.88f*d);gnd=gnd*d;}
    if(battle&&tod==2&&!indoor){sc=sc*2.2f;sky=sky*1.8f;gnd=gnd*2.f;}
    if(rt.on&&leg.began&&legWho()){const float d=1-(mt==4?.80f:inCave?.93f:.78f)*leg.dim;sc=sc*d;sky=sky*d;gnd=gnd*d;sky=sky+legCol()*(.42f*leg.flash);}
    static int lastKey=-1;int key=(battle?1000+arenaKind:0)+(clocked?(int)(sun.x*400+400)*811+(int)(sun.y*400+400)*3:tod)*10000+sceneGen*7;static V3 sc0;
    // the shadows cover the piece of ground on the screen, not just a circle around the hero; their place moves on in steps of four squares
    if(evoD<1){sc=sc*evoD;sky=sky*(.12f+.88f*evoD);gnd=gnd*evoD;}   /* a creature changes its shape */
    pw=worldShader((leadOn()||hallOn()),indoor&&world);pp=finishShader(world?lookOn:0);ps=shadeP[(leadOn()||hallOn())];
    float half=battle?16:24;V3 sC=foc;if(world){float mx=(sight.x0+sight.x1)/2-foc.x,mz=(sight.z0+sight.z1)/2-foc.z;mx=std::round(mx/4)*4;mz=std::round(mz/4)*4;half=std::max(24.f,std::round(std::max((sight.x1-sight.x0)/2+3,(sight.z1-sight.z0)/2*.9f+3)/4)*4);sC={std::round((foc.x+org.x)/4)*4-org.x+mx,foc.y,std::round((foc.z+org.z)/4)*4-org.z+mz};}
    V3 sG=sC+org;if(sceneNew&&!asked){key^=1<<30;sceneNew=false;}bool freshShadow=key!=lastKey||!shAge||sG.x!=sc0.x||sG.z!=sc0.z||half!=heldHalf;bool moved0=here&&world&&(org.x!=heldOrg.x||org.z!=heldOrg.z);if(moved0&&!freshShadow)freshShadow=true;shAge=1;lastKey=key&~(1<<30);sc0=sG;heldHalf=half;heldOrg=org;
    if(freshShadow){heldLvp=mul(ortho(half,1,110),look(sC+sun*55,sC));{float o[2];for(int q:{0,1})o[q]=heldLvp.m[q]*org.x+heldLvp.m[8+q]*org.z;for(int q:{0,1})heldLvp.m[12+q]=std::round((heldLvp.m[12+q]-o[q])*SM*.5f)/(SM*.5f)+o[q];}   /* on whole dots of the shadow picture, counted in the whole world: edges keep still */}M4 lvp=insp.lvp=heldLvp;glUseProgram(pw);glUniformMatrix4fv(U(pw,"vp"),1,0,vp.m);glUniformMatrix4fv(U(pw,"lvp"),1,0,lvp.m);glUniform3fv(U(pw,"sun"),1,&sun.x);glUniform3fv(U(pw,"sunCol"),1,&sc.x);glUniform3fv(U(pw,"sky"),1,&sky.x);glUniform3fv(U(pw,"gnd"),1,&gnd.x);glUniform1f(U(pw,"time"),T);calmBegin(world||battle,RW,RH);glUniform2f(U(pw,"jit"),calm.jx,calm.jy);glUniform1f(U(pw,"roll"),calm.turn*.618f);glUniform1f(U(pw,"wide"),.55f/(2*half));{static const bool flash=getenv("HD_FLASH");/* dark at once in the shade, as up to build 26: the check must see it */glUniform1f(U(pw,"least"),flash?0.f:.30f);}
    {std::vector<std::pair<float,V3>> l;int n=0;float lp4[32];float col3[24],beam[16];int nb=0;if(world&&!leadHere()&&((!indoor&&now.glow>.02f)||lit)){V3 m{(sight.x0+sight.x1)/2,0,(sight.z0+sight.z1)/2};for(auto&s:stand)if(s.a->ready)for(auto&q:s.a->piece)for(V3 p:q.lamps){p=p+V3{(float)s.x,0,(float)s.y};const int kind_=lampKind(p);if(kind_?!lit:now.glow<=.02f)continue;l.push_back({std::max(std::fabs(p.x-m.x),std::fabs(p.z-m.z)),p});}std::sort(l.begin(),l.end(),[](auto&a,auto&b){return a.first<b.first;});n=std::min<int>(8,l.size());float end=l.size()>8?l[8].first:1e9f;if(inCave){if(n==8)n=7;}for(int i=0;i<n;i++){const int kd=lampKind(l[i].second);V3 p=lampPlace(l[i].second);const V3 c3=lampColour(kd);memcpy(col3+i*3,&c3,12);if(indoor&&nb<4&&(kd==LAMP_DOOR||(kd==LAMP_GLASS&&p.y>1.2f))){const bool door=kd==LAMP_DOOR;float b4[4]={p.x,door?p.z+.5f:p.z,door?.62f:.85f,door?-4.2f:3.2f};memcpy(beam+4*nb++,b4,16);}lp4[i*4]=p.x;lp4[i*4+1]=p.y;lp4[i*4+2]=p.z;lp4[i*4+3]=std::min(1.f,(end-l[i].first)/3);}}if(inCave){float q[4]={heroAt.x,2.5f,heroAt.z+.9f,1.f};memcpy(lp4+4*n,q,16);const V3 c3{5.6f,4.1f,2.5f};memcpy(col3+3*n,&c3,12);n++;}
      if(rt.on&&!evoOn()&&leg.began&&legWho()){for(int i=0;i<n*3;i++)col3[i]*=1-.72f*leg.dim;if(leg.power>.01f){if(n==8)n=7;const float q[4]={leg.light.x,leg.light.y,leg.light.z,1};memcpy(lp4+4*n,q,16);const V3 c3=legCol()*((mt==4?2.3f:1.7f)*leg.power+2.f*leg.flash);memcpy(col3+3*n,&c3,12);n++;}}
      const float lampAmt=(world&&healOn()?healDim():1.f)*(lit&&!leadHere()&&(indoor||inCave)?(inCave?.95f:.42f):leadHere()?1.f:indoor?0:now.glow);
      const float evoAmt=std::max(.02f,lampAmt*evoD);if(evoOn())n=std::min(n,4);   /* a new shape: all lamps of the place and the light through its door go down, the light of the creature itself is as strong everywhere */
      /* the lights of a leader's ground take the place of the room's own */if(world&&hallOn())n=0;if(world&&stLit())n=std::min(n,6);for(auto&q:evoOn()?evoLights(indoor):world&&hallOn()?hallLights():world&&healOn()?healLights():world&&stLit()?stLights():leadLights())if(n<8){lp4[n*4]=q.at.x;lp4[n*4+1]=q.at.y;lp4[n*4+2]=q.at.z;lp4[n*4+3]=evoOn()?q.power/evoAmt:q.power;memcpy(col3+n*3,&q.colour,12);n++;}
      glUniform1i(U(pw,"lampN"),n);if(n){glUniform4fv(U(pw,"lampPos"),n,lp4);glUniform3fv(U(pw,"lampCol"),n,col3);}glUniform1i(U(pw,"beamN"),nb);if(nb)glUniform4fv(U(pw,"beam"),nb,beam);
      {static int gen=-1;float*rm=roomBox;if(world&&here&&gen!=sceneGen){gen=sceneGen;int a0=1<<20,a1=-1,b0=1<<20,b1=-1;for(int y=0;y<here->H;y++)for(int x=0;x<here->W;x++)if(!here->blank(x,y)){a0=std::min(a0,x);a1=std::max(a1,x);b0=std::min(b0,y);b1=std::max(b1,y);}rm[0]=(a0+a1+1)*.5f-EXT;rm[1]=(b0+b1+1)*.5f-EXT;rm[2]=std::max(1.f,(a1-a0+1)*.5f);rm[3]=std::max(1.f,(b1-b0+1)*.5f);}glUniform4fv(U(pw,"room"),1,rm);}glUniform1f(U(pw,"dapple"),curTs2==0x082d4dc4?1.f:0.f);}
    {float ft[48];int n=0;if(rt.on){auto add=[&](V3 p,float r){ft[n*4]=p.x;ft[n*4+1]=p.z+.02f;ft[n*4+2]=r;ft[n*4+3]=0;n++;};add(rt.hero,.62f);if(rt.me.alpha>.5f)add(rt.me.p,.85f);if(rt.foe.alpha>.5f&&!ctLies())add(rt.foe.p,.85f);if(ctLies())add({ct.p.x,0,ct.p.z+.25f},1.25f*cl01(1-ct.p.y*.4f));}if(world&&!nobody)wildFeet([&](V3 p,float r){if(n<11){ft[n*4]=p.x;ft[n*4+1]=p.z+.02f;ft[n*4+2]=r;ft[n*4+3]=0;n++;}});if(world&&!nobody){std::vector<std::pair<float,const Spr*>> L;for(auto&s:sprs)if(s.base<1&&(s.cls==S_CHAR||s.cls==S_STAND))L.push_back({std::max(std::fabs(s.wx-foc.x),std::fabs(s.wz-foc.z)),&s});std::sort(L.begin(),L.end(),[](auto&a,auto&b){return a.first<b.first;});const size_t room=12-n;const float end=L.size()>room?L[room].first:1e9f;for(size_t i=0;i<L.size()&&i<room;i++){const Spr&s=*L[i].second;ft[n*4]=s.wx;ft[n*4+1]=s.wz-.04f;ft[n*4+2]=s.w/16.f*.62f*(1-std::min(.4f,std::max(0,s.hop)/40.f))*std::max(.05f,std::min(1.f,end-L[i].first));ft[n*4+3]=0;n++;}}if(battle)for(auto&f:fighters)if(n<12){bool far=f.cy<75;ft[n*4]=dynFoot[n].x;ft[n*4+1]=dynFoot[n].z;ft[n*4+2]=far?1.35f:.95f;ft[n*4+3]=0;n++;}glUniform1i(U(pw,"feetN"),n);figs.n=n;memcpy(figs.ft,ft,16*n);if(world&&!nobody)for(auto&m:sprs)if(m.cls==S_STAND&&m.w>=32&&m.base<1)for(int i=0;i<n;i++)if(std::fabs(ft[i*4]-m.wx)<.3f&&m.wz-.04f-ft[i*4+1]>.01f&&m.wz-ft[i*4+1]<1.2f)figs.ft[i*4+2]=0; /* who rides on something is mirrored together with it */ if(n)glUniform4fv(U(pw,"feet"),n,ft);glUniform3f(U(pw,"eye"),eye.x,eye.y,eye.z);glUniform4f(U(pw,"hero"),heroAt.x,heroAt.z-.125f,world&&!indoor?.95f:0,0);float lw[24];int ln=world&&!indoor&&!nobody?wildLow(lw,6):0;glUniform1i(U(pw,"lowN"),ln);if(ln)glUniform4fv(U(pw,"low"),ln,lw);}
    {float hl[12]={0};atDoor=false;if(world&&!indoor){auto cut=[&](int i,V3 p,float s){float q[4];for(int r=0;r<4;r++)q[r]=vp.m[r]*p.x+vp.m[4+r]*p.y+vp.m[8+r]*p.z+vp.m[12+r];hl[i*4]=q[0]/q[3]*.5f+.5f;hl[i*4+1]=q[1]/q[3]*.5f+.5f;hl[i*4+2]=p.z;hl[i*4+3]=s*21/dist;};/* going in at a door he is not hidden behind the house: no hole in its front */const auto inDoor=[&]{if(!here||rt.on)return false;const int x=(int)std::floor(heroAt.x)+EXT;for(float o:{.02f,.45f}){const int y=(int)std::floor(heroAt.z-o)+EXT;if(x>=0&&y>=0&&x<here->W&&y<here->H){const int b=here->attr(here->grid[y*here->W+x]&0x3ff)&0x1ff;if(b==0x69||b==0x84||b==0x60)return true;}}return false;};atDoor=looks(L_MODEL)&&inDoor();if(!inDoor())cut(0,{heroAt.x,.7f,heroAt.z},.15f);if(rt.on){if(rt.me.alpha>.1f)cut(1,rt.me.p+V3{0,.7f,0},.14f);if(rt.foe.alpha>.1f)cut(2,rt.foe.p+V3{0,.8f,0},.17f);{static const bool old=getenv("HD_CTHID");/* the ball too is seen through a tree */if(ctLies()&&!old)cut(rt.foe.alpha>.1f?1:2,ct.p+V3{0,.25f,0},.15f);}}}glUniform4fv(U(pw,"hole"),3,hl);memcpy(insp.hole,hl,48);insp.vp=vp;insp.dyn=(int)dyn.size();glUniform2f(U(pw,"scr"),(float)RW,(float)RH);}
    glUniform1f(U(pw,"cloud"),world&&!indoor&&mt!=4&&curTs2!=0x082d4dc4?1-now.night:0.f);
    {const float gl_=leadHere()?1.f:indoor?0:now.glow;glUniform1f(U(pw,"glow"),gl_);const float amt=(world&&hallOn()?1.6f:world&&healOn()?healDim():world&&stLit()?stDim():1.f)*(lit&&!leadHere()&&(indoor||inCave)?(inCave?.95f:.42f):gl_);glUniform1f(U(pw,"lampAmt"),evoOn()?std::max(.02f,amt*evoD):amt);}glUniform1i(U(pw,"atlas"),0);glUniform1i(U(pw,"spr"),1);glUniform1i(U(pw,"shadow"),2);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,spriteTex);glActiveTexture(GL_TEXTURE2);
    auto draw=[&](bool shadowPass){const GLuint pr=shadowPass?ps:pw;if(world){auto seen=[&](V3 lo,V3 hi){if(!shadowPass&&qual==0&&(hi.x<foc.x-17||lo.x>foc.x+17||hi.z<foc.z-20||lo.z>foc.z+21))return false;const M4&m=shadowPass?lvp:vp;int out[4]={0};for(int i=0;i<8;i++){V3 c{i&1?hi.x+.3f:lo.x-.3f,i&2?hi.y+.3f:lo.y,i&4?hi.z+.3f:lo.z-.3f};float q[4];for(int r:{0,1,3})q[r]=m.m[r]*c.x+m.m[4+r]*c.y+m.m[8+r]*c.z+m.m[12+r];out[0]+=q[0]<-q[3];out[1]+=q[0]>q[3];out[2]+=q[1]<-q[3];out[3]+=q[1]>q[3];}return out[0]<8&&out[1]<8&&out[2]<8&&out[3]<8;};
      if(!shadowPass)insp.drawn.clear();arenaFold(pr,true);
      // A leader's place is darkened everywhere. A legendary creature's ground changes only what lies near it: the rest is drawn as always, which saves a third of the time
      if(leadHere()){drawPieces(pr,!shadowPass&&qual>0,seen,DRAW_ALL,[](V3,V3){return false;},shadowPass?nullptr:&insp.drawn);}   /* there the ground itself has openings */
      else{const auto cut=[&](V3 lo,V3 hi){if(shadowPass||hi.y<=.30f)return false;for(int i=0;i<3;i++){const float*h=insp.hole+4*i;if(h[3]<=0||hi.z+.18f*hi.y<=h[2]+.06f)continue;float a[2]={9,9},b[2]={-9,-9};for(int c=0;c<8;c++){const float x=c&1?hi.x+.3f:lo.x-.3f,y=c&2?hi.y+.1f:lo.y,z=c&4?hi.z+.3f:lo.z-.3f;float q[4];for(int r=0;r<4;r++)q[r]=vp.m[r]*x+vp.m[4+r]*y+vp.m[8+r]*z+vp.m[12+r];if(q[3]<.1f)return true;for(int r:{0,1}){const float u=q[r]/q[3]*.5f+.5f;a[r]=std::min(a[r],u);b[r]=std::max(b[r],u);}}const float ry=h[3]*1.02f,rx=ry*RH/RW;if(h[0]+rx>a[0]&&h[0]-rx<b[0]&&h[1]+ry>a[1]&&h[1]-ry<b[1])return true;}return false;};
        const GLuint pc=shadowPass?shadeClosed:closedShader(indoor);sameSettings(pr,pc);const bool open=legRooms()&&(ar.t>0||ar.back);if(open){const GymRect g=gymEdge(ar.moat+ar.apron);nearGround={1,g.x0,g.z0,g.x1,g.z1,g.z1-ar.apron*.65f};}
        drawPieces(pc,!shadowPass&&qual>0,seen,DRAW_CLOSED,cut);const GLuint pf=!legRooms()?pr:shadowPass?shadeP[0]:worldShader(false,indoor);if(pf!=pr)sameSettings(pr,pf);glUseProgram(pf);drawPieces(pf,!shadowPass&&qual>0,seen,DRAW_REST,cut,shadowPass?nullptr:&insp.drawn);glUseProgram(pr);
        if(open){nearGround.part=2;drawPieces(pr,!shadowPass&&qual>0,seen,DRAW_ALL,cut);nearGround.part=0;}}
      arenaDraw(pr,shadowPass);if(world)hallScenery(pr);}else{worldOff(pr,0,0);glBindVertexArray(arenaVao);glDrawArrays(GL_TRIANGLES,0,arenaCount);}if(!shadowPass){glBindVertexArray(dynVao);
      // whoever is hidden shines through what stands in front, but only through scenery: at this moment no figure has been drawn yet
      if(world&&!rt.on&&!atDoor){glDepthFunc(GL_GREATER);glDepthMask(GL_FALSE);glUniform1i(U(pr,"pass"),3);glDrawArrays(GL_TRIANGLES,0,(int)dyn.size());glUniform1i(U(pr,"pass"),0);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);}
      glDrawArrays(GL_TRIANGLES,0,(int)dyn.size());}};
    if(ar.on)arenaUpload();
    lap(4,true);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glUseProgram(ps);glUniform1i(U(ps,"atlas"),0);glUniform1i(U(ps,"spr"),1);glUniform1i(U(ps,"pass"),1);glUniform1f(U(ps,"time"),0);glUniformMatrix4fv(U(ps,"lvp"),1,0,lvp.m);
    if(freshShadow){glBindFramebuffer(GL_FRAMEBUFFER,shF);glViewport(0,0,SM,SM);glClear(GL_DEPTH_BUFFER_BIT);if(qual>0)draw(true);}
    glBindFramebuffer(GL_FRAMEBUFFER,dsF);glViewport(0,0,DS,DS);glClear(GL_DEPTH_BUFFER_BIT);if(qual>0){glBindVertexArray(dynVao);glDrawArrays(GL_TRIANGLES,0,(int)dyn.size());}lap(5,true);
    glUseProgram(pw);glUniform1i(U(pw,"mead"),3);glUniform1i(U(pw,"cln"),4);glUniform1i(U(pw,"dsh"),5);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,meadT);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,cldT);glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,dsTex);glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D,shTex);glBindFramebuffer(GL_FRAMEBUFFER,scF);glViewport(0,0,RW,RH);V3 cl=indoor?V3{0,0,0}:sky*.8f;glClearColor(cl.x,cl.y,cl.z,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glUniform1i(U(pw,"pass"),0);draw(false);glDisable(GL_DEPTH_TEST);lap(6,true);
    glActiveTexture(GL_TEXTURE0);glUseProgram(pa);glUniform1f(U(pa,"roll"),calm.turn*.618f);glUniform1f(U(pa,"reach"),indoor?.30f:.62f);glUniform1i(U(pa,"dep"),0);glUniform1i(U(pa,"taps"),qual==2?(calm.on?8:12):qual==1?(calm.on?5:8):0);glUniform4f(U(pa,"pj"),prM.m[0],prM.m[5],prM.m[8],prM.m[9]);glBindTexture(GL_TEXTURE_2D,depT);blit(pa,aoF,RW/2,RH/2,-1,-1,1,1);static const char*creaseEv=getenv("HD_CREASE");const float creases=creaseEv?atof(creaseEv):indoor?.5f:1.f;const GLuint seen_=calmPicture(colT,depT,aoT,creases,dist,dead,RW,RH,vp,prM,eye,foc,org);if(rt.on||(world&&(rt.tail>0||hallOn()))){glEnable(GL_DEPTH_TEST);rtFx(vp,eye,foc,seen_==colT?scF:calmOver(depT),RW,RH);glDisable(GL_DEPTH_TEST);}lap(7,true);glUseProgram(pb);glUniform1i(U(pb,"a"),0);glUniform1i(U(pb,"bright"),world&&looks(L_LIGHT)?2:1);glUniform2f(U(pb,"dir"),1.6f*4/ww,0);glBindTexture(GL_TEXTURE_2D,seen_);blit(pb,b1F,ww/4,wh/4,-1,-1,1,1);glUniform1i(U(pb,"bright"),0);glUniform2f(U(pb,"dir"),0,1.6f*4/wh);glBindTexture(GL_TEXTURE_2D,b1T);blit(pb,b2F,ww/4,wh/4,-1,-1,1,1);
    if(lit&&!indoor&&!inCave&&now.night<.97f&&qual>0){const V3 f=norm(foc-eye),sd=norm(cross(f,{0,1,0})),up=cross(sd,f),bk=f*-1.f;const float k=curTs2==0x082d4dc4?(looks(L_DRAMA)?.20f:.115f):(looks(L_DRAMA)?.085f:.034f);const V3 a1=norm(cross(sun,{0,1,0})),a2=cross(a1,sun),at{org.x,0,org.z};const V3 tint=now.rays*k;
      glUseProgram(pr_);glUniform1i(U(pr_,"dep"),0);glUniform1i(U(pr_,"shadow"),2);glUniformMatrix4fv(U(pr_,"lvp"),1,0,heldLvp.m);glUniform4f(U(pr_,"pj"),prM.m[0],prM.m[5],prM.m[8],prM.m[9]);glUniform3fv(U(pr_,"eye"),1,&eye.x);glUniform3fv(U(pr_,"vx"),1,&sd.x);glUniform3fv(U(pr_,"vy"),1,&up.x);glUniform3fv(U(pr_,"vz"),1,&bk.x);glUniform3fv(U(pr_,"tint"),1,&tint.x);glUniform3fv(U(pr_,"ax"),1,&a1.x);glUniform3fv(U(pr_,"ay"),1,&a2.x);glUniform3fv(U(pr_,"at"),1,&at.x);glUniform1f(U(pr_,"time"),T);glUniform1i(U(pr_,"cln"),4);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,cldT);
      glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,shTex);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,depT);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);blit(pr_,b2F,ww/4,wh/4,-1,-1,1,1,true);glDisable(GL_BLEND);}
    lap(8,true);
    // blur of far and near things, at half size
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,depT);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,seen_);glUseProgram(ph1);glUniform1i(U(ph1,"a"),0);glUniform1i(U(ph1,"dep"),1);glUniform1f(U(ph1,"focus"),dist);glUniform1f(U(ph1,"dead"),dead);glUniform1f(U(ph1,"soft"),looks(L_BLUR)?1:0);blit(ph1,hcF,RW/2,RH/2,-1,-1,1,1);
    glBindTexture(GL_TEXTURE_2D,hcT);glUseProgram(pd);glUniform1i(U(pd,"a"),0);glUniform2f(U(pd,"px"),wh/800.f/ww,wh/800.f/wh);glUniform1i(U(pd,"taps"),qual==2?(calm.on?26:40):qual==1?(calm.on?16:22):1);blit(pd,dfF,RW/2,RH/2,-1,-1,1,1);
    glUseProgram(pp);glUniform1f(U(pp,"soft"),looks(L_BLUR)?1:0);glUniform1i(U(pp,"steps"),qual==2?14:qual==1?8:4);glUniform4f(U(pp,"pj"),prM.m[0],prM.m[5],prM.m[8],prM.m[9]);{const V3 f=norm(foc-eye);glUniform2f(U(pp,"tilt"),std::sqrt(f.x*f.x+f.z*f.z),-f.y);}glUniform1f(U(pp,"time"),T);glUniform1f(U(pp,"crease"),seen_==colT?creases:0.f);glUniform4f(U(pp,"fog"),heroAt.x+org.x,heroAt.z+org.z,(float)T,fogAmt);glUniform1f(U(pp,"asp"),(float)RW/RH);glUniform1i(U(pp,"a"),0);glUniform1i(U(pp,"dep"),1);glUniform1i(U(pp,"blm"),2);glUniform1i(U(pp,"aot"),3);glUniform1i(U(pp,"dof"),4);glUniform2f(U(pp,"apx"),2.f/RW,2.f/RH);glUniform1f(U(pp,"focus"),dist);glUniform1f(U(pp,"dead"),dead);glUniform1f(U(pp,"fade"),fade);glUniform1f(U(pp,"white"),white);glUniform1f(U(pp,"night"),rt.on&&ct.on?ct.night:0.f);glUniform1f(U(pp,"sat"),indoor?1.15f:now.saturation);glUniform1f(U(pp,"haze"),indoor?0:(1-now.night)*(rt.on&&legWho()?1-leg.dim:1));
    glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,dfT);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,aoT);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,b2T);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,seen_);blit(pp,fin,ww,wh,-1,-1,1,1);lap(9,true);
    touchArea(ww,wh,cx,cy,hx,hy);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,hudTex);const bool md=battle?mdBattle(ww,wh,cx,cy,hx,hy,curtain*std::min(1.f,fade/std::max(.01f,curtain))):world&&!rt.on&&!healQuiet()&&!stHolds()&&!handHides()&&mdWorld(ww,wh,cx,cy,hx,hy,fade);glBindTexture(GL_TEXTURE_2D,hudTex);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,240,160,GL_RGBA,GL_UNSIGNED_BYTE,(md?shown:hud).data());glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glUseProgram(pt);glUniform1i(U(pt,"a"),0);glUniform1f(U(pt,"mulc"),battle?(fade<.01f?0:curtain):fade);blit(pt,fin,ww,wh,cx-hx,cy-hy,cx+hx,cy+hy,true);glDisable(GL_BLEND);if(md&&ui.o.size())uiFlush(fin,ww,wh);
    if(md&&!battle&&mdPics()){   // the pictures that lie on the windows, over the plates just drawn
      glActiveTexture(GL_TEXTURE0);mdBlit(fin,ww,wh,hudTex,240,160,shown,cx,cy,hx,hy,fade);}
    ui.o.clear();ui.ox=ui.oy=0;if(rt.on)rtUi(vp,fin,ww,wh,v);else if(world&&!hallOn())wildUi(vp,fin,ww,wh);if(world&&healOn())healUi(fin,ww,wh);if(world&&hallOn())hallUi(fin,ww,wh);if(world)miniDraw(fin,ww,wh,rt.on||hallOn()?0:fade);else miniGone();lap(10,true);
  }else{miniGone();
    static std::vector<u32> fr(240*160);for(int y=0;y<160;y++)for(int x=0;x<240;x++)fr[y*240+x]=fb[y*256+x]|0xff000000;glActiveTexture(GL_TEXTURE0);for(GLuint t:{softTex,frameTex}){glBindTexture(GL_TEXTURE_2D,t);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,240,160,GL_RGBA,GL_UNSIGNED_BYTE,fr.data());}
    region(.97f,.5f,cx,cy,hx,hy);touchArea(ww,wh,cx,cy,hx,hy);if(classic||!mdScreen(fin,ww,wh,cx,cy,hx,hy)){glUseProgram(pt);glUniform1i(U(pt,"a"),0);glUniform1f(U(pt,"mulc"),.28f);glBindTexture(GL_TEXTURE_2D,softTex);blit(pt,fin,ww,wh,-1.3f,-1.3f,1.3f,1.3f);glUniform1f(U(pt,"mulc"),1);glBindTexture(GL_TEXTURE_2D,frameTex);blit(pt,fin,ww,wh,cx-hx,cy-hy,cx+hx,cy+hy,true);}
  }
  if(!world&&hallCovers())hallUi(fin,ww,wh);palm::draw(fin,ww,wh,world,lightNow);rtVeilDraw(fin,ww,wh);
  static const char* trc=getenv("HD_TRACE");if(trc&&world){u32 s=r32(SB1);printf("T %.0f %.0f reg %d %d pos %d %d map %d.%d light %.2f |",camX,camY,io(0x14)&511,io(0x16)&511,(int)(int16_t)r16(s),(int)(int16_t)r16(s+2),r8(s+4),r8(s+5),lightNow);for(auto&q:sprs)printf(" %.1f,%.1f,%dx%d",(double)(camX+q.x),(double)(camY+q.y),(int)q.w,(int)q.h);printf("\n");}
  GLenum er=glGetError();if(er)printf("gl error %x\n",er);info.camX=camX;info.camY=camY;info.sprites=(int)(battle?fighters.size():sprs.size());return info;}
#if !TARGET_OS_IPHONE
#include "inspect.h"
#elif TARGET_OS_SIMULATOR
void engineTestWild(){callCap=20000000;callGame(0x08082EC0,0,0,0);callCap=600000;}
#endif

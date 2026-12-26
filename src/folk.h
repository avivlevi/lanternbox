// ---------- people and things the original has not woken yet ----------
// The original only knows the characters within about nine squares of the hero and draws those inside its own small picture. Ours looks much further, so everyone else is drawn here:
// at their place from the lists of the area, or, when the original lets go of somebody who had wandered off, walking home from where they were.
struct Tpl{int id,gfx,x,y,move,flag,gone=-1,copy=0;};struct Folk{float x=0,y=0,hx=0,hy=0;int dir=1,gfx=0,step=0,late=0,seen=0;bool live=false;float ox=0,oy=0;};   // places in dots of their own area; ox, oy: how far the picture still is from where the original has them
static std::map<int,std::vector<Tpl>> tplOf;static std::map<u32,Folk> folks;static u32 folkArea=0;static Ground folkSee{0,0,0,0};
static void readTpl(std::vector<Tpl>& o,u32 l,int n){o.clear();for(int i=0;i<n&&i<64;i++,l+=0x18){int g=r8(l+1),c=r8(l+2);if(c==0||c==255)o.push_back({(int)r8(l),g,(int16_t)r16(l+4),(int16_t)r16(l+6),(int)r8(l+9),(int)r16(l+0x14),-1,c});}}
static bool hidden(int flag,bool own){if(!flag)return false;if(flag<0x20&&!own)return false;return flag<0x900&&(r8(r32(SB1)+0xEE0+flag/8)>>(flag&7)&1);}   // the first 32 are forgotten whenever an area is entered
static u32 folkInfo(int gfx){return gfx<151?r32(0x0839FDB0+4*gfx):0;}
// which picture of a movement: 0-3 standing, 4-7 walking (down, up, left, right); a picture may be used mirrored
static int folkFrame(u32 info,int anim,int t,bool& flip){u32 a=r32(r32(info+0x18)+4*anim);int sum=0,n=0;for(;n<16;n++){u32 c=r32(a+4*n);if((c&0xffff)>=0xfffd)break;sum+=c>>16&63;}if(!n)return 0;t%=std::max(1,sum);for(int i=0;i<n;i++){u32 c=r32(a+4*i);int d=c>>16&63;if(t<d||i==n-1){flip=c>>22&1;return c&0xffff;}t-=d;}return 0;}
static bool folkSpr(u32 key,int w,int h,int X,int Y){if(sprs.size()>=38)return false;Spr q{X-(int)camX,Y-(int)camY,w,h,(int)sprs.size(),0};q.who=100;q.key=key;q.cls=S_CHAR;sprs.push_back(q);return true;}
// what the original would cover (a roof, a tree top, a counter) stays covered, everything else may shine through whatever hides it from our camera
static void folkCover(u32* d,int w,int h,int X,int Y){for(int y=0;y<h;y++)for(int x=0;x<w;x++){u32&k=d[y*512+x];if(!(k>>24))continue;int cx=(X+x)>>4,cy=(Y+y)>>4;bool top=false;for(auto&s:stand){const Area&a=*s.a;int i=cx-s.x+a.EXT,j=cy-s.y+a.EXT;if(!a.ready||i<0||j<0||i>=a.W||j>=a.H||!a.mine[j*a.W+i])continue;int m=a.grid[j*a.W+i]&0x3ff,px=(X+x)&15,py=(Y+y)&15;if((s.a->attr(m)>>29&3)==1)break;u16 e=s.a->entry(m,4+(px>>3)+(py>>3)*2);int u=e>>10&1?7-(px&7):px&7,v=e>>11&1?7-(py&7):py&7;top=a.art[(e&1023)*32+v*4+u/2]>>(4*(u&1))&15;break;}if(!top)k=(k&0xffffff)|200u<<24;}}
static void w8(u32 a,u8 v);static bool cutTree(const Tpl& t){return (t.gfx==95||t.gfx==96)&&t.flag>=0x11&&t.flag<0x20&&t.gone>0;}
static void folk(const Ground& see){static int now=0;now++;if(!here||sprs.size()>=38)return;const int cur=here->id;const u32 SBk=r32(SB1);int hx=(int16_t)r16(SBk),hy=(int16_t)r16(SBk+2);
  if(folkArea!=(u32)cur){auto left=tplOf.find(-1);if(left!=tplOf.end()){tplOf[folkArea]=left->second;tplOf.erase(left);}   // the story may have moved people about; they stay as they were when we left
    bool near=false;for(auto&s:stand)near|=s.a->id==(int)folkArea;if(!near)folks.clear();
    // a tree that was cut down stays down as long as one can see the place. The original says so too, but only for what its own small picture shows
    auto was=tplOf.find(cur);if(near&&was!=tplOf.end())for(auto&t:was->second)if(cutTree(t)&&see.grow(2).hits(t.x,t.y-1,t.x+1,t.y+1)){u32 a=SBk+0xEE0+t.flag/8;w8(a,r8(a)|1<<(t.flag&7));}
    folkArea=cur;}folkSee=see;
  auto at=[&](int area)->const Stand*{for(auto&s:stand)if(s.a->id==area)return &s;return nullptr;};
  auto shot=[&](u32* d,u32 im,int w,int h,bool flip,const u32* p){for(int ty=0;ty<h/8;ty++)for(int tx=0;tx<w/8;tx++)tile8(d+ty*8*512+(flip?w/8-1-tx:tx)*8,512,here->rom_+((im+32*(ty*(w/8)+tx))&0xffffff),p,flip,false);};
  // those the original has awake
  std::set<u32> awake;size_t had=sprs.size();const u8* w=(const u8*)gba()->memory.wram;
  for(int i=0;i<16;i++){u32 o=0x02036E38+0x24*i;u32 f=r32(o);if(!(f&1)||(f>>16&1))continue;int sid=r8(o+4);if(sid>63)continue;u32 key=1u<<24|(u32)r8(o+10)<<16|(u32)r8(o+9)<<8|r8(o+8);int area=key>>8&0xffff;const Stand*s=at(area);static const bool stale=getenv("HD_STALE");const GSpr&g=stale?gold[sid]:gspr[sid];/* the places that belong to camX. One frame older ones (build 17, now on purpose with HD_STALE) tremble by as much as the camera changes its speed */if(!g.w||!g.h)continue;
    float X=camX+g.x+g.w/2,Y=camY+g.y-g.y2+g.h;awake.insert(key);if(!s)continue;Folk&k=folks[key];const float lx=X-s->x*16,ly=Y-s->y*16;if(!k.live&&k.seen&&now-k.seen<4){k.ox=k.x-lx;k.oy=k.y-ly;if(std::fabs(k.ox)>200||std::fabs(k.oy)>200)k.ox=k.oy=0;}
    k.live=true;k.seen=now;k.gfx=r8(o+5);k.dir=r8(o+0x18)&15;for(float*q:{&k.ox,&k.oy})*q=std::fabs(*q)<=1?0:*q-(*q>0?1:-1);k.x=lx+k.ox;k.y=ly+k.oy;
    bool shown=false;for(size_t n=0;n<had;n++)if(sprs[n].who==i){shown=true;sprs[n].x+=(int)k.ox;sprs[n].y+=(int)k.oy;}
    if(shown||(f>>13&1)||g.w>64||g.h>64)continue;int px=(int)X-g.w/2+(int)k.ox,py=(int)Y-g.h+(int)k.oy;if(!see.grow(2).hits(px/16.f,py/16.f,(px+g.w)/16.f,(py+g.h)/16.f))continue;
    // awake, but outside the original's own picture
    u32 a=0x0202063c+0x44*sid;u16 a1=*(const u16*)(w+((a+2)&0x3ffff)),a2=*(const u16*)(w+((a+4)&0x3ffff));if(!folkSpr(key,g.w,g.h,px,py))break;u32*d=&sprites[(sprs.back().slot/8)*64*512+(sprs.back().slot%8)*64];const u8* vr=(const u8*)gba()->video.vram+0x10000;bool flip=a1>>12&1;for(int ty=0;ty<g.h/8;ty++)for(int tx=0;tx<g.w/8;tx++)tile8(d+ty*8*512+(flip?g.w/8-1-tx:tx)*8,512,vr+(((a2&1023)+ty*(g.w/8)+tx)&1023)*32,pal+256+(a2>>12)*16,flip,false);folkCover(d,g.w,g.h,px,py);}
  // and those it has not. A few people of a neighbour are also listed here as copies, so that they can be seen from this side: they are not drawn twice
  std::vector<Tpl> copies;{u32 ev=r32(here->hdr+4);std::vector<Tpl> T;if(ev)readTpl(T,SBk+0x8E0,r8(ev));for(auto&t:T)if(t.copy&&awake.count(1u<<24|(u32)cur<<8|(u32)t.id))copies.push_back(t);}
  for(auto&s:stand){const int id=s.a->id;const bool own=id==cur;auto&T=tplOf[own?-1:id];u32 ev=r32(s.a->hdr+4);if(own)readTpl(T,SBk+0x8E0,ev?r8(ev):0);else if(T.empty()&&ev)readTpl(T,r32(ev+4),r8(ev));
    for(auto&t:T){if(own&&t.gfx>=240)t.gfx=r16(SBk+0x1000+2*(0x10+t.gfx-240));/* whom the story chooses is only known here: remembered for the way over the border, awake or not */u32 key=1u<<24|(u32)id<<8|(u32)t.id;if(t.copy||awake.count(key))continue;auto it=folks.find(key);int gfx=t.gfx;if(gfx>=240){if(!own)continue;gfx=r16(SBk+0x1000+2*(0x10+gfx-240));}if(own){t.gfx=gfx;t.gone=hidden(t.flag,true);}u32 info=folkInfo(gfx);if(!info||t.move==76||t.move==57||t.move==58||(t.gone>=0&&t.flag<0x20?t.gone:hidden(t.flag,own))){if(it!=folks.end())folks.erase(it);continue;}
      const int iw=r16(info+8),ih=r16(info+10);if(iw>64||ih>64)continue;const float X=t.x*16+8,Y=t.y*16+16;
      // inside its own reach the original has the last word; a few frames pass before it wakes somebody
      const bool reach=own&&t.x-hx>=-9&&t.x-hx<=10&&t.y-hy>=-7&&t.y-hy<=9;if(reach&&(it==folks.end()||!it->second.seen||now-it->second.seen>2||++it->second.late>24)){if(it!=folks.end())it->second.seen=0;continue;}
      bool twin=false;if(!own)for(auto&q:copies)twin|=abs(q.x-t.x-s.x)<2&&abs(q.y-t.y-s.y)<2;if(twin)continue;
      Folk&k=folks[key];const int face=std::max<int>(1,std::min<int>(4,r8(0x0839FD5D+std::min(80,t.move))));if(!k.seen||now-k.seen>2||std::fabs(k.x-X)>200||std::fabs(k.y-Y)>200){k=Folk();k.x=X;k.y=Y;k.dir=face;}if(!reach)k.late=0;k.live=false;k.seen=now;k.gfx=gfx;k.ox=k.oy=0;
      bool walk=false;for(int ax=0;ax<2&&!walk;ax++){float&p=ax?k.y:k.x;const float to=ax?Y:X;if(p==to)continue;walk=true;k.dir=ax?(to>p?1:2):(to>p?4:3);p=std::fabs(to-p)<=1?to:p+(to>p?1:-1);}if(walk)k.step++;else{k.step=0;k.dir=face;}
      const int px=(int)std::lround(k.x)+s.x*16-iw/2,py=(int)std::lround(k.y)+s.y*16-ih;if(!see.grow(2).hits(px/16.f,py/16.f,(px+iw)/16.f,(py+ih)/16.f))continue;
      bool flip=false;const bool still=r8(info+0xC)>>6&1;int f=folkFrame(info,(walk&&!still?4:0)+k.dir-1,k.step,flip);u32 im=r32(r32(info+0x1C)+8*f);if(im>>25!=4)continue;u32 cols[16]={0};{u16 tag=r16(info+2);for(int i=0;i<18;i++)if(r16(0x083A5158+8*i+4)==tag){u32 c=r32(0x083A5158+8*i);for(int j=0;j<16;j++)cols[j]=rgb(r16(c+2*j));break;}}
      if(!folkSpr(key,iw,ih,px,py))return;u32*d=&sprites[(sprs.back().slot/8)*64*512+(sprs.back().slot%8)*64];shot(d,im,iw,ih,flip,cols);folkCover(d,iw,ih,px,py);}}
  for(auto it=folks.begin();it!=folks.end();)if(now-it->second.seen>600)it=folks.erase(it);else++it;}
// The same for a neighbour's tree: the original lets it grow again seven squares away, where its own picture has ended and ours has not.
static void callGame(u32 fn,u32 a0,u32 a1,u32 a2);
static void regrown(){if(!here||(u32)here->id!=folkArea)return;for(int i=0;i<16;i++){u32 o=0x02036E38+0x24*i;if(!(r32(o)&1)||(r8(o+5)!=95&&r8(o+5)!=96))continue;int area=r8(o+10)<<8|r8(o+9);if(area==here->id)continue;auto T=tplOf.find(area);if(T==tplOf.end())continue;const Stand*s=nullptr;for(auto&q:stand)if(q.a->id==area)s=&q;
    for(auto&t:T->second)if(t.id==(int)r8(o+8)&&cutTree(t)){const float x=t.x+(s?s->x:0),y=t.y+(s?s->y:0);if(s&&folkSee.grow(2).hits(x,y-1,x+1,y+1))callGame(0x0805E4B4,o,0,0);else t.gone=0;}}}

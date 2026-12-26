// Creatures that really walk, in 8 directions, with pictures for standing, hitting, shooting, being hurt and fainting. They come out of the person's own file of Explorers of Sky (DS); nothing of it is in this project.
// engineMovesImport() takes the three parts that matter out of that file once and keeps them as one file ("the pack"); from then on every creature is read when it is first seen. Without a pack the creatures stay the still drawings of the game itself.
// Parts: BALANCE/monster.md (which drawing belongs to whom), MONSTER/monster.bin (walk 0, asleep 5, hurt 6, stand 7), MONSTER/m_attack.bin (strike 2, shoot 4).
#ifndef _WIN32
#include <sys/mman.h>
#endif
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
struct Bytes{const u8*p=nullptr;size_t n=0;u32 b(size_t a)const{return a<n?p[a]:0;}u32 h(size_t a)const{return a+1<n?p[a]|p[a+1]<<8:0;}int s(size_t a)const{return (int16_t)h(a);}u32 w(size_t a)const{return h(a)|h(a+2)<<16;}Bytes cut(size_t a,size_t l)const{return a<=n&&l<=n-a?Bytes{p+a,l}:Bytes{};}};   // never reads past the end, whatever the file says
static struct{Bytes all,md,mon,att;} pack_;
// their packing: copies, whole bytes, and two bytes out of nine small patterns
static std::vector<u8> unpx(Bytes b){std::vector<u8> o;if(b.n<20||memcmp(b.p,"PKDPX",5))return o;const size_t n=std::min<size_t>(b.w(16),1<<20);o.reserve(n+8);size_t i=20;while(o.size()<n&&i<b.n){const u32 c=b.b(i++);for(int k=7;k>=0&&o.size()<n;k--){if(c>>k&1){o.push_back(b.b(i++));continue;}const int hi=b.b(i)>>4,lo=b.b(i)&15;i++;int q=0;while(q<9&&b.b(7+q)!=(u32)hi)q++;
    if(q==9){const long at=(long)o.size()-0x1000+(lo<<8|b.b(i++));if(at<0||at>=(long)o.size())return {};for(int j=0;j<hi+3;j++)o.push_back(o[at+j]);}
    else if(!q){o.push_back(lo*17);o.push_back(lo*17);}
    else{int v[4]={lo,lo,lo,lo};if(q<5){if(q==1)for(int&x:v)x++;v[q-1]--;}else{if(q==5)for(int&x:v)x--;v[q-5]++;}o.push_back((v[0]&15)<<4|(v[1]&15));o.push_back((v[2]&15)<<4|(v[3]&15));}}}o.resize(n);return o;}
static Bytes inPack(Bytes f,int i){return i>=0&&(u32)i<f.w(4)?f.cut(f.w(8+8*i),f.w(12+8*i)):Bytes{};}
struct Wan{std::vector<u8> d;Bytes w;u32 poses=0,groups=0,imgs=0,pal=0;int n=0;bool ok=false;
  Wan(Bytes f):d(unpx(f)){w={d.data(),d.size()};if(w.n<16||memcmp(w.p,"SIR0",4))return;const u32 h=w.w(4),a=w.w(h),g=w.w(h+4);poses=w.w(a);groups=w.w(a+8);n=w.h(a+12);imgs=w.w(g);pal=w.w(w.w(g+4));ok=poses&&groups&&imgs&&pal;}
  struct F{int t,pose,x,y;};
  std::vector<F> anim(int k,int dir)const{std::vector<F> o;if(k>=n)return o;const u32 g=w.w(groups+8*k);if(!g||dir>=(int)w.h(groups+8*k+4))return o;for(u32 a=w.w(g+4*dir);w.b(a)&&o.size()<80;a+=12)o.push_back({(int)w.b(a),(int)w.h(a+2),w.s(a+4),w.s(a+6)});return o;}
  // one picture, colour numbers in a field of 160 x 160, the creature's own point in the middle
  void draw(int k,std::vector<u8>&im)const{im.assign(160*160,0);static const int W[3][4]={{8,16,32,64},{16,32,32,64},{8,8,16,32}},H[3][4]={{8,16,32,64},{8,8,16,32},{16,32,32,64}};std::map<int,std::vector<u8>> mem;u32 a=w.w(poses+4*k);
    for(int part=0;part<64&&a+10<=w.n;part++,a+=10){const int i=w.s(a);const u32 f1=w.h(a+4),f2=w.h(a+6),f3=w.h(a+8);const int t=f3&1023;
      if(i>=0){auto&o=mem[t];o.clear();for(u32 z=w.w(imgs+4*i);w.h(z+4)&&o.size()<8192;z+=12){const u32 src=w.w(z),l=w.h(z+4);for(u32 j=0;j<l;j++)o.push_back(src?w.b(src+j):0);}}
      auto q=mem.upper_bound(t);if(q!=mem.begin()&&(f1>>14)<3){--q;const auto&o=q->second;const int ww=W[f1>>14][f2>>14],hh=H[f1>>14][f2>>14],x0=(int)(f2&511)-256+80,y0=((f1&255)>=128?(int)(f1&255)-256:(int)(f1&255))+80;size_t at=(size_t)(t-q->first)*128;
        for(int ty=0;ty<hh/8;ty++)for(int tx=0;tx<ww/8;tx++)for(int y=0;y<8;y++)for(int x=0;x<8;x++){const size_t j=at+(ty*(ww/8)+tx)*32+y*4+x/2;if(j>=o.size())continue;const int v=o[j]>>(4*(x&1))&15;if(!v)continue;const int X=x0+(f2&0x1000?ww-1-tx*8-x:tx*8+x),Y=y0+(f2&0x2000?hh-1-ty*8-y:ty*8+y);if(X>=0&&Y>=0&&X<160&&Y<160&&!im[Y*160+X])im[Y*160+X]=v;}}
      if(f2&0x800)break;}}};
// ---------- colours ----------
// The drawings of the other game are a little different in colour. Each colour goes towards the one of the creature's own drawing here that is like it, the less the more they differ; and what the rare colouring changes there, it changes here.
static V3 toLab(u32 c){auto l=[](int v){float f=v/255.f;return f>.04045f?std::pow((f+.055f)/1.055f,2.4f):f/12.92f;};const float r=l(c&255),g=l(c>>8&255),b=l(c>>16&255);auto f=[](float x){return x>.008856f?std::cbrt(x):7.787f*x+16/116.f;};const float x=f((.4124f*r+.3576f*g+.1805f*b)/.9505f),y=f(.2126f*r+.7152f*g+.0722f*b),z=f((.0193f*r+.1192f*g+.9505f*b)/1.089f);return {116*y-16,500*(x-y),200*(y-z)};}
static u32 fromLab(V3 c){auto g=[](float t){return t>6/29.f?t*t*t:3*(6/29.f)*(6/29.f)*(t-4/29.f);};const float fy=(c.x+16)/116,X=g(fy+c.y/500)*.9505f,Y=g(fy),Z=g(fy-c.z/200)*1.089f;auto v=[](float f){f=cl01(f);f=f>.0031308f?1.055f*std::pow(f,1/2.4f)-.055f:12.92f*f;return (u32)std::lround(f*255);};return 0xff000000|v(.0556f*X-.2040f*Y+1.0572f*Z)<<16|v(-.9689f*X+1.8758f*Y+.0415f*Z)<<8|v(3.2406f*X-1.5372f*Y-.4986f*Z);}
static void dress(int sp,const u32*raw,u32 out[2][16]){auto a=unlz(r32(0x0823730Cu+8*sp)),b=unlz(r32(0x082380CCu+8*sp)),d=unlz(r32(0x082350ACu+8*sp));int use[16]={0};for(size_t i=0;i<d.size()&&i<2048;i++){use[d[i]&15]++;use[d[i]>>4]++;}std::vector<std::pair<V3,V3>> K;for(int i=1;i<16;i++)if(use[i]>6)K.push_back({toLab(bgr(a[2*i]|a[2*i+1]<<8)),toLab(bgr(b[2*i]|b[2*i+1]<<8))});
  for(int i=0;i<16;i++){out[0][i]=out[1][i]=i?raw[i]|0xff000000:0;if(!i||K.empty())continue;V3 c=toLab(raw[i]);if(c.x<9)continue;
    // Four are plain grey over there and brown or olive here, and Bulbasaur's skin is the green of its bulb: these take the tint of their own drawing, the light stays
    if((sp==74||sp==75||sp==76||r16(0x08251FEEu+2*(sp-1))==344)&&std::fabs(c.y)<13&&std::fabs(c.z)<13&&c.x<96){float d=1e9f;V3 t=c;for(auto&k:K)if(k.first.z>14&&k.first.y<5&&std::fabs(k.first.x-c.x)<d){d=std::fabs(k.first.x-c.x);t=k.first;}c.y=t.y;c.z=t.z;}
    if(sp==1&&c.z<50&&c.y<-10&&c.x>70)c=c.x>85?V3{74,-35,4}:V3{56,-17,-8};
    auto far=[&](V3 q){float x=.6f*(c.x-q.x),y=c.y-q.y,z=c.z-q.z;return std::sqrt(x*x+y*y+z*z);};float best=1e9f;V3 near;for(auto&k:K)if(far(k.first)<best){best=far(k.first);near=k.first;}
    const V3 o=mixv(c,near,.7f*cl01((45-best)/25));V3 move{0,0,0};float all=0;for(auto&k:K){const float w=std::exp(-(far(k.first)-best)/4);move=move+(k.second-k.first)*w;all+=w;}out[0][i]=fromLab(o);out[1][i]=fromLab(o+move*(1/all));}}
// ---------- one creature ----------
enum{Q_WALK,Q_STAND,Q_HIT,Q_SHOOT,Q_HURT,Q_FAINT};static const int CELL=128,FOOT=104;   // each creature has its own field of 128 x 128 on the lower half of the sheet; its feet stand on row 104
struct Moves{bool have=false;struct F{int pic,t;};std::vector<F> set[6][8];struct Pic{short x,y,w,h;u32 at;};std::vector<Pic> pics;std::vector<u8> px;u32 pal[2][16];int tall=24;u32 used=0;bool cut=false;};
static bool floats(int sp){static const std::set<int> F={12,15,41,42,49,81,82,92,93,94,109,110,142,144,145,146,151,165,166,169,176,187,188,189,193,198,200,201,227,249,250,251};return F.count(sp)>0;}   // the ones that never touch the ground
// The first line of the list for a number is the creature itself; later ones are its other shapes (28 letters, 4 Deoxys) or people of that game's story.
static int drawingOf(int sp,int form){const int want=r16(0x08251FEEu+2*(sp-1));int k=sp==201?form:sp==410?1:0;const u32 n=std::min<u32>(pack_.md.w(4),600);for(u32 i=1;i<n;i++)if((int)pack_.md.h(8+68*i+4)==want&&!k--)return pack_.md.h(8+68*i+16);return -1;}   // 410: in this game Deoxys has the shape of attack
static bool readMoves(int sp,int form,Moves&s){const int no=drawingOf(sp,form);if(no<0)return false;const Wan a(inPack(pack_.mon,no)),b(inPack(pack_.att,no));if(!a.ok||!b.ok)return false;u32 raw[16];for(int i=0;i<16;i++)raw[i]=a.w.w(a.pal+4*i)&0xffffff;dress(sp,raw,s.pal);
  static std::vector<u8> im;std::map<std::array<int,4>,int> ix;std::map<std::pair<int,int>,Moves::Pic> known;auto pic=[&](const Wan&w,int which,int pose)->Moves::Pic{auto q=known.find({which,pose});if(q!=known.end())return q->second;w.draw(pose,im);int x0=160,y0=160,x1=0,y1=0;for(int i=0;i<160*160;i++)if(im[i]){x0=std::min(x0,i%160);x1=std::max(x1,i%160+1);y0=std::min(y0,i/160);y1=std::max(y1,i/160+1);}Moves::Pic p{0,0,0,0,(u32)s.px.size()};if(x1>x0){p={(short)(x0-80),(short)(y0-80),(short)(x1-x0),(short)(y1-y0),(u32)s.px.size()};for(int y=y0;y<y1;y++)s.px.insert(s.px.end(),&im[y*160+x0],&im[y*160+x1]);}return known[{which,pose}]=p;};
  for(int d=0;d<8;d++){const auto walk=a.anim(0,d);if(walk.empty())return false;int low=-99;for(auto&f:walk){auto p=pic(a,0,f.pose);if(p.w)low=std::max(low,p.y+p.h+f.y);}if(low==-99)return false;static const struct{int which,k;bool off;} S[6]={{0,0,true},{0,7,true},{1,2,false},{1,4,false},{0,6,false},{0,5,false}};   // where a blow moves the body is left out: the fight here does its own moving
    for(int q=0;q<6;q++){const Wan&w=S[q].which?b:a;auto L=w.anim(S[q].k,d);const bool none=L.empty();if(none){s.cut=true;L=walk;L.resize(1);}for(auto&f:L){const int wh=none?0:S[q].which,ox=S[q].off?f.x:0,oy=S[q].off?f.y:0;auto key=std::array<int,4>{wh,f.pose,ox,oy-low};auto i=ix.find(key);if(i==ix.end()){auto p=pic(none?a:w,wh,f.pose);p.x+=ox;p.y+=oy-low;if(p.w&&(p.x< -CELL/2||p.x+p.w>CELL/2||p.y< -FOOT||p.y+p.h>CELL-FOOT))s.cut=true;i=ix.emplace(key,(int)s.pics.size()).first;s.pics.push_back(p);}s.set[q][d].push_back({i->second,f.t});}}}
  s.tall=std::max<int>(8,s.pics[s.set[Q_STAND][2][0].pic].h);return s.have=true;}
static std::map<int,Moves> movesKept;static const Moves NO_MOVES{};static u32 movesClock=0;
static const Moves& movesOf(int sp,int form){if(!pack_.all.p||sp<1||sp>411)return NO_MOVES;const int key=sp*32+(sp==201?form:0);auto i=movesKept.find(key);if(i==movesKept.end()){if(movesKept.size()>=40){auto old=movesKept.begin();for(auto k=movesKept.begin();k!=movesKept.end();++k)if(k->second.used<old->second.used)old=k;movesKept.erase(old);}i=movesKept.emplace(key,Moves()).first;readMoves(sp,form,i->second);if(!i->second.have){i->second=Moves();}}i->second.used=++movesClock;return i->second;}
static bool strides(const RtMon&m){return movesOf(m.sp,m.form).have;}
// ---------- on the sheet ----------
static std::map<int,long> cellHas;   // which picture each field holds now; empty after the sheet was made anew
static int cellOf(int slot){return slot>=50?3+(slot-50)/2:(slot==48?2:(slot-40)/2);}
static std::vector<u32> cellPicture(const Moves&s,int pic,bool shiny){std::vector<u32> o(CELL*CELL,0);const auto&p=s.pics[pic];for(int y=0;y<p.h;y++)for(int x=0;x<p.w;x++){const int X=CELL/2+p.x+x,Y=FOOT+p.y+y,v=s.px[p.at+y*p.w+x];if(v&&X>=0&&Y>=0&&X<CELL&&Y<CELL)o[Y*CELL+X]=s.pal[shiny][v];}return o;}
static void fillCell(RtMon&m,int pic){const long key=(((long)m.sp*32+m.form)*2+m.shiny)*1024+pic;const int c=cellOf(m.slot);auto was=cellHas.find(c);if(was!=cellHas.end()&&was->second==key)return;auto o=cellPicture(movesOf(m.sp,m.form),pic,m.shiny);glBindTexture(GL_TEXTURE_2D,spriteTex);glTexSubImage2D(GL_TEXTURE_2D,0,c%4*CELL,512+c/4*CELL,CELL,CELL,GL_RGBA,GL_UNSIGNED_BYTE,o.data());cellHas[c]=key;m.pic=pic;}
// How big one dot is: as tall as its own drawing here, but the dots stay about as big as the hero's
static float dotSize(const RtMon&m){const float t=std::max(.001f,trueSize(m)),high=t*(m.bx[0].y1-m.bx[0].y0);return m.px/t*std::max(.7f,std::min(1.1f,16*high/movesOf(m.sp,m.form).tall))/16;}
// Picks the picture. Walking, the way counts and not the time, so the feet keep up with the ground.
static void movePic(RtMon&m){const Moves&s=movesOf(m.sp,m.form);const float dt=std::max(0.f,std::min(.05f,rt.T-m.lastT));m.lastT=rt.T;float d=flat(m.p,m.was);m.was=m.p;if(d>1.2f)d=0;if(d>.004f)m.goT=.13f;else m.goT-=dt;const bool go=m.goT>0;
  const bool hit=m.st==S_WIND||m.st==S_STRIKE||m.st==S_REC;const int q=m.st==S_FAINT?Q_FAINT:m.st==S_HURT?Q_HURT:hit?(m.mv>=0&&m.mv<(int)m.m.size()&&m.m[m.mv].style==MELEE?Q_HIT:Q_SHOOT):go?Q_WALK:Q_STAND;if(q!=m.set){m.set=q;m.setT=0;}
  int o=m.look;{const float a=std::atan2(m.face.x,m.face.z)/.7854f;const int k=((int)std::lround(a)+8)&7;if(std::fabs(std::remainder(a-o,8.f))>.62f)o=k;}m.look=o;   // a little sticky, or it flickers between two directions
  auto&A=s.set[q][o];float all=0;for(auto&f:A)all+=f.t/60.f;const float stride=std::max(.8f,std::min(2.4f,1.3f*s.tall*dotSize(m)));if(q==Q_WALK&&!floats(m.sp))m.setT+=std::min(d/stride,dt*3.2f)*all;else m.setT+=dt*(q==Q_WALK?1.3f:q==Q_HIT||q==Q_SHOOT?.8f:1);
  float t=m.setT;if(q<2)t=std::fmod(t,all);else if(m.st==S_WIND)t=m.setT=std::min(t,all*.3f);else t=std::min(t,all-.001f);int n=0;while(n+1<(int)A.size()&&t>=A[n].t/60.f){t-=A[n].t/60.f;n++;}fillCell(m,A[n].pic);}
// ---------- the pack ----------
// a file as memory: Unix hands over its own pages, Windows gets a copy
#ifdef _WIN32
static Bytes mapFile(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) return {};
  Bytes o;
  if (!_fseeki64(f, 0, SEEK_END)) {
    const long long n = _ftelli64(f);
    rewind(f);
    if (u8* p = n > 0 ? (u8*)malloc((size_t)n) : nullptr) { if (fread(p, 1, (size_t)n, f) == (size_t)n) o = {p, (size_t)n}; else free(p); }
  }
  fclose(f);
  return o;
}
static void unmapFile(Bytes& b) { free((void*)b.p); b = {}; }
#else
static Bytes mapFile(const char*path){const int f=open(path,O_RDONLY);if(f<0)return {};struct stat st;Bytes o;if(!fstat(f,&st)&&st.st_size>0){void*p=mmap(nullptr,st.st_size,PROT_READ,MAP_PRIVATE,f,0);if(p!=MAP_FAILED)o={(const u8*)p,(size_t)st.st_size};}close(f);return o;}
static void unmapFile(Bytes& b){munmap((void*)b.p,b.n);b={};}
#endif
static void packClose(){if(pack_.all.p)unmapFile(pack_.all);pack_={};movesKept.clear();cellHas.clear();}
bool engineMoves(const char*path){packClose();static const bool off=getenv("HD_OLDPICS");if(off||!path)return false;Bytes f=mapFile(path);if(!f.p)return false;pack_.all=f;const u32 a=f.w(4),b=f.w(8),c=f.w(12);if(!memcmp(f.p,"LBM1",std::min<size_t>(4,f.n))&&16+(size_t)a+b+c==f.n){pack_.md=f.cut(16,a);pack_.mon=f.cut(16+a,b);pack_.att=f.cut(16+(size_t)a+b,c);return true;}packClose();return false;}
bool engineMovesOn(){return pack_.all.p!=nullptr;}
// false: not that game, or something is missing in it. An old pack stays as it is then.
bool engineMovesImport(const char*nds,const char*out,std::string&err){Bytes f=mapFile(nds);if(!f.p){err="The file cannot be read.";return false;}struct Shut{Bytes f;~Shut(){unmapFile(f);}}shut{f};if(f.n<0x200||memcmp(f.p,"POKEDUN SORA",12)){err="That is not Explorers of Sky for the DS.";return false;}
  const u32 fnt=f.w(0x40),fat=f.w(0x48);std::map<std::string,Bytes> L;std::function<void(u32,std::string,int)> ls=[&](u32 dir,std::string pre,int deep){u32 e=fnt+8*(dir&0xfff);u32 o=fnt+f.w(e),id=f.h(e+4);for(int guard=0;guard<4000&&f.b(o);guard++){const u32 l=f.b(o)&127;const bool sub=f.b(o)&128;std::string nm;for(u32 i=0;i<l;i++)nm+=(char)f.b(o+1+i);o+=1+l;if(sub){if(deep<4)ls(f.h(o),pre+nm+"/",deep+1);o+=2;}else{const u32 a=f.w(fat+8*id),b=f.w(fat+8*id+4);if(b>=a)L[pre+nm]=f.cut(a,b-a);id++;}}};ls(0xf000,"",0);
  const Bytes q[3]={L["BALANCE/monster.md"],L["MONSTER/monster.bin"],L["MONSTER/m_attack.bin"]};for(auto&b:q)if(!b.n){err="The creatures are missing in this file.";return false;}
  const std::string part=std::string(out)+".part";FILE*o=fopen(part.c_str(),"wb");bool ok=o;if(o){const u32 h[3]={(u32)q[0].n,(u32)q[1].n,(u32)q[2].n};ok&=fwrite("LBM1",1,4,o)==4&&fwrite(h,4,3,o)==3;for(auto&b:q)ok&=fwrite(b.p,1,b.n,o)==b.n;ok&=!fclose(o);}if(!ok||!putInPlace(part.c_str(),out)){remove(part.c_str());err="There is not enough room to keep the creatures.";return false;}return true;}
// test: every creature, every shape, both colourings. One line about each that is not whole; sheet: 40 columns of 48 x 48 (standing, seen from the front and a little from the side), the rare colouring below
int engineTestMoves(std::vector<u32>*sheet,int*wide,int*high,double*slowest){int bad=0,n=0;std::vector<std::array<int,2>> all;for(int sp=1;sp<412;sp++)if(sp<252||sp>276)for(int f=0;f<(sp==201?28:1);f++)all.push_back({sp,f});const int W=40*48,H=((int)all.size()+39)/40*96;if(sheet){sheet->assign(W*H,0xff6e8c6e);*wide=W;*high=H;}*slowest=0;
  for(auto&q:all){movesKept.clear();auto t0=std::chrono::steady_clock::now();const Moves&s=movesOf(q[0],q[1]);*slowest=std::max(*slowest,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());bool ok=s.have&&!s.cut;if(s.have)for(auto&p:s.pics)ok&=p.w>0;if(!ok){bad++;printf("creature %d shape %d: %s\n",q[0],q[1],!s.have?"no pictures":s.cut?"a picture is missing or does not fit":"an empty picture");}
    if(sheet&&s.have)for(int c=0;c<2;c++){auto o=cellPicture(s,s.set[Q_STAND][1][0].pic,c);const int k=s.tall>42?2:1,X=n%40*48,Y=n/40*96+c*48;for(int y=0;y<48;y++)for(int x=0;x<48;x++){const int sx=64+(x-24)*k,sy=FOOT+3+(y-47)*k;if(sx<0||sy<0||sx>=128||sy>=128)continue;const u32 v=o[sy*128+sx];if(v)(*sheet)[(Y+y)*W+X+x]=v;}}n++;}movesKept.clear();return bad;}

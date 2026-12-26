// Reads the text of the game's own windows back from their dots, by exact comparison with the letters stored in the game file.
// It needs no memory of what was printed before, so it also works right after a saved state is loaded in the middle of a talk.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
struct Letter{short x,y;uint8_t ch,font,w,fg,sh;};   // x, y: corner of the letter's box inside the window; ch: the game's own number; font 0 small, 1 normal, 2 male, 3 female, 4 the other small one
struct LetterShape{  uint16_t fg[16],sh[16];uint8_t ch,font,w,n,ox,oy,h,fh;};
static std::vector<LetterShape> letterShapes;static std::vector<int> letterBy[1<<9];   // sorted by what the first dot has around it
static const char* const LETTER_MISC[][2]={{"\x2A","o"},{"\xB4","'"},{"\xB3","‘"},{"\xB1","“"},{"\xB2","”"},{"\xAB","!"},{"\xAC","?"},{"\xAD","."},{"\xAE","-"},{"\xB0","…"},{"\xB5","♂"},{"\xB6","♀"},{"\xB7","₽"},{"\xB8",","},{"\xB9","×"},{"\xBA","/"},{"\xEF","▶"},{"\xF0",":"},{"\x1B","é"},{"\x06","É"},{"\x34","Lv"},{"\x5B","%"},{"\x5C","("},{"\x5D",")"},{"\x53","PK"},{"\x54","MN"},{"\x2D","&"},{"\x2E","+"},{"\x35","="},{"\x36",";"},{"\x79","▲"},{"\x7A","▼"},{"\x7B","◀"},{"\x7C","▶"}};
static std::string letterText(uint8_t c){if(c>=0xBB&&c<0xBB+26)return std::string(1,char('A'+c-0xBB));if(c>=0xD5&&c<0xD5+26)return std::string(1,char('a'+c-0xD5));if(c>=0xA1&&c<=0xAA)return std::string(1,char('0'+c-0xA1));for(auto&m:LETTER_MISC)if((uint8_t)m[0][0]==c)return m[1];return "";}
static int letterKey(const uint16_t*r){return (r[0]>>1&3)|(r[1]&7)<<2|(r[2]&7)<<5|(r[3]&1)<<8;}   // rows from the first dot on, bit 0 = its own column
static void lettersInit(const uint8_t* rom){
  struct F{uint32_t a;int n;uint32_t w;};static const F fonts[5]={{0x1eaf00,0x20,0x1eef00},{0x1ff300,0x40,0x207300},{0x20f618,0x40,0x217618},{0x21f930,0x40,0x227930},{0x1f3100,0x40,0x1fb100}};
  letterShapes.clear();for(auto&k:letterBy)k.clear();
  for(int f=0;f<5;f++)for(int i=1;i<0xF7;i++){const uint8_t*p=rom+fonts[f].a+fonts[f].n*i;LetterShape s{};s.ch=i;s.font=f;s.w=rom[fonts[f].w+i];int W=fonts[f].n==0x20?8:16;if(!s.w||s.w>W)continue;int n=0,mx=99,my=0;
    for(int y=0;y<16;y++)for(int x=0;x<s.w;x++){int t=(W==8?y/8:(y/8)*2+x/8),v=p[t*16+(y&7)*2]|p[t*16+(y&7)*2+1]<<8;v=v>>(14-2*(x&7))&3;if(v==1){s.fg[y]|=1<<x;n++;if(x<mx)mx=x,my=y;s.h=s.fh=y+1;}else if(v==2){s.sh[y]|=1<<x;s.h=std::max<int>(s.h,y+1);}}
    if(!n||letterText(i).empty())continue;s.n=n;s.ox=mx;s.oy=my;bool same=false;for(auto&o:letterShapes)if(o.w==s.w&&o.ch==s.ch&&!memcmp(o.fg,s.fg,64))same=true;if(!same)letterShapes.push_back(s);}
  std::stable_sort(letterShapes.begin(),letterShapes.end(),[](auto&a,auto&b){return a.n*32+a.w-(a.ch==0x2A)*16>b.n*32+b.w-(b.ch==0x2A)*16;});
  for(int i=0;i<(int)letterShapes.size();i++){auto&s=letterShapes[i];uint16_t r[4];for(int q=0;q<4;q++)r[q]=s.oy+q<16?s.fg[s.oy+q]>>s.ox:0;int in=std::min(3,s.w-s.ox),care=(((1<<in)-1)>>1)|((1<<in)-1)<<2|((1<<in)-1)<<5|1<<8,k=letterKey(r);
    for(int j=0;j<512;j++)if((j&care)==(k&care))letterBy[j].push_back(i);}}
// px: one colour number for every dot. Dots that were taken by a letter become the ground they stand on in `rest`; returns how many dots of ink were left over.
static int readLetters(const uint8_t*px,int W,int H,std::vector<Letter>&out,std::vector<uint8_t>*rest=nullptr){
  out.clear();std::vector<uint8_t> q(px,px+W*H);std::vector<uint32_t> bits(16*(size_t)H*(W/16+2));const int S=W/16+2;auto B=[&](int c,int y)->uint32_t*{return &bits[((size_t)c*H+y)*S];};
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)B(q[y*W+x]&15,y)[x>>4]|=1u<<(x&15);
  auto row=[&](int c,int x,int y)->uint16_t{if(y<0||y>=H||x<0)return 0;uint32_t*b=B(c,y);int i=x>>4,s=x&15;return (uint16_t)((b[i]|(uint32_t)b[i+1]<<16)>>s);};
  auto clear=[&](int c,int x,int y){B(c,y)[x>>4]&=~(1u<<(x&15));};
  int back[16]={0};for(auto v:q)back[v&15]++;int ground=(int)(std::max_element(back,back+16)-back);
  for(int x=0;x<W;x++)for(int y=0;y<H;y++){int f=q[y*W+x]&15;if(f==ground||!(B(f,y)[x>>4]>>(x&15)&1))continue;uint16_t r[4];for(int i=0;i<4;i++)r[i]=row(f,x,y+i);
    for(int gi:letterBy[letterKey(r)]){const LetterShape&s=letterShapes[gi];int X=x-s.ox,Y=y-s.oy;if(X<0||X+s.w>W||Y<-2||Y+s.fh>H)continue;const int bot=std::min<int>(s.h,H-Y);const uint16_t m=(uint16_t)((1u<<s.w)-1);bool ok=true;for(int i=std::max(0,-Y);i<bot&&ok;i++)ok=(row(f,X,Y+i)&m)==s.fg[i];if(!ok)continue;
      int sc=-1;for(int i=std::max(0,-Y);i<bot&&sc<0;i++)if(s.sh[i])sc=q[(Y+i)*W+X+__builtin_ctz(s.sh[i])]&15;if(sc==f)continue;if(sc>=0)for(int i=std::max(0,-Y);i<bot&&ok;i++)ok=(row(sc,X,Y+i)&s.sh[i])==s.sh[i];if(!ok)continue;
      for(int i=std::max(0,-Y);i<bot;i++)for(int k=0;k<s.w;k++){if(s.fg[i]>>k&1)clear(f,X+k,Y+i),q[(Y+i)*W+X+k]|=16;else if(sc>=0&&s.sh[i]>>k&1)q[(Y+i)*W+X+k]|=16;}
      out.push_back({(short)X,(short)Y,s.ch,s.font,s.w,(uint8_t)f,(uint8_t)std::max(0,sc)});break;}}
  // a comma and an apostrophe have one shape: which it is depends on the height of the letters beside it
  auto mark=[](uint8_t c){return c==0xB8||c==0xB4||c==0xB3||c==0xAD||c==0xAE||c==0xB0||c==0x2A;};for(auto&p:out)if(mark(p.ch)){int best=99,y0=0;for(auto&l:out)if(!mark(l.ch)&&std::abs(l.y-p.y)<=9&&(p.ch!=0xB8||l.y==p.y||l.y>p.y+4)&&l.x<p.x+14&&l.x+l.w>p.x-10){int d=std::abs(l.x+l.w/2-p.x);if(d<best)best=d,y0=l.y;}if(best<99&&y0!=p.y){if(p.ch==0xB8&&p.y<y0)p.ch=0xB4;p.y=y0;}}
  std::stable_sort(out.begin(),out.end(),[](const Letter&a,const Letter&b){return a.y!=b.y?a.y<b.y:a.x<b.x;});
  int left=0;for(auto&v:q)if(v&16)v=ground;for(auto v:q)left+=v!=ground;if(rest)rest->swap(q);return left;}

// The game shouts every name; the new look writes them the way books do: BAG becomes Bag, POKéMON becomes Pokémon.
static std::string letterCase(const std::string&s){
  static const char*const keep[]={"HP","PP","TM","HM","PC","TV","ID","OK","VS","SS","PKMN","DVD","IV","II","III","GB"};std::string o;size_t i=0;
  auto len=[&](size_t k){return (s[k]>='A'&&s[k]<='Z')?1:(s[k]=='\xC3'&&k+1<s.size()&&(s[k+1]=='\xA9'||s[k+1]=='\x89'))?2:0;};
  while(i<s.size()){int n=len(i);if(!n||n==2){bool low=s[i]>='a'&&s[i]<='z';o+=s[i++];while(low&&i<s.size()&&((s[i]>='a'&&s[i]<='z')||(s[i]>='A'&&s[i]<='Z')))o+=s[i++];if(n==2)o+=s[i++];continue;}
    size_t j=i;std::string w;int c=0;while(j<s.size()&&(n=len(j))){w.append(s,j,n);j+=n;c++;}bool mixed=j<s.size()&&s[j]>='a'&&s[j]<='z',same=c<2||mixed;for(auto k:keep)same|=w==k;const bool own=(o.size()>1&&o.back()=='\'')||(o.size()>3&&o.compare(o.size()-3,3,"\xE2\x80\x99")==0);if(own&&w.size()==1&&!mixed){o+=char(w[0]+32);i=j;continue;}   /* DIGLETT'S: Diglett's */
    
    if(w=="OF"&&!o.empty())o+="of";else if(same){o+=w;while(mixed&&j<s.size()&&s[j]>='a'&&s[j]<='z')o+=s[j++];}else for(size_t k=0;k<w.size();k++)o+=k&&w[k]>='A'&&w[k]<='Z'?char(w[k]+32):w[k];i=j;}
  return o;}

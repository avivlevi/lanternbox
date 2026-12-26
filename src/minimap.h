// The small map in the corner: the original drawing of the area the hero is in. Included by engine.cpp after modern.h.
// A small area is shown whole. A larger one keeps its size and the part around the hero is shown. Opened, the whole area fills the screen.
static const char* MFS=R"(in vec2 uv;out vec4 o;uniform sampler2D a;uniform vec4 src,sz;uniform vec3 lamp;uniform float al;
void main(){vec2 q=vec2(uv.x,1.-uv.y),p=q*sz.xy,d=abs(p-sz.xy*.5)-sz.xy*.5+sz.z;float e=length(max(d,0.))+min(max(d.x,d.y),0.)-sz.z,in_=clamp(.5-e,0.,1.);
 vec2 st=src.zw/sz.xy;vec3 c=vec3(0);for(int j=0;j<4;j++)for(int i=0;i<4;i++)c+=texture(a,src.xy+(p+(vec2(i,j)-1.5)*.25)*st).rgb;c/=16.;
 if(lamp.z>0.)c=mix(c,vec3(.03,.06,.09),smoothstep(lamp.z*.7,lamp.z,length((q-lamp.xy)*sz.xy)));o=vec4(c,al*in_);})";
static struct Mini{MapBox box{};bool on=false,all=false,want=false,ready=false;float a=0,q=0,last=-1,wait=0;u32 key=0;GLuint t=0,p=0;int x=0,y=0,w=0,h=0;float r[4]={0,0,0,0};std::string name;}mini;
void engineMap(const MapBox*b,bool open){mini.on=b!=nullptr;if(b)mini.box=*b;mini.want=mini.on&&open;if(!mini.on)mapOpen=false;}
int engineMapSeen(float o[4]){for(int i=0;i<4;i++)o[i]=mini.r[i];return !mini.on||mini.a<.5f?0:mapOpen?2:1;}
static void miniGL(){mini.p=prog(QVS,MFS);mini.t=0;mini.key=0;mini.ready=false;mini.last=-1;}
static void miniGone(){mini.a=mini.q=0;mapOpen=mini.want=false;mini.last=T;}
// every kind of square is drawn once and then copied: a large area takes about a millisecond
// A place no larger than 16x13 squares to walk on (houses, shops, Pokemon Centers) is seen whole or nearly so in the game itself: no map there. 70% or more of it is on the open phone's screen with the hero in its middle.
// Rooms and caves are cut to what can be walked on and two squares around it: the rest is solid rock or black.
static void miniPaint(){const int gw=mapW+2*EXT;if(mapW<1||mapH<1||grid.size()<(size_t)gw*(mapH+2*EXT))return;int x0=mapW,y0=mapH,x1=0,y1=0;{for(int y=0;y<mapH;y++)for(int x=0;x<mapW;x++)if(!(grid[(size_t)(y+EXT)*gw+x+EXT]>>10&3)){x0=std::min(x0,x);x1=std::max(x1,x+1);y0=std::min(y0,y);y1=std::max(y1,y+1);}
    mini.all=x1>x0&&x1-x0<=16&&y1-y0<=13;if(x1<=x0||!(indoor||r8(MAPHDR+0x17)==4)){x0=y0=0;x1=mapW;y1=mapH;}else{x0=std::max(0,x0-2);y0=std::max(0,y0-2);x1=std::min(mapW,x1+2);y1=std::min(mapH,y1+2);}}
  const int W=(x1-x0)*16,H=(y1-y0)*16;if(W>4096||H>4096)return;std::vector<u32> o((size_t)W*H),*sq[1024]={};std::deque<std::vector<u32>> keep;
  for(int y=0;y<y1-y0;y++)for(int x=0;x<x1-x0;x++){const int m=grid[(size_t)(y+y0+EXT)*gw+x+x0+EXT]&0x3ff;if(!sq[m]){keep.emplace_back(256);sq[m]=&keep.back();for(int i=0;i<256;i++)(*sq[m])[i]=here->cellPx(m,i&15,i>>4)|0xff000000;}for(int r=0;r<16;r++)memcpy(&o[(size_t)(y*16+r)*W+x*16],&(*sq[m])[r*16],64);}
  glActiveTexture(GL_TEXTURE0);if(!mini.t)mini.t=tex(4,4,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,GL_LINEAR);glBindTexture(GL_TEXTURE_2D,mini.t);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,o.data());mini.x=x0;mini.y=y0;mini.w=x1-x0;mini.h=y1-y0;mini.ready=true;
  const int s=r8(MAPHDR+0x14)-0x58;mini.name=s>=0&&s<0x6D?letterCase(gtext(r32(0x083F1CAC+4*s),20)):"";}
// The time of day around the map: the bright part of the frame shows how much of the day (or the night) is left. It runs out clockwise from
// the upper left corner, where a small sun or moon tells which of the two it is.
static void miniClock(float x,float y,float w,float h,float al){
  if(clockMode!=TOD_CLOCK)return;
  static const V3 colour[4]={{1.f,.70f,.62f},{1.f,.80f,.25f},{1.f,.50f,.20f},{.50f,.62f,1.f}};
  const int part=clockPart();const V3 c=colour[part];
  const float left=clockLeft(),t=2.6f,all=2*(w+h);float skip=(1-left)*all;
  // four edges, in the order in which the time goes over them; what is over stays white
  const float len[4]={w,h,w,h};float at=0;
  for(int i=0;i<4;i++){
    const float from=cl01((skip-at)/len[i]);at+=len[i];if(from>=1)continue;
    if(i==0)ui.rect(x+w*from,y-t,x+w,y,c,al,0,0,1);
    else if(i==1)ui.rect(x+w,y+h*from-(from>0?0:t),x+w+t,y+h,c,al,0,0,1);
    else if(i==2)ui.rect(x-t,y+h,x+w*(1-from)+(from>0?0:t),y+h+t,c,al,0,0,1);
    else ui.rect(x-t,y-t,x,y+h*(1-from),c,al,0,0,1);
  }
}
static void miniSun(float x,float y,float al){
  if(clockMode!=TOD_CLOCK)return;
  const bool night=clockPart()>=2;
  ui.disc(x,y,9.5f,{0,0,0},.25f*al);ui.disc(x,y,8.6f,MD_INK,al);
  if(night){ui.disc(x,y,5.6f,{.80f,.87f,1.f},al);ui.disc(x+2.7f,y-1.7f,4.7f,MD_INK,al);}
  else{ui.disc(x,y,3.6f,{1.f,.82f,.30f},al);for(int i=0;i<8;i++){const float a=i*.7854f;ui.disc(x+std::cos(a)*5.7f,y+std::sin(a)*5.7f,.95f,{1.f,.82f,.30f},al);}}
}
static void miniDraw(GLuint fin,int W,int H,float light){   // light: how bright the world is, 0 while it must not be seen at all
  if(!mini.on)return;const float dt=mini.last<0?9:std::min(.1f,std::max(0.f,(float)T-mini.last));mini.last=T;
  if(here&&worldHash&&worldHash!=mini.key&&!rt.on){mini.key=worldHash;mini.ready=false;miniPaint();}
  const bool free=light>0&&mini.ready&&!mini.all&&worldHash==mini.key&&!rt.on&&r32(CB2)==CB2_WORLD&&!wLocked();mini.wait=free?mini.wait+dt:0;const bool show=mini.wait>.12f;   // talk, menus and doors take it away
  mini.a=cl01(mini.a+(show?dt/.18f:-dt/.12f));if(!free)mini.want=false;mapOpen=mini.want&&show;mini.q=cl01(mini.q+(mapOpen?dt/.24f:-dt/.2f));const float al=mini.a*light;if(al<=.01f||!mini.ready)return;
  const MapBox&b=mini.box;const float k=b.k,w=mini.w,h=mini.h,px=walkAt().x-mini.x,py=walkAt().z-.38f-mini.y;const int f=heroLooks();
  // small: never smaller than 3.2 points a square, so that houses and paths can be told apart
  const float s=std::min(9.f,std::max(3.2f,std::min(b.w/w,b.h/h)))*k,vw=std::min(w,b.w*k/s),vh=std::min(h,b.h*k/s);auto part=[](float p,float n,float all){return std::max(0.f,std::min(all-n,p-n/2));};
  float S[4]={part(px,vw,w),part(py,vh,h),vw,vh},D[4]={b.r-vw*s,b.t,vw*s,vh*s};
  const float Q=ease(mini.q),top=34*k,fw=b.x1-b.x0,fh=b.y1-b.y0-top,z=std::min(30*k,std::min(fw/w,fh/h)),F[4]={0,0,w,h},E[4]={(b.x0+b.x1)/2-w*z/2,b.y0+top+(fh-h*z)/2,w*z,h*z};for(int i=0;i<4;i++){S[i]+=(F[i]-S[i])*Q;D[i]+=(E[i]-D[i])*Q;}
  for(int i=0;i<4;i++)mini.r[i]=D[i];
  ui.o.clear();ui.W=W;ui.H=H;ui.k=k;ui.ox=ui.oy=0;const float x=D[0]/k,y=D[1]/k,ww=D[2]/k,hh=D[3]/k;if(Q>0)ui.rect(0,0,W/k,H/k,{.03f,.06f,.09f},.86f*Q*al,0,0,1);
  ui.box(x-2.5f,y-1,ww+6,hh+6,6,{0,0,0},.25f*al);ui.box(x-3.2f,y-3.2f,ww+6.4f,hh+6.4f,6,MD_INK,.92f*al);ui.box(x-1.7f,y-1.7f,ww+3.4f,hh+3.4f,4.6f,MD_WHITE,.9f*al);miniClock(x-.6f,y-.6f,ww+1.2f,hh+1.2f,al);ui.box(x-.6f,y-.6f,ww+1.2f,hh+1.2f,3.6f,MD_INK,al);uiFlush(fin,W,H);
  glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,mini.t);const GLint fl=D[2]/S[2]<16?GL_LINEAR:GL_NEAREST;glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,fl);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,fl);
  const float hx=(px-S[0])/S[2],hy=(py-S[1])/S[3];glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glUseProgram(mini.p);glUniform1i(U(mini.p,"a"),0);glUniform4f(U(mini.p,"src"),S[0]/w,S[1]/h,S[2]/w,S[3]/h);glUniform4f(U(mini.p,"sz"),D[2],D[3],3*k,0);glUniform1f(U(mini.p,"al"),al);glUniform3f(U(mini.p,"lamp"),hx,hy,r8(r32(SB1)+0x30)?5*D[2]/S[2]:0);   // in a cave without light only what is near
  blit(mini.p,fin,W,H,D[0]/W*2-1,1-(D[1]+D[3])/H*2,(D[0]+D[2])/W*2-1,1-D[1]/H*2,true);glDisable(GL_BLEND);
  ui.o.clear();ui.sign(f==2?SG_UP:f==3?SG_LEFT:f==4?SG_RIGHT:SG_DOWN,x+hx*ww,y+hy*hh,6.4f+3.6f*Q,MD_CYAN,al,1.7f,MD_INK);miniSun(x-1,y-1,al);if(Q>.3f&&mini.name.size())ui.text(mini.name,b.x0/k+2,b.y0/k+21,20,MD_WHITE,(Q-.3f)/.7f*al,0,0,FBOLD);uiFlush(fin,W,H);ui.o.clear();}

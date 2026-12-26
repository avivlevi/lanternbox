// Meeting a creature of which there is only one, in a fight that begins with it standing there.
// The lights go, its own weather comes, it gathers its strength, and with its cry the whole place becomes its own (legroom.h).
// When half of its life is gone, the place breaks out once more. HD_LEGEND=0 leaves such a meeting like any other.
// Included by realtime.h; what is drawn over the picture is in legendui.h, the light is asked for by engine.cpp.
enum{WAY_ICE,WAY_LAVA,WAY_BOLT,WAY_HANG,WAY_BLOOM,WAY_WATER,WAY_ROCK,WAY_STEEL};
struct LegendWay{int sp,way;V3 light;};   // the number inside the game, what it does to the place, the colour of its light
static const LegendWay* legWay(int sp){
  static const LegendWay ALL[]={
    {144,WAY_ICE,{.55f,.95f,1.55f}},{145,WAY_BOLT,{1.7f,1.45f,.55f}},{146,WAY_LAVA,{2.0f,.85f,.25f}},{150,WAY_HANG,{1.15f,.55f,1.6f}},
    {151,WAY_HANG,{1.65f,.75f,1.25f}},{249,WAY_WATER,{.70f,1.05f,1.6f}},{250,WAY_LAVA,{2.0f,1.05f,.35f}},{251,WAY_BLOOM,{.75f,1.55f,.60f}},
    {243,WAY_BOLT,{1.7f,1.45f,.55f}},{244,WAY_LAVA,{2.0f,.80f,.25f}},{245,WAY_ICE,{.55f,1.05f,1.55f}},
    {401,WAY_ROCK,{1.6f,1.05f,.60f}},{402,WAY_ICE,{.60f,1.10f,1.55f}},{403,WAY_STEEL,{1.15f,1.25f,1.45f}},
    {404,WAY_WATER,{.45f,.85f,1.7f}},{405,WAY_LAVA,{2.0f,.70f,.22f}},{406,WAY_HANG,{.50f,1.6f,.85f}},
    {407,WAY_HANG,{1.7f,.70f,.70f}},{408,WAY_HANG,{.60f,.90f,1.75f}},{409,WAY_HANG,{1.65f,1.40f,.70f}},{410,WAY_HANG,{1.6f,.75f,.45f}}};
  for(auto&w:ALL)if(w.sp==sp)return &w;return nullptr;
}
static bool legWho(){return rt.special&&!rt.trainer&&legWay(rt.foe.sp);}
static bool legOn(){static const bool off=getenv("HD_LEGEND")&&!atoi(getenv("HD_LEGEND"));return !off&&legWho();}
static int legKindOf(){const LegendWay*w=legWay(rt.foe.sp);return w?w->way:WAY_HANG;}
static V3 legCol(){const LegendWay*w=legWay(rt.foe.sp);return w?w->light:V3{1,1,1};}

static const float LEG_CRY=1.95f,LEG_NAME=4.10f,LEG_LONG=6.0f;   // seconds of the opening: the cry, its name, the end
static float legLong(){return LEG_LONG;}

static struct LegendShow{
  float dim=0,flash=0,power=0;       // how dark the place is, a stroke of lightning, how strong the creature's own light is
  float owed=0,drawn=0,nextBolt=0;   // particles due, seconds until the next stroke
  bool cried=false,began=false;
  float rage=-1;int bursts=0;        // seconds since it broke out a second time (-1: not yet), how many places of the edge have burst
  V3 rock,light;                     // where it stood, where its light is
} leg;
static void legBolt(V3 p,float high){   // a stroke of lightning, and what it throws up
  leg.flash=std::max(leg.flash,.6f);part(p+V3{0,high,0},{0,0,0},.24f,high,high,{4.2f,3.8f,2.2f},{3.f,2.4f,.9f},20,.8f);
  for(int i=0;i<10;i++)part(p+V3{0,.1f,0},{frr(-2,2),frr(1,3),0},.4f,.05f,.01f,{2.8f,2.5f,1.2f},{1.6f,1.1f,.2f},0,1,-6,1);
}
static float legMid(){return rt.foe.y+tall(rt.foe)*.5f;}

// What the air is full of. amount: 0 nothing, 1 all of it
static void legWeather(float dt,float amount){
  static const float RATE[8]={95,62,26,24,30,60,16,18};
  const V3 c{rt.cx,0,rt.cz},L=legCol();const int way=legKindOf();
  leg.owed+=dt*RATE[way]*amount;
  for(;leg.owed>=1;leg.owed-=1){
    const V3 at=c+V3{frr(-7,7),0,frr(-4.5f,4)};
    switch(way){
      case WAY_ICE:part(at+V3{1.5f,frr(1.5f,5.5f),0},{frr(-1.9f,-.9f),frr(-1.6f,-.8f),frr(0,.4f)},frr(1.4f,2.6f),frr(.030f,.065f),.03f,{1.25f,1.4f,1.7f},{1.1f,1.25f,1.55f},0,.35f,0,0,.95f);break;
      case WAY_BOLT:part(at+V3{0,.1f,0},{frr(-.6f,.6f),frr(.5f,2.4f),0},frr(.2f,.5f),.045f,.01f,{2.6f,2.3f,.9f},{1.8f,1.3f,.3f},0,1,-2,1,1);break;
      case WAY_LAVA:part(at+V3{0,.05f,0},{frr(-.5f,.7f),frr(.7f,2.0f),frr(-.2f,.2f)},frr(1.2f,2.4f),frr(.035f,.075f),.012f,{2.6f,1.25f,.30f},{1.8f,.30f,.05f},0,.9f,0,.2f,1);break;
      case WAY_BLOOM:part(at+V3{1,frr(1.5f,4.5f),0},{frr(-1.1f,-.4f),frr(-.7f,-.35f),frr(-.1f,.3f)},frr(1.8f,3.f),frr(.05f,.08f),.05f,fr01()<.6f?V3{1.25f,.75f,.95f}:V3{.75f,1.2f,.5f},{.95f,.75f,.7f},6,0,0,0,1);break;
      case WAY_WATER:part(at+V3{.8f,frr(2.5f,5.5f),0},{-.8f,frr(-7,-5),0},.6f,.035f,.03f,{.75f,1.0f,1.45f},{.6f,.85f,1.3f},0,.3f,0,0,.8f);break;
      default:   // small stones that rise, among them sparks of its own light
        if(fr01()<.45f)part(at+V3{0,.02f,0},{0,frr(.35f,1.1f),0},frr(1.5f,2.6f),frr(.03f,.06f),.01f,L*1.5f,L,0,.9f,0,0,.9f);
        else part(at+V3{0,.02f,0},{0,frr(.35f,.95f),0},frr(1.6f,2.8f),frr(.05f,.13f),.05f,{.15f,.13f,.19f},{.11f,.09f,.15f},6,0,0,0,1);
    }
  }
  if(way==WAY_BOLT&&(leg.nextBolt-=dt*amount)<0){leg.nextBolt=frr(.5f,1.3f);legBolt(leg.rock+V3{(fr01()<.5f?-1:1)*frr(2.2f,4.8f),0,frr(-1.f,.3f)},2.5f);}
}
// The cry, the moment everything is thrown back
static void legCry(V3 p,float force){
  rt.shake=std::max(rt.shake,.55f*force);leg.flash=std::max(leg.flash,.8f);callGame(0x08071E3C,rt.foe.sp,(u32)0,110);
  const V3 c=legCol(),m=p+V3{0,legMid(),0};const int way=legKindOf();
  for(int i=0;i<3;i++){Wave w{{p.x,0,p.z},.3f,5.f+1.3f*i,.02f-.14f*i,.95f,c*.75f};w.thin=1;rt.waves.push_back(w);}
  for(int i=0;i<44;i++){
    const float a=fr01()*6.283f,v=frr(2.5f,6.f)*force;const V3 d{std::cos(a)*v,frr(-.2f,1.f),std::sin(a)*v*.7f};
    if(way==WAY_HANG||way>=WAY_ROCK)part({p.x,.1f,p.z},{d.x*.6f,frr(1,3.4f),d.z*.6f},.9f,frr(.05f,.14f),.05f,{.16f,.14f,.20f},{.11f,.09f,.15f},6,0,-5,1);
    else part(m,d,.75f,.08f,.02f,c*1.4f,c*.8f,0,.8f,-1,1.6f);
  }
  puff({p.x,0,p.z},14,3.2f*force);
}
static void legMove(float dt){   // what flies, flies on although the fight has not begun
  for(auto&w:rt.waves)w.age+=dt;rt.waves.erase(std::remove_if(rt.waves.begin(),rt.waves.end(),[](Wave&w){return w.age>w.life;}),rt.waves.end());
  for(auto&p:rt.parts){p.age+=dt;p.v.y+=p.g*dt;p.v=p.v*std::max(0.f,1-p.drag*dt);p.p=p.p+p.v*dt;if(p.p.y<.04f&&p.g<0){p.p.y=.04f;p.v=p.v*.3f;}}
  rt.parts.erase(std::remove_if(rt.parts.begin(),rt.parts.end(),[](Part&p){return p.age>=p.life;}),rt.parts.end());
  rt.shake=std::max(0.f,rt.shake-dt*1.1f);
}
static void legLook(V3 at){const V3 d=at-rt.hero;rt.hdir=std::fabs(d.x)>std::fabs(d.z)?(d.x>0?3:2):d.z>0?0:1;}

static void legStep(float dt){
  const float t=rt.cer;RtMon&f=rt.foe;const bool narrow=rtAspect<.85f;
  if(!leg.began){leg=LegendShow();leg.began=true;leg.rock=f.p;leg.light=f.p;legLook(f.p);}
  leg.flash=std::max(0.f,leg.flash-dt*4.5f);legMove(dt);
  auto go=[&](V3 a,float high,float d,float p,float sp){
    const float k=1-std::exp(-dt*sp);d*=narrow?1.12f:1;
    rt.cx+=(a.x-rt.cx)*k;rt.cz+=(a.z-rt.cz)*k;rt.cy+=(high-rt.cy)*k;rt.cd+=(d-rt.cd)*k;rt.pitch+=(p-rt.pitch)*k;
  };
  const V3 both=mixv(leg.rock,rt.hero,.35f);   // the hero may stand far off, on the shore
  const bool open=t>LEG_CRY+1;const float low=!open&&cover(rt.hero)?.60f:.34f;   // a wall right before him would hide everything from down here
  leg.dim=ease(t/.7f)-.24f*ease((t-LEG_CRY-.3f)/1.2f);if(legKindOf()==WAY_BOLT&&t<.8f)leg.dim*=std::sin(t*47)>-.2f?1:.15f;
  leg.power=ease((t-.45f)/1.f);legWeather(dt,ease((t-.25f)/.9f));
  f.y=1.0f*ease((t-.55f)/1.15f)+.06f*std::sin(t*2.6f)*ease((t-1)/.6f);
  if(t>1.10f&&t<LEG_CRY-.12f){   // it draws in its strength; for a moment before the cry everything is still
    rt.shake=std::max(rt.shake,.10f*(t-1.10f));f.sq=.16f*ease((t-1.10f)/.7f);
    for(leg.drawn+=dt*130;leg.drawn>=1;leg.drawn-=1){
      const float a=fr01()*6.283f,r=frr(2.2f,3.8f);const V3 o{std::cos(a)*r,frr(-.6f,1.4f),std::sin(a)*r*.6f},c=legCol();
      part(f.p+V3{0,legMid(),0}+o,o*(-1/.42f),.42f,.03f,.075f,c*.9f,c*1.7f,0,.9f);
    }
  }
  if(!cover(rt.hero)&&t>LEG_CRY&&t<LEG_CRY+.45f){heroBy({0,0,2.6f*dt},.24f,false);rt.hstep+=dt*9;}else rt.hstep=0;
  if(!leg.cried&&t>LEG_CRY){leg.cried=true;f.sq=0;legCry(f.p,1.15f);rtSE(155);ar.now=true;}
  if(t<LEG_CRY)go(leg.rock+V3{0,0,.4f},.72f+f.y*.62f,15.5f-1.6f*t,low,2.6f);
  else if(t<LEG_NAME-.35f)go(both+V3{0,0,.6f},.2f,22.f,.70f,3.8f);   // from far up: the whole place changes
  else go(both,1.42f,15.6f-.45f*(t-LEG_NAME),low+.02f,3.4f);
  leg.light=f.p+V3{0,legMid()+.2f,.9f};
  if(rt.walkIn){   // the companion stands beside him, not before him; there is room for it at the latest when the place has opened
    RtMon&m=rt.me;const float side=m.p.x<rt.hero.x?-1:1;for(float s:{side,-side}){const V3 q=rt.hero+V3{s*1.05f,0,.05f};if(blocked(q,.25f,true))continue;const V3 d=q-m.p;const float l=flat(q,m.p);m.p=l<.02f?q:m.p+d*std::min(1.f,dt*5);break;}
    m.from=m.p;const V3 d=dirTo(rt.hero,f.aim),to=rt.hero+d*1.35f;if(t>LEG_CRY+1.2f&&!blocked(to,.25f,true))m.aim=to;
  }
  if(t>=legLong()-dt){f.from=f.p;f.y0=f.y;f.t=0;f.hold=.30f;f.alpha=1;f.sq=0;f.px0=f.full;f.st=S_LEAP;rt.hstep=0;legLook(f.p);}
}
// Afterwards its light and its air stay for as long as it stands
static void legAfter(float dt){
  if(!leg.began)return;
  ar.now=true;const RtMon&f=rt.foe;const bool stays=f.hp>0&&rt.phase<=P_FIGHT;const float k=1-std::exp(-dt*(stays?1.5f:2.2f));
  if(leg.rage>=0)leg.rage+=dt;
  else if(rt.phase==P_FIGHT&&f.hp>0&&f.hp<f.maxhp*.5f&&f.alpha>.9f){leg.rage=0;leg.bursts=0;leg.power=1.3f;legCry(f.p,.8f);rtSE(155);}
  const bool wild=leg.rage>=0;
  leg.dim+=((stays?wild?.60f:.50f:0)-leg.dim)*k;leg.power+=((stays?wild?.75f:.55f:0)-leg.power)*k;
  leg.flash=std::max(0.f,leg.flash-dt*4.5f);leg.light=f.p+V3{0,legMid()+.2f,.9f};
  if(rt.phase!=P_CATCH&&rt.phase!=P_EVO)rt.cy+=(.6f-rt.cy)*(1-std::exp(-dt*3));   // those have a camera of their own (catch.h, evolve.h)
  if(stays)legWeather(dt,wild?.95f:.6f);
}

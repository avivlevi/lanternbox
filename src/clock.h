// The time of day. A whole day passes in 24 minutes of play (DAY_LASTS): morning 4, day 10, evening 4, night 6. The clock stands still while somebody talks, in fights and in the game's
// own screens. The light goes slowly from one time to the next, and the time decides who is out in the grass (newcomers.h).
enum TimeOfDay{TOD_DAY,TOD_EVENING,TOD_NIGHT,TOD_CLOCK,TOD_MORNING};   // the first three are as old as the menu of the app
static const float DAY_LASTS=24;     // real minutes for a whole day: the one number for the pace
static const float DAY_MINUTES=60;   // the clock itself always counts to 60; all times below are on it
static float clockMin=2;             // 0..60, a new game begins in the morning
static int clockMode=TOD_DAY;        // what the menu says; TOD_CLOCK: time passes

struct Light{V3 sun,sunCol,sky,gnd;float glow,saturation;V3 rays;float night=0;};   // rays: colour of the light that hangs in the air; night: how much of the night is in it
static const Light LIGHTS[4]={                                    // morning, day, evening, night
  {{ .95f,.50f,.45f},{1.45f,.98f,.95f},{.33f,.40f,.64f},{.17f,.16f,.20f},.12f,1.10f,{1.f,.74f,.52f}},
  {{-.95f,.70f,.42f},{2.05f,1.36f,.62f},{.13f,.24f,.50f},{.119f,.126f,.112f},0,1.15f,{.98f,.96f,.30f}},
  {{-1.f,.40f,.42f},{2.05f,.72f,.26f},{.24f,.19f,.40f},{.19f,.11f,.13f},.50f,1.15f,{1.f,.55f,.28f}},
  {{ .50f,.95f,.55f},{.16f,.30f,.80f},{.065f,.115f,.33f},{.03f,.05f,.13f},.75f,.95f,{0,0,0},1}};
// From minute .. on it becomes this time; the change is over at the second number
struct Change{float from,to;int before,after;};
static const Change CHANGES[4]={{8,12,0,1},{33,37,1,2},{43,47,2,3},{57,61,3,0}};

static const float SOFT_SKY=.50f,SOFT_GROUND=.25f;   // how much of the sun's light the sky and the ground give while it is soft

static void clockSet(float minute){clockMin=minute-DAY_MINUTES*std::floor(minute/DAY_MINUTES);}
static float clockPace=1;void engineTestDay(float p){clockPace=p;}   // for films and checks: a day that goes by faster
static void clockTick(bool runs){if(runs)clockSet(clockMin+clockPace*DAY_MINUTES/DAY_LASTS/3600);}

// Which two times are mixed, and how far the change is (0..1). A fixed time from the menu is that time alone.
static void clockMix(int mode,int& a,int& b,float& f){
  static const int fixed[5]={1,2,3,-1,0};
  if(mode!=TOD_CLOCK){a=b=fixed[mode];f=0;return;}
  for(const Change& c:CHANGES)for(float m:{clockMin,clockMin+DAY_MINUTES})if(m>=c.from&&m<c.to){a=c.before;b=c.after;f=ease((m-c.from)/(c.to-c.from));return;}
  a=b=clockMin<8?0:clockMin<33?1:clockMin<43?2:3;f=0;
  if(clockMin<1)a=b=0;
}
// Morning 0, day 1, evening 2, night 3
static int clockPart(){int a,b;float f;clockMix(clockMode,a,b,f);return f<.5f?a:b;}
static Light clockLight(int mode,bool wood){
  int a,b;float f;clockMix(mode,a,b,f);
  Light x=LIGHTS[a],y=LIGHTS[b];
  if(wood)for(Light* l:{&x,&y})if(l->night>0){l->sunCol=l->sunCol*1.9f;l->sky=l->sky*1.75f;l->gnd=l->gnd*1.8f;}   // under trees the moon alone leaves the hero in the dark
  x.sun=norm(x.sun);y.sun=norm(y.sun);
  if(a==b)return x;
  Light o;o.rays=mixv(x.rays,y.rays,f);o.night=x.night+(y.night-x.night)*f;o.sky=mixv(x.sky,y.sky,f);o.gnd=mixv(x.gnd,y.gnd,f);
  o.glow=x.glow+(y.glow-x.glow)*f;o.saturation=x.saturation+(y.saturation-x.saturation)*f;
  o.sunCol=mixv(x.sunCol,y.sunCol,f);
  // Shadows never walk across. (Until build 39 the sun moved in steps, and twice a second all shadows and rays jumped a little.) It goes soft like behind a cloud,
  // and is strong again at its next place. What it loses comes from the whole sky, so the picture does not grow dark in between.
  const float strong=std::fabs(2*f-1),gone=1-strong,share=a==3||b==3?.4f:1.f;   // beside the night less is given: it should get dark
  o.sun=f<.5f?x.sun:y.sun;o.sky=o.sky+o.sunCol*(SOFT_SKY*share*gone);o.gnd=o.gnd+o.sunCol*(SOFT_GROUND*share*gone);
  o.sunCol=o.sunCol*strong;o.rays=o.rays*strong;
  return o;
}
// How much of the day (morning and day) or of the night (evening and night) is left, 1..0
static float clockLeft(){const float dawn=59,dusk=35;const float m=clockMin>=dawn?clockMin-DAY_MINUTES:clockMin;return m<dusk?(dusk-m)/(dusk-dawn+DAY_MINUTES):(dawn-m)/(dawn-dusk);}
void engineClockSet(float minute){clockSet(minute);}
float engineClock(){return clockMin;}
int engineClockPart(){return clockPart();}

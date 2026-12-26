// Signs of the modern look, drawn as paths in a box from -1 to 1 (y down). Included by realtime.h.
// Language: M x y, L x y, C x y x y x y, O x y r (circle), Z.
enum{SG_NORMAL,SG_FIGHT,SG_FLY,SG_POISON,SG_GROUND,SG_ROCK,SG_BUG,SG_GHOST,SG_STEEL,SG_UNKNOWN,SG_FIRE,SG_WATER,SG_GRASS,SG_SPARK,SG_PSY,SG_ICE,SG_DRAGON,SG_DARK,SG_DODGE,SG_BACK,SG_HEART,SG_NEXT,SG_CLAW,SG_BAG,SG_BALL,SG_COIN,SG_UP,SG_DOWN,SG_LEFT,SG_RIGHT,SG_PAD,SG_HOME,SG_PICTURE,SG_FILES,SG_CLOSE,SG_N};
static const char* SIGNS[SG_N]={
 "O 0 0 .92 O 0 0 .52",
 "M -.78 -.1 C -.85 -.6 -.45 -.72 -.38 -.5 C -.3 -.95 .12 -.9 .12 -.6 C .3 -.9 .62 -.75 .58 -.42 C .95 -.42 .9 .1 .72 .35 C .6 .8 .2 .95 -.15 .9 C -.6 .85 -.75 .4 -.78 -.1 Z",
 "M -.95 .35 C -.6 -.6 .3 -.95 .95 -.8 C .75 -.55 .6 -.5 .45 -.45 C .65 -.42 .75 -.4 .8 -.35 C .6 -.1 .4 -.05 .2 -.02 C .35 .02 .42 .05 .5 .1 C .2 .4 -.1 .35 -.35 .3 C -.6 .4 -.75 .65 -.8 .9 C -.95 .75 -1 .55 -.95 .35 Z",
 "M 0 -.95 C .3 -.4 .75 -.05 .75 .32 C .75 .72 .4 .95 0 .95 C -.4 .95 -.75 .72 -.75 .32 C -.75 -.05 -.3 -.4 0 -.95 Z O -.25 .3 .16 O .28 .42 .12",
 "M -.95 .8 L -.35 -.55 L -.05 -.05 L .2 -.45 L .95 .8 Z",
 "M -.4 -.8 L .35 -.85 L .9 -.2 L .75 .6 L .1 .9 L -.7 .65 L -.95 -.05 Z",
 "M -.12 -.45 L -.45 -.9 L -.3 -.98 L 0 -.6 L .3 -.98 L .45 -.9 L .12 -.45 C .6 -.4 .8 .1 .7 .5 C .6 .85 .3 .95 .06 .95 L .06 -.2 L -.06 -.2 L -.06 .95 C -.3 .95 -.6 .85 -.7 .5 C -.8 .1 -.6 -.4 -.12 -.45 Z",
 "M -.75 .9 L -.75 -.15 C -.75 -.7 -.4 -.95 0 -.95 C .4 -.95 .75 -.7 .75 -.15 L .75 .9 L .38 .62 L 0 .9 L -.38 .62 Z O -.28 -.2 .15 O .28 -.2 .15",
 "M -.75 .85 C -.95 .1 -.5 -.75 .85 -.95 C .35 -.35 .3 .2 .35 .5 C .1 .95 -.45 1 -.75 .85 Z",
 "O 0 0 .5",
 "M .05 -1 C .15 -.55 .8 -.25 .72 .35 C .66 .8 .3 1 0 1 C -.4 1 -.75 .75 -.72 .3 C -.7 -.05 -.45 -.15 -.42 -.5 C -.2 -.35 -.12 -.2 -.1 -.05 C .1 -.3 .15 -.65 .05 -1 Z M .03 .1 C .1 .35 .35 .42 .32 .66 C .3 .82 .15 .88 0 .88 C -.18 .88 -.32 .78 -.3 .6 C -.28 .4 -.02 .35 .03 .1 Z",
 "M 0 -.98 C .35 -.35 .72 .0 .72 .38 C .72 .75 .4 .98 0 .98 C -.4 .98 -.72 .75 -.72 .38 C -.72 0 -.35 -.35 0 -.98 Z M -.42 .38 C -.42 .62 -.22 .76 -.02 .76 C -.2 .66 -.28 .52 -.26 .34 Z",
 "M -.85 .9 C -1 -.2 -.3 -.95 .95 -.9 C 1 .3 .3 .85 -.45 .62 L -.62 .95 Z M -.4 .42 C -.15 -.05 .15 -.3 .5 -.5 C .1 -.42 -.3 -.1 -.5 .35 Z",
 "M .25 -1 L -.7 .15 L -.08 .15 L -.3 1 L .7 -.25 L .08 -.25 Z",
 "M -.95 0 C -.5 -.7 .5 -.7 .95 0 C .5 .7 -.5 .7 -.95 0 Z O 0 0 .32",
 "M -.11 -.95 L .11 -.95 L .11 -.19 L .77 -.57 L .88 -.38 L .22 0 L .88 .38 L .77 .57 L .11 .19 L .11 .95 L -.11 .95 L -.11 .19 L -.77 .57 L -.88 .38 L -.22 0 L -.88 -.38 L -.77 -.57 L -.11 -.19 Z",
 "M -.9 -.5 C -.3 -.95 .3 -.85 .55 -.45 L .98 -.3 L .7 0 L .3 .02 C .5 .3 .4 .75 -.15 .95 C -.05 .6 -.15 .4 -.4 .3 C -.2 .1 -.25 -.1 -.45 -.2 L -.98 .1 Z",
 "M .3 -.92 C -.35 -1 -.92 -.55 -.92 .02 C -.92 .6 -.35 1 .3 .92 C -.1 .7 -.3 .4 -.3 0 C -.3 -.4 -.1 -.7 .3 -.92 Z",
 "M -.55 -.72 L .11 0 L -.55 .72 L -.57 .28 L -.35 0 L -.57 -.28 Z M .15 -.72 L .81 0 L .15 .72 L .13 .28 L .35 0 L .13 -.28 Z",
 "M -.9 -.15 L -.2 -.85 L -.2 -.42 C .6 -.45 .95 .1 .8 .8 C .55 .3 .25 .12 -.2 .12 L -.2 .55 Z",
 "M 0 .9 C -1.3 0 -.95 -.95 -.4 -.85 C -.1 -.8 0 -.5 0 -.4 C 0 -.5 .1 -.8 .4 -.85 C .95 -.95 1.3 0 0 .9 Z",
 "M -.8 -.4 L 0 .5 L .8 -.4 L .8 -.05 L 0 .85 L -.8 -.05 Z",
 "M -.18 -.82 C -.32 .1 -.55 .5 -.9 .82 C -.68 0 -.62 -.35 -.47 -.6 Z M .34 -1 C .2 .1 -.05 .65 -.38 1 C -.16 0 -.1 -.45 .05 -.72 Z M .86 -.82 C .72 .1 .49 .5 .14 .82 C .36 0 .42 -.35 .57 -.6 Z",
 "M -.7 -.15 C -.7 -.5 -.5 -.55 -.38 -.55 C -.38 -1.05 .38 -1.05 .38 -.55 C .5 -.55 .7 -.5 .7 -.15 L .7 .7 C .7 .85 .6 .92 .5 .92 L -.5 .92 C -.6 .92 -.7 .85 -.7 .7 Z M -.4 .15 L -.4 .5 L .4 .5 L .4 .15 Z",
 "O 0 0 .95 M -.92 -.08 L -.32 -.08 L -.32 .08 L -.92 .08 Z M .32 -.08 L .92 -.08 L .92 .08 L .32 .08 Z O 0 0 .24",
 "O 0 0 .95 O 0 0 .68",
 "M 0 -1 L 0.78 0.8 L 0 0.38 L -0.78 0.8 Z",
 "M 0 1 L -0.78 -0.8 L 0 -0.38 L 0.78 -0.8 Z",
 "M -1 0 L 0.8 -0.78 L 0.38 0 L 0.8 0.78 Z",
 "M 1 0 L -0.8 0.78 L -0.38 0 L -0.8 -0.78 Z",
 "M -.55 -.5 C -.3 -.58 .3 -.58 .55 -.5 C .9 -.4 1 .3 .95 .6 C .9 .85 .6 .8 .45 .5 L .3 .25 L -.3 .25 L -.45 .5 C -.6 .8 -.9 .85 -.95 .6 C -1 .3 -.9 -.4 -.55 -.5 Z O -.45 -.12 .17 O .45 -.12 .17",
 "M 0 -.9 L .95 -.05 L .7 -.05 L .7 .85 L .22 .85 L .22 .3 L -.22 .3 L -.22 .85 L -.7 .85 L -.7 -.05 L -.95 -.05 Z",
 "M -.95 -.72 L .95 -.72 L .95 .72 L -.95 .72 Z M -.76 -.53 L -.76 .53 L .76 .53 L .76 -.53 Z M -.65 .42 L -.2 -.2 L .08 .15 L .3 -.08 L .65 .42 Z O .38 -.28 .13",
 "M -.95 -.65 L -.3 -.65 L -.1 -.42 L .95 -.42 L .95 .7 L -.95 .7 Z",
 "M -.7 -.9 L 0 -.2 L .7 -.9 L .9 -.7 L .2 0 L .9 .7 L .7 .9 L 0 .2 L -.7 .9 L -.9 .7 L -.2 0 L -.9 -.7 Z"};
#if defined(__APPLE__) && !defined(LB_PLAIN)
static CGPathRef signPath(int id,float px){const char*s=SIGNS[id];CGMutablePathRef p=CGPathCreateMutable();const double k=px*.5;auto X=[&](double v){return (v+1)*k;};auto Y=[&](double v){return (1-v)*k;};double v[6];int nc=0;auto num=[&](int n){for(int i=0;i<n;i++){char*e;v[i]=strtod(s,&e);s=e;}};
  while(*s){char c=*s++;if(c=='M'){num(2);CGPathMoveToPoint(p,nullptr,X(v[0]),Y(v[1]));}else if(c=='L'){num(2);CGPathAddLineToPoint(p,nullptr,X(v[0]),Y(v[1]));}else if(c=='C'){num(6);CGPathAddCurveToPoint(p,nullptr,X(v[0]),Y(v[1]),X(v[2]),Y(v[3]),X(v[4]),Y(v[5]));}
    else if(c=='O'){num(3);CGPathMoveToPoint(p,nullptr,X(v[0]+v[2]),Y(v[1]));CGPathAddArc(p,nullptr,X(v[0]),Y(v[1]),v[2]*k,0,2*M_PI,0);nc++;}else if(c=='Z')CGPathCloseSubpath(p);}return p;}
#else
static void signOutline(int id, float px, Outline& p) {
  const char* s = SIGNS[id];
  const double k = px * .5;
  float v[6];
  auto num = [&](int n) { for (int i = 0; i < n; i++) { char* e; const double q = strtod(s, &e); s = e; v[i] = (float)(i & 1 ? (1 - q) * k : (q + 1) * k); } };
  while (*s) {
    const char c = *s++;
    if (c == 'M') { num(2); p.move(v[0], v[1]); }
    else if (c == 'L') { num(2); p.line(v[0], v[1]); }
    else if (c == 'C') { num(6); p.curve(v[0], v[1], v[2], v[3], v[4], v[5]); }
    else if (c == 'O') { num(3); p.circle(v[0], v[1], v[2] - (float)k); }
    else if (c == 'Z') p.shut();
  }
}
#endif

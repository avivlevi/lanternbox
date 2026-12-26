// What is drawn over the picture while a creature of which there is only one appears (legend.h). Included by fightui.h.
static std::string legKind(){return letterCase(gtext(dexRow(rt.foe.sp),12))+" Pok\u00e9mon";}   // "Freeze Pokemon", as in the game's own lists
// black above and below, as in the cinema; below there is room for the name
static float legFoot(float w,float h){return h>w*1.18f?h*.17f:h*.185f;}
static void legBars(float w,float h,float a,float name){const float b=h*.055f*a,c=(b+(legFoot(w,h)-b)*name)*a;if(a>0){ui.rect(0,0,w,b,{0,0,0},1,0,.0001f,1);ui.rect(0,h-c,w,h,{0,0,0},1,0,.0001f,1);}}
// the name in wide letters low in the picture, a line that opens from the middle
static void legName(float w,float h,float t,float out){
  if(t<=0||out>=1)return;const bool tall=h>w*1.18f;const float s=tall?w/466:std::min(w/951,h/669),a=1-out,foot=legFoot(w,h),z=foot*(tall?.42f:.56f),y=h-foot*.42f;const V3 L=cerLight(rt.foe.t1);const std::string n=letterCase(rt.foe.name);
  float x=0,all=0;const float gap=z*(.10f+.10f*(1-cerOut(t/.55f)));for(char c:n)all+=ui.width(std::string(1,c),z,FBOLD)+gap;all-=gap;x=w*.5f-all/2;int i=0;
  for(char c:n){const std::string one(1,c);const float k=cerOut((t-.04f*i++)/.40f);ui.text(one,x,y+(1-k)*z*.25f,z,MD_WHITE,a*k,0,0,FBOLD);x+=ui.width(one,z,FBOLD)+gap;}
  const float l=w*.5f*cerOut((t-.10f)/.7f);ui.rect(w*.5f-l,h-foot,w*.5f+l,h-foot+3*s,L,a,0,.0001f,1);
  const float b=cerOut((t-.45f)/.4f)*a;ui.text(legKind()+"   Lv. "+std::to_string(rt.foe.lv),w*.5f,h-foot*.16f,(tall?19:22)*s,L,b,1,0,FBOLD);
}
static void legOver(float w,float h){
  const float t=rt.cer,out=ease((t-legLong()+.15f)/.35f),white=1-cl01((t-LEG_CRY)/.22f);
  if(t>LEG_CRY&&white>0)ui.rect(0,0,w,h,MD_WHITE,.5f*white,0,.0001f,1);   // the stroke of its cry
  if(out>=1)return;legBars(w,h,ease(t/.5f)*(1-out),ease((t-LEG_NAME+.35f)/.4f));legName(w,h,t-LEG_NAME,out);
}
// its name and its life across the top, for the whole fight
// plX, plY: where our own creature's plate stands (272 x 58, and 28 more when the hero is hurt). Where the bar would stand behind it, it goes beside it or, on a narrow screen, below
static bool legBarOn(){return legOn()&&!(rt.phase>P_FIGHT&&rt.phase!=P_NEXT);}
static bool legBarLow=false;   // the bar stands below the plate: messages make room for it
static void legBar(float w,float h,float vis,float plX,float plY){
  legBarLow=false;
  if(!legBarOn())return;const float a=vis*ease((rt.phase==P_INTRO?rt.t-.5f:9)/.4f);if(a<=0)return;const bool tall=h>w*1.18f;const float s=tall?w/466:std::min(w/951,h/669);const V3 L=cerLight(rt.foe.t1);
  const float W=(tall?w-56*s:w*.36f);float x=(w-W)/2,y=(tall?h*.135f:46*s);
  const float under=plY+58+(rt.hhp<99.5f?28:0);legBarLow=x<plX+278&&y-34*s<under;if(legBarLow){if(plX+290+W<w-16){x=plX+290;legBarLow=false;}/* there is room beside it */else y=under+40*s;}ui.glow(x+W/2,y,W*.62f,46*s,{0,0,0},.55f*a);
  ui.sign(rt.foe.t1,x+13*s,y-15*s,11*s,L,a);ui.text(letterCase(rt.foe.name),x+31*s,y-7*s,24*s,MD_WHITE,a,0,0,FBOLD);ui.text("Lv. "+std::to_string(rt.foe.lv),x+W-4*s,y-7*s,17*s,L,a,2,0,FBOLD);
  const float f=rt.foe.hp/std::max(1,rt.foe.maxhp);slabBar(x,y,W,13*s,f,rt.foe.shown/std::max(1,rt.foe.maxhp),lifeCol(f),a);
}

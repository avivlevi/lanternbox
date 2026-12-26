// New models for the houses, included inside struct Area (world.h). Everything here is built from planks, tiles, panes and stones of our own; the drawing of the game only says
// where a house stands, how wide it is, which colours it has and where its door and its windows are. So the rules work on every house by themselves.
struct Pane{float x0,x1,y0,y1;};
struct Home{int x,w,a,b,style;float c0,eave,door,top;bool glassDoor;V3 roof,wall,base,doorCol;std::vector<Pane> win;std::vector<std::array<int,3>> text;};   // style 0: a home with a tiled roof, 1: a public house (health centre, shop, arena), 2: a flat roof
std::vector<Home> homes;std::map<int,int> homeOf;
static V3 dyed(u32 c){return {(c>>16&255)/255.f,(c>>8&255)/255.f,(c&255)/255.f};}
static bool darkDot(u32 c){return std::max({c>>16,c>>8&255,c&255})<0x78;}
static bool paneDot(u32 c){const int r=c>>16,g=c>>8&255,b=c&255;return b>148&&b-r>40&&g>r+10;}
static bool redDot(u32 c){const int r=c>>16,g=c>>8&255,b=c&255;return r>130&&r-g>60&&r-b>45;}
// dot(i,r): the colour i dots from the left end, r rows above the foot
template<class DOT,class CUT> void planHomes(int x0,int b,int a,int cols,float c0,const CUT&cutAt,int top,const DOT&dot){
  const int n=cols*16,rows=(b-a+1)*16;
if(looks(L_DECOR)&&cols==3&&rows==16&&c0>2&&c0<9){int g=0;for(int r=4;r<38;r++)for(int i=2;i<n-2;i++)g+=paneDot(dot(i,r));if(g*100>(n-4)*34*25){Home h{};h.x=x0;h.w=cols;h.a=a;h.b=b;h.style=9;for(int c=0;c<cols;c++)homeOf[b*W+x0+c]=(int)homes.size();homes.push_back(h);return;}}   // a round basin with water
  if(rows<48||rows-top<40||c0>12)return;std::vector<int> from{0};
  for(int i=32;i<=n-32;i+=16){int d=0,all=0;for(int r=4;r<27;r++){all++;d+=darkDot(dot(i-1,r))||darkDot(dot(i,r));}int d2=0,a2=0;for(int r=36;r<rows-top-3;r++){a2++;d2+=darkDot(dot(i-1,r))||darkDot(dot(i,r));}if((d*100>all*82&&d2*100>=a2*70)||(c0<7&&cutAt(i,i)))from.push_back(i);}/* a post beside a door goes no higher than the wall */
  from.push_back(n);
  for(size_t q=0;q+1<from.size();q++)if(from[q+1]-from[q]>9*16){std::vector<int> more;for(int i=from[q]+48;i<=from[q+1]-48;i+=16){int d=0;for(int r=4;r<27;r++)d+=darkDot(dot(i-1,r))||darkDot(dot(i,r));if(d>=19)more.push_back(i);}from.insert(from.begin()+q+1,more.begin(),more.end());q+=more.size();}
  for(size_t q=0;q+1<from.size();q++){const int i0=from[q],i1=from[q+1],w=(i1-i0)/16;if(w<3||w>9)continue;int red_=0;for(int r=(int)c0+3;r<(int)c0+20;r++)for(int i=i0;i<i0+(i1-i0)*2/5;i++)red_+=redDot(dot(i,r));const bool letters=red_>12&&red_<90,cut=(cutAt(i0,i0)&&cutAt(i1,i1))||(letters&&cutAt(i0,i1));Home h;h.x=x0+i0/16;h.w=w;h.a=a;h.b=b;h.c0=c0;h.top=(float)top;h.door=-1;h.glassDoor=false;
    for(int c=0;c<w;c++)for(int y=b;y>b-2;y--){const int t=attr(grid[y*W+h.x+c]&0x3ff)&0x1ff;if(t==0x69||t==0x60||t==0x62||t==0x63){h.door=c+.5f;}}
    // the glass of the front
    auto even=[&](int i,int r){int run=1;for(int s:{-1,1})for(int e=1;e<22;e++){const int j=i+s*e;if(j<i0||j>=i1||!paneDot(dot(j,r)))break;run++;}return run>22;};
    const int R0=(int)c0;int high=0;for(int r=R0+4;r<rows-top-14;r++){int g=0;for(int i=i0+2;i<i1-2;i++)g+=paneDot(dot(i,r))&&!even(i,r);if(g>=6&&(r-high<22||!high))high=r;}
    int eave=0;for(int r=R0+17;r<rows-top-8&&!eave;r++){int d=0;for(int i=i0+2;i<i1-2;i++)d+=darkDot(dot(i,r));if(d*100>(i1-i0-4)*84)eave=r;}/* a dark line from end to end */if(!eave)for(int r=std::max(R0+18,high+1);r<rows-top-6;r++){int d=0;for(int i=i0+2;i<i1-2;i++)d+=darkDot(dot(i,r))||darkDot(dot(i,r+1));if(d*100>(i1-i0-4)*72){eave=r;break;}}
    if(!eave&&high)for(int r=high+2;r<rows-top-8&&!eave;r++){int d=0;for(int i=i0+2;i<i1-2;i++){const u32 c=dot(i,r),e=dot(i,r+3);int q=0;for(int z=0;z<24;z+=8)q+=std::abs((int)(c>>z&255)-(int)(e>>z&255));d+=q>70;}if(d*100>(i1-i0-4)*78)eave=r+1;}/* no line: where the colours change from end to end */
    if(cut)eave=R0+28;if(!eave){if(getenv("HD_TOPS"))printf("home %d %d wide %d: no eave, glass up to %d\n",h.x-EXT,b-EXT,w,high);continue;}
    h.eave=eave-c0;
    auto most=[&](int r0,int r1,int l,int e,auto ok){std::map<u32,int> f;for(int r=r0;r<r1;r++)for(int i=l;i<e;i++){const u32 c=dot(i,r);if(!darkDot(c)&&ok(c))f[c]++;}u32 c=0xffffff;int m=0;for(auto&z:f)if(z.second>m)m=z.second,c=z.first;return dyed(c);};
    auto any=[](u32){return true;};auto solid=[](u32 c){return !paneDot(c);};
    h.roof=most(eave+4,rows-top-4,i0+3,i1-3,any);{const float m=(h.roof.x+h.roof.y+h.roof.z)/3;V3 q{m+(h.roof.x-m)*1.35f,m+(h.roof.y-m)*1.35f,m+(h.roof.z-m)*1.35f};auto in=[](float v){return std::min(.97f,std::max(.04f,v*.94f));};if(m<.86f)h.roof={in(q.x),in(q.y),in(q.z)};}h.wall=most(R0+7,eave-3,i0+3,i1-3,solid);h.base=most(R0+1,R0+5,i0+3,i1-3,solid);h.doorCol={.45f,.32f,.25f};
    int seams=0,flat=0;for(int r=eave+6;r<rows-top-8;r++){int d=0;for(int i=i0+4;i<i1-4;i++)d+=darkDot(dot(i,r));flat+=d>6;}(void)seams;
    const float warm=h.roof.x-h.roof.z,sat=std::max({h.roof.x,h.roof.y,h.roof.z})-std::min({h.roof.x,h.roof.y,h.roof.z});const bool olive=h.roof.y>=h.roof.x&&warm>.05f&&sat<.36f;
    h.style=cut?1:(sat<.14f||olive)?2:0;
    if(h.door>=0){const int l=i0+(int)(h.door*16)-5;h.doorCol=most(R0+3,R0+13,l,l+10,any);h.glassDoor=h.doorCol.z-h.doorCol.x>.12f;}
    // windows: patches of glass, joined over the bars between their panes
    std::vector<u8> seen(n*(eave+1),0);for(int r=R0+4;r<eave-1;r++)for(int i=i0;i<i1;i++){if(seen[r*n+i]||!paneDot(dot(i,r)))continue;int l=i,e=i,lo=r,hi=r,count=0;std::vector<std::pair<int,int>> todo{{i,r}};seen[r*n+i]=1;
      while(!todo.empty()){auto p=todo.back();todo.pop_back();count++;l=std::min(l,p.first);e=std::max(e,p.first);lo=std::min(lo,p.second);hi=std::max(hi,p.second);for(int s=-3;s<=3;s++)for(int v=-1;v<=1;v++){const int X=p.first+s,Y=p.second+v;if(X<i0||X>=i1||Y<R0+4||Y>=eave-1||seen[Y*n+X]||!paneDot(dot(X,Y)))continue;seen[Y*n+X]=1;todo.push_back({X,Y});}}
      if(count<16||e-l<4||hi-lo<3)continue;const float mid=(l+e+1)/2.f/16-i0/16.f;if(h.door>=0&&std::fabs(mid-h.door)<.55f&&lo<R0+12)continue;h.win.push_back({(l-i0)/16.f,(e+1-i0)/16.f,(lo-R0)/16.f,(hi+1-R0)/16.f});}
    if(h.win.empty()&&h.door<0)continue;if(h.b-h.a>8)continue;
    if(cut)for(int r=R0+3;r<R0+20;r++)for(int i=i0;i<i0+(i1-i0)*2/5;i++)if(redDot(dot(i,r)))h.text.push_back({i-i0,r-R0,0});
    if(h.text.size()>90)h.text.clear();
    if(getenv("HD_TOPS"))printf("home %d %d wide %d high %d style %d eave %d door %.1f windows %d letters %d\n",h.x-EXT,b-EXT,w,b-a+1,h.style,eave,h.door,(int)h.win.size(),(int)h.text.size());
    {int open=0;for(int c=0;c<w;c++)open+=!(grid[b*W+h.x+c]>>10&3);if(open>1&&b>h.a+1&&h.c0<4){h.c0+=16;h.eave-=16;h.door=-1;if(getenv("HD_TOPS"))printf("gate at %d,%d\n",h.x-EXT,b-EXT);}}   // a gate with an entrance one can walk about in: its front stands behind that
    for(int c=0;c<w;c++)homeOf[b*W+h.x+c]=(int)homes.size();homes.push_back(h);}
}
static V3 times(V3 c,float k){return {std::min(c.x*k,1.f),std::min(c.y*k,1.f),std::min(c.z*k,1.f)};}
static V3 blend(V3 a,V3 b,float t){return a*(1-t)+b*t;}
static void face(Mesh&o,V3 a,V3 b,V3 c,V3 d,V3 col,float kind=1){size_t f=o.size();quad(o,a,b,c,d,{0,0,1,1},kind);for(;f<o.size();f++){o[f].c[0]=col.x;o[f].c[1]=col.y;o[f].c[2]=col.z;}}
// a beam with its upper front edge taken off, so that it catches the light
static void beam_(Mesh&o,V3 lo,V3 hi,V3 col,float e=.02f){face(o,{lo.x,lo.y,hi.z},{hi.x,lo.y,hi.z},{hi.x,hi.y-e,hi.z},{lo.x,hi.y-e,hi.z},col);face(o,{lo.x,hi.y-e,hi.z},{hi.x,hi.y-e,hi.z},{hi.x,hi.y,hi.z-e},{lo.x,hi.y,hi.z-e},times(col,1.12f));
  face(o,{lo.x,hi.y,hi.z-e},{hi.x,hi.y,hi.z-e},{hi.x,hi.y,lo.z},{lo.x,hi.y,lo.z},times(col,1.05f));face(o,{lo.x,lo.y,lo.z},{lo.x,lo.y,hi.z},{lo.x,hi.y,hi.z},{lo.x,hi.y,lo.z},col);face(o,{hi.x,lo.y,hi.z},{hi.x,lo.y,lo.z},{hi.x,hi.y,lo.z},{hi.x,hi.y,hi.z},col);
  face(o,{lo.x,lo.y,lo.z},{hi.x,lo.y,lo.z},{hi.x,lo.y,hi.z},{lo.x,lo.y,hi.z},times(col,.6f));}
// a pane that lies back in the wall, with frame, bars and sill
static void window_(Mesh&o,float x0,float x1,float y0,float y1,float z,V3 frame,V3 wall,int bars){const float in=.10f,f=.05f;const V3 deep=times(wall,.62f);face(o,{x0,y0,z-in},{x1,y0,z-in},{x1,y1,z-in},{x0,y1,z-in},{x0*.37f-std::floor(x0*.37f),.9f,.5f},15);
  face(o,{x0,y1,z-in},{x1,y1,z-in},{x1,y1,z},{x0,y1,z},times(deep,.7f));face(o,{x0,y0,z},{x0,y0,z-in},{x0,y1,z-in},{x0,y1,z},deep);face(o,{x1,y0,z-in},{x1,y0,z},{x1,y1,z},{x1,y1,z-in},deep);
  beam_(o,{x0-f,y1,z-.02f},{x1+f,y1+f+.01f,z+.045f},frame);beam_(o,{x0-f,y0-.01f,z-.02f},{x0,y1,z+.035f},frame);beam_(o,{x1,y0-.01f,z-.02f},{x1+f,y1,z+.035f},frame);beam_(o,{x0-f-.03f,y0-f-.02f,z-.02f},{x1+f+.03f,y0,z+.10f},times(frame,1.04f));
  for(int i=1;i<=bars;i++){const float x=x0+(x1-x0)*i/(bars+1);beam_(o,{x-.018f,y0,z-in},{x+.018f,y1,z-in+.045f},frame,.01f);}const float m=y0+(y1-y0)*.56f;if(y1-y0>.36f)beam_(o,{x0,m-.014f,z-in},{x1,m+.014f,z-in+.035f},frame,.01f);}
// planks one above the other, each leaning out a little; the holes stay free
static void planks(Mesh&o,float x0,float x1,float h,float z,V3 col,const std::vector<Pane>&holes,float step,int seed){std::vector<float> ys;const int n=std::max(1,(int)std::lround(h/step));for(int i=0;i<=n;i++)ys.push_back(h*i/n);for(auto&p:holes)for(float y:{p.y0,p.y1})if(y>0&&y<h)ys.push_back(y);std::sort(ys.begin(),ys.end());
  for(size_t i=0;i+1<ys.size();i++){const float a=ys[i],b=ys[i+1];if(b-a<.004f)continue;const int k=std::min(n-1,(int)((a+b)/2/h*n));const float s=h/n,ya=a/s-k,yb=b/s-k,za=z+.028f*(1-ya),zb=z+.028f*(1-yb);const V3 c=times(col,.95f+.09f*rnd(k,seed,71));std::vector<std::pair<float,float>> cut;for(auto&p:holes)if(p.y0<b-.002f&&p.y1>a+.002f)cut.push_back({p.x0,p.x1});std::sort(cut.begin(),cut.end());float x=x0;cut.push_back({x1,x1});
    for(auto&q:cut){if(q.first>x+.002f){face(o,{x,a,za},{q.first,a,za},{q.first,b,zb},{x,b,zb},c);if(ya<.02f&&k)face(o,{x,a-.001f,z},{q.first,a-.001f,z},{q.first,a,za},{x,a,za},times(col,.55f));}x=std::max(x,q.second);}}}
// The door of a house. It is no part of the scenery but drawn anew in every picture, because it opens (doorsDraw). open: 0 shut, 1 wide open.
// A wooden door turns inwards on its left side; the glass doors of a public house slide apart.
void doorLeaf(Mesh& o, const Home& h, float open) const {
  if (h.door < 0 || h.style == 9) return;
  const bool wide = h.style == 1, glass = wide || h.glassDoor;
  const float dx = h.x - EXT + h.door, dw = wide ? .62f : .36f, dh = 1.10f, z = h.b - EXT + 1.f - h.c0 / 16 - .13f;
  if (glass) {
    const V3 frame = wide ? V3{.80f, .84f, .90f} : V3{.97f, .95f, .90f};
    const float s = open * (dw - .06f), zs = z - .02f * std::min(1.f, open * 8);   // slid aside it lies behind the wall
    for (int side : {-1, 1}) {
      const float a = side < 0 ? dx - dw - s : dx + s, b = a + dw, post = side < 0 ? b - .03f : a;
      face(o, {a, 0, zs}, {b, 0, zs}, {b, dh, zs}, {a, dh, zs}, {.31f, .9f, .5f}, 15);
      beam_(o, {post, 0, zs}, {post + .03f, dh, zs + .04f}, frame, .01f);
      beam_(o, {a, 0, zs}, {b, .10f, zs + .045f}, frame, .01f);
    }
    return;
  }
  const size_t from = o.size();
  const int seed = h.x * 13 + h.b * 7;
  const V3 c = h.doorCol;
  face(o, {dx - dw, 0, z}, {dx + dw, 0, z}, {dx + dw, dh, z}, {dx - dw, dh, z}, times(c, .7f));
  for (int i = 0; i < 4; i++) {
    const float a = dx - dw + 2 * dw * i / 4, b = dx - dw + 2 * dw * (i + 1) / 4 - .012f;
    beam_(o, {a, .03f, z}, {b, dh - .02f, z + .025f}, times(c, .92f + .12f * rnd(i, seed, 74)), .01f);
  }
  for (float y : {.20f, .80f}) beam_(o, {dx - dw + .02f, y, z + .02f}, {dx + dw - .02f, y + .08f, z + .045f}, times(c, 1.12f), .01f);
  beam_(o, {dx + dw - .13f, .50f, z + .03f}, {dx + dw - .07f, .56f, z + .08f}, {.95f, .78f, .35f}, .01f);
  if (open <= 0) return;
  const float co = std::cos(open * 1.45f), si = std::sin(open * 1.45f), hinge = dx - dw;
  for (size_t i = from; i < o.size(); i++) {
    float* p = o[i].p; const float x = p[0] - hinge, y = p[2] - z;
    p[0] = hinge + x * co + y * si; p[2] = z - x * si + y * co;
    float* n = o[i].n; const float nx = n[0], nz = n[2];
    n[0] = nx * co + nz * si; n[2] = -nx * si + nz * co;
  }
}
// one side of a roof, laid with tiles: from the edge (y0,z0) up to the ridge (y1,z1); l, r: how much shorter it gets on both ends towards the ridge
static void tiles_(Mesh&o,float x0,float x1,float y0,float z0,float y1,float z1,V3 col,int seed,bool fine,float l=0,float r=0,float size=.25f){const float L=std::sqrt((y1-y0)*(y1-y0)+(z1-z0)*(z1-z0));const int n=std::max(2,(int)std::lround(L/.21f));const float s=z1<z0?1.f:-1.f;V3 up=norm(V3{0,std::fabs(z1-z0),(y1-y0)*s});
  for(int i=0;i<n;i++){const float a=i/(float)n,b=(i+1)/(float)n;V3 A{0,y0+(y1-y0)*a,z0+(z1-z0)*a},B{0,y0+(y1-y0)*b,z0+(z1-z0)*b};A=A+up*.05f;const float xa0=x0+l*a,xa1=x1-r*a,xb0=x0+l*b,xb1=x1-r*b;const int m=fine?std::max(1,(int)std::lround((xa1-xa0)/size)):1;
    for(int q=0;q<m;q++){const float u=q/(float)m,v=(q+1)/(float)m,g=fine&&i%2?.5f/m:0;const float u0=q?std::min(1.f,u-g):0.f,v0=q==m-1?1.f:v-g;const V3 c=times(col,(.86f+.20f*rnd(q+i*31,seed,72))*(1-.10f*(1-a)));const float xl=xa0+(xa1-xa0)*u0,xr=xa0+(xa1-xa0)*v0,tl=xb0+(xb1-xb0)*u0,tr=xb0+(xb1-xb0)*v0;
      if(s>0){face(o,{xl,A.y,A.z},{xr,A.y,A.z},{tr,B.y,B.z},{tl,B.y,B.z},c);face(o,{xl,A.y-.055f,A.z},{xr,A.y-.055f,A.z},{xr,A.y,A.z},{xl,A.y,A.z},times(c,.62f));if(fine){const float e=.012f;face(o,{xr-e,A.y+.002f,A.z},{xr,A.y+.002f,A.z},{tr,B.y+.003f,B.z},{tr-e,B.y+.003f,B.z},times(c,.62f));}}
      else face(o,{xr,A.y,A.z},{xl,A.y,A.z},{tl,B.y,B.z},{tr,B.y,B.z},c);}}}
// What stands here is a body although its shapes are low, soft or have a hole for the door: nobody walks into it (bodies.h)
static inline thread_local std::vector<Front> stops;
static void stop(float x0,float x1,float z){if(x1>x0)stops.push_back({(short)std::lround(x0*16),(short)std::lround(x1*16),(short)std::lround(z*16),0,16});}
void buildHome(Mesh&o,const Home&h){
  const float X0=h.x-EXT+.07f,X1=h.x-EXT+h.w-.07f,Zf=h.b-EXT+1.f-h.c0/16,H=std::max(1.35f,h.eave/16),D=std::max(1.3f,((h.b-h.a+1)*16-h.c0-h.eave-h.top)/16-.05f),Zr=Zf-D,O=(float)(h.x-EXT);const int seed=h.x*13+h.b*7;
  stop(X0-.07f,X1+.07f,Zf);
  const V3 trim=blend(h.wall,{1,.99f,.95f},.72f),stone=blend(h.base,{.62f,.60f,.60f},.55f),wall=h.wall;std::vector<Pane> holes;for(auto p:h.win){p.x0=std::max(p.x0+O,X0+.12f);p.x1=std::min(p.x1+O,X1-.12f);p.y1=std::min(p.y1,H-.16f);p.y0=std::max(p.y0,.30f);if(p.x1-p.x0>.18f&&p.y1-p.y0>.14f)holes.push_back(p);}
  const float dx=h.door>=0?O+h.door:-99,dw=h.style==1?.62f:.36f,dh=1.10f;std::vector<Pane> all;for(auto&p:holes)if(h.door<0||p.x1<dx-dw-.08f||p.x0>dx+dw+.08f||p.y0>dh+.12f)all.push_back(p);holes=all;if(h.door>=0)all.push_back({dx-dw,dx+dw,0,dh});
  const bool boards=h.style==0;
  // walls
  planks(o,X0,X1,H,Zf,wall,all,boards?.17f:.44f,seed);{const int n=std::max(2,(int)(H/(boards?.17f:.44f)));for(int i=0;i<n;i++){const float a=H*i/n,b=H*(i+1)/n;const V3 c=times(wall,.93f+.09f*rnd(i,seed,73));face(o,{X0-.02f,a,Zr},{X0-.02f,a,Zf},{X0,b,Zf},{X0,b,Zr},c);face(o,{X1+.02f,a,Zf},{X1+.02f,a,Zr},{X1,b,Zr},{X1,b,Zf},c);}face(o,{X1,0,Zr},{X0,0,Zr},{X0,H,Zr},{X1,H,Zr},times(wall,.8f));}
  // foot of stone and posts at the corners
  auto foot=[&](float a,float b){beam_(o,{a,0,Zf-.05f},{b,.20f,Zf+.075f},stone,.03f);for(float x=a+.3f;x<b-.1f;x+=.36f)face(o,{x,.02f,Zf+.077f},{x+.018f,.02f,Zf+.077f},{x+.018f,.17f,Zf+.077f},{x,.17f,Zf+.077f},times(stone,.6f));};if(h.door>=0){foot(X0-.06f,dx-dw-.07f);foot(dx+dw+.07f,X1+.06f);}else foot(X0-.06f,X1+.06f);
  beam_(o,{X0-.075f,0,Zr},{X0,.20f,Zf},stone);beam_(o,{X1,0,Zr},{X1+.075f,.20f,Zf},stone);
  for(float x:{X0,X1-.12f})beam_(o,{x-(x==X0?.03f:0),.20f,Zf-.10f},{x+.12f+(x==X0?0:.03f),H,Zf+.05f},trim);
  if(h.style==2&&H>2.2f)for(float y=.95f;y<H-.5f;y+=.94f)beam_(o,{X0-.03f,y,Zf-.02f},{X1+.03f,y+.06f,Zf+.045f},trim);
  // windows
  for(auto&p:holes){const float w=p.x1-p.x0;window_(o,p.x0,p.x1,p.y0,p.y1,Zf+.028f,trim,wall,std::max(0,(int)std::lround(w/.42f)-1));if(h.style==0&&w<1.5f)for(int s=0,ok=0;s<4;s++){if(s==2&&ok<2)break;const int side=s&1;const float a=side?p.x1+.06f:p.x0-.06f-.15f;bool room=a>X0+.10f&&a+.15f<X1-.10f&&(h.door<0||a+.15f<dx-dw-.10f||a>dx+dw+.10f);for(auto&q:holes)if(&q!=&p&&q.x0<a+.22f&&q.x1>a-.07f&&q.y0<p.y1&&q.y1>p.y0)room=false;if(!room)continue;if(s<2){ok++;continue;}const V3 c=times(h.roof,.80f);beam_(o,{a,p.y0-.02f,Zf},{a+.15f,p.y1+.03f,Zf+.06f},c);for(float y=p.y0+.05f;y<p.y1-.03f;y+=.07f)face(o,{a+.025f,y,Zf+.062f},{a+.125f,y,Zf+.062f},{a+.125f,y+.022f,Zf+.062f},{a+.025f,y+.022f,Zf+.062f},times(c,.62f));}
    if(h.style==0&&p.y0>.30f&&p.y0<.95f&&w>.5f)putModel(o,"flowerbox",{(p.x0+p.x1)/2,p.y0-.21f,Zf+.17f},.80f,0,1,{1,1,1},std::min(1.5f,w/.80f));}
  // the door
  if(h.door>=0){const V3 frame=h.style==1?V3{.80f,.84f,.90f}:trim;const float zi=Zf-.13f,z=Zf+.028f;face(o,{dx-dw,0,z},{dx-dw,0,zi},{dx-dw,dh,zi},{dx-dw,dh,z},times(wall,.5f));face(o,{dx+dw,0,zi},{dx+dw,0,z},{dx+dw,dh,z},{dx+dw,dh,zi},times(wall,.5f));face(o,{dx-dw,dh,zi},{dx+dw,dh,zi},{dx+dw,dh,z},{dx-dw,dh,z},times(wall,.4f));
    beam_(o,{dx-dw-.08f,0,Zf-.02f},{dx-dw,dh+.02f,Zf+.075f},frame);beam_(o,{dx+dw,0,Zf-.02f},{dx+dw+.08f,dh+.02f,Zf+.075f},frame);beam_(o,{dx-dw-.10f,dh,Zf-.02f},{dx+dw+.10f,dh+.10f,Zf+.09f},frame);
    if(h.style==1||h.glassDoor){for(float x:{dx-dw,dx+dw-.05f})beam_(o,{x,0,zi},{x+.05f,dh,zi+.04f},frame,.01f);}
    {const float zb=zi-.95f;const V3 in{.20f,.13f,.09f};   // the hall behind the door, seen while it is open (the door itself: doorLeaf)
      face(o,{dx-dw,0,zb},{dx+dw,0,zb},{dx+dw,dh,zb},{dx-dw,dh,zb},times(in,.55f));face(o,{dx-dw,0,zi},{dx-dw,0,zb},{dx-dw,dh,zb},{dx-dw,dh,zi},times(in,.8f));face(o,{dx+dw,0,zb},{dx+dw,0,zi},{dx+dw,dh,zi},{dx+dw,dh,zb},times(in,.8f));
      face(o,{dx-dw,.02f,zi},{dx+dw,.02f,zi},{dx+dw,.02f,zb},{dx-dw,.02f,zb},times(in,1.6f));face(o,{dx-dw,dh,zb},{dx+dw,dh,zb},{dx+dw,dh,zi},{dx-dw,dh,zi},times(in,.4f));}
    face(o,{dx-dw-.12f,.028f,Zf+.34f},{dx+dw+.12f,.028f,Zf+.34f},{dx+dw+.12f,.028f,zi},{dx-dw-.12f,.028f,zi},times(stone,1.1f));face(o,{dx-dw-.12f,0,Zf+.34f},{dx+dw+.12f,0,Zf+.34f},{dx+dw+.12f,.028f,Zf+.34f},{dx-dw-.12f,.028f,Zf+.34f},times(stone,.7f));
    if(h.style!=1&&H>1.55f){const V3 c=h.style==2?times(h.wall,.72f):h.roof;const float a=dx-dw-.24f,b=dx+dw+.24f;tiles_(o,a,b,dh+.16f,Zf+.46f,dh+.36f,Zf+.02f,c,seed+3,true,0,0,.2f);face(o,{a,dh+.10f,Zf},{b,dh+.10f,Zf},{b,dh+.12f,Zf+.45f},{a,dh+.12f,Zf+.45f},times(c,.4f));for(float x:{a+.03f,b-.09f}){beam_(o,{x,dh-.14f,Zf+.02f},{x+.06f,dh+.13f,Zf+.09f},trim,.01f);beam_(o,{x,dh+.07f,Zf+.05f},{x+.06f,dh+.13f,Zf+.40f},trim,.01f);}}}
  // the roof
  if(h.style==0){const float s=.62f,ov=.22f,sd=.20f,zm=Zf-D*.5f,yr=H+.02f+(D*.5f+ov)*s,ye=H+.02f,a=X0-sd,b=X1+sd;const V3 board=trim;
    for(int q=0;q<2;q++){const float x=q?X1:X0;const float l=q?Zf:Zr,r=q?Zr:Zf;face(o,{x,H,l},{x,H,r},{x,H+.10f,r},{x,H+.10f,l},wall);face(o,{x,H+.10f,l},{x,H+.10f,r},{x,yr-.06f,zm},{x,yr-.06f,zm},wall);}
    tiles_(o,a,b,ye,Zf+ov,yr,zm,h.roof,seed,true);tiles_(o,a,b,ye,Zr-ov,yr,zm,h.roof,seed+1,false);
    beam_(o,{a,ye-.10f,Zf+ov-.06f},{b,ye+.01f,Zf+ov-.005f},board);face(o,{a,ye-.02f,Zf+ov-.05f},{a,H+.06f,Zf},{b,H+.06f,Zf},{b,ye-.02f,Zf+ov-.05f},times(wall,.35f));
    for(int q=0;q<2;q++){const float x=q?b:a,xi=q?b-.07f:a+.07f;const float l=std::min(x,xi),r=std::max(x,xi);for(int e=0;e<2;e++){const float z0=e?Zr-ov:Zf+ov;V3 p0{l,ye+.075f,z0},p1{r,ye+.075f,z0},p2{r,yr+.085f,zm},p3{l,yr+.085f,zm};if(e)std::swap(p0,p1),std::swap(p2,p3);face(o,p0,p1,p2,p3,board);const float g=.17f;if(q!=e)face(o,{x,ye+.075f-g,z0},{x,yr+.085f-g,zm},{x,yr+.085f,zm},{x,ye+.075f,z0},times(board,.9f));else face(o,{x,yr+.085f-g,zm},{x,ye+.075f-g,z0},{x,ye+.075f,z0},{x,yr+.085f,zm},times(board,.9f));if(!e)face(o,{l,ye+.075f-g,z0},{r,ye+.075f-g,z0},{r,ye+.075f,z0},{l,ye+.075f,z0},board);}}
    beam_(o,{a-.02f,yr+.02f,zm-.08f},{b+.02f,yr+.13f,zm+.08f},times(h.roof,.82f),.05f);
    {const float x=X1-.95f,z=zm+.32f,y=yr;beam_(o,{x,y-.5f,z-.20f},{x+.42f,y+.42f,z+.20f},{.68f,.42f,.34f});for(float q=y-.12f;q<y+.38f;q+=.11f)face(o,{x,q,z+.202f},{x+.42f,q,z+.202f},{x+.42f,q+.018f,z+.202f},{x,q+.018f,z+.202f},{.50f,.31f,.27f});beam_(o,{x-.05f,y+.42f,z-.25f},{x+.47f,y+.52f,z+.25f},{.84f,.80f,.74f},.03f);face(o,{x+.09f,y+.523f,z+.12f},{x+.33f,y+.523f,z+.12f},{x+.33f,y+.523f,z-.12f},{x+.09f,y+.523f,z-.12f},{.08f,.07f,.08f});}
  }else if(h.style==1){   // a rounded roof with a broad rim, a sign over the entrance
    const float ov=.16f,rim=.30f,a=X0-ov,b=X1+ov,f=Zf+ov,r=Zr-ov,in=.42f;const V3 c=h.roof,dk=times(c,.78f);
    for(int i=0;i<3;i++){const float g0=i==0?0.f:i==1?.0f:.05f,g1=i==0?0.f:i==1?.05f:.13f,y0=H+rim*(i==0?-.25f:i==1?.42f:.76f),y1=H+rim*(i==0?.42f:i==1?.76f:1.f);const V3 q=i==0?dk:i==1?times(c,.9f):c;
      face(o,{a+g0,y0,f-g0},{b-g0,y0,f-g0},{b-g1,y1,f-g1},{a+g1,y1,f-g1},q);face(o,{a+g0,y0,r+g0},{a+g0,y0,f-g0},{a+g1,y1,f-g1},{a+g1,y1,r+g1},q);face(o,{b-g0,y0,f-g0},{b-g0,y0,r+g0},{b-g1,y1,r+g1},{b-g1,y1,f-g1},q);face(o,{b-g0,y0,r+g0},{a+g0,y0,r+g0},{a+g1,y1,r+g1},{b-g1,y1,r+g1},q);}
    face(o,{a,H-rim*.25f,r},{b,H-rim*.25f,r},{b,H-rim*.25f,f},{a,H-rim*.25f,f},times(wall,.35f));
    const float y=H+rim,g=.13f,hi=y+.42f;tiles_(o,a+g,b-g,y-.03f,f-g,hi,f-g-in-.35f,times(c,1.06f),seed,true,in,in,.27f);face(o,{a+g,y,r+g},{a+g,y,f-g},{a+g+in,hi,f-g-in-.35f},{a+g+in,hi,r+g+in*.6f},times(c,.92f));face(o,{b-g,y,f-g},{b-g,y,r+g},{b-g-in,hi,r+g+in*.6f},{b-g-in,hi,f-g-in-.35f},times(c,.92f));
    {const float x0=a+g+in,x1=b-g-in,z0=f-g-in-.35f,z1=r+g+in*.6f;const int m=std::max(2,(int)((x1-x0)/.27f)),n=std::max(1,(int)((z0-z1)/.27f));for(int i=0;i<m;i++)for(int j=0;j<n;j++){const float p=x0+(x1-x0)*i/m,q=x0+(x1-x0)*(i+1)/m,u=z0+(z1-z0)*j/n,v=z0+(z1-z0)*(j+1)/n;face(o,{p+.01f,hi+.012f,u-.01f},{q-.01f,hi+.012f,u-.01f},{q-.01f,hi+.012f,v+.01f},{p+.01f,hi+.012f,v+.01f},times(c,1.02f+.10f*rnd(i,j,seed)));}face(o,{x0,hi,z0},{x1,hi,z0},{x1,hi,z1},{x0,hi,z1},dk);face(o,{x1,hi,z1},{x0,hi,z1},{a+g,y,r+g},{b-g,y,r+g},dk);}
    const float cx=h.door>=0?dx:(X0+X1)/2,zp=Zf+std::max(.26f,h.c0/16);const V3 white{.93f,.94f,.97f};   // the porch and its sign
    for(int q:{-1,1})beam_(o,{cx+q*(dw+.20f)-.10f,0,Zf-.05f},{cx+q*(dw+.20f)+.10f,1.28f,zp},white,.03f);beam_(o,{cx-dw-.42f,1.24f,Zf-.05f},{cx+dw+.42f,2.08f,zp+.06f},white,.05f);beam_(o,{cx-dw-.46f,2.08f,Zf-.4f},{cx+dw+.46f,2.15f,zp+.07f},dk,.04f);beam_(o,{cx-dw-.44f,1.20f,Zf-.05f},{cx+dw+.44f,1.27f,zp+.09f},times(white,.8f),.02f);
    if(h.text.size()>12){const float zd=zp+.10f,cy=1.69f;const int N=24;auto disc=[&](float r0,float r1,float z,V3 c,int half){for(int i=0;i<N;i++){const float A=6.2832f*i/N,B=6.2832f*(i+1)/N;if(half&&(half>0)!=(i<N/2))continue;face(o,{cx+r1*cos(A),cy+r1*sin(A),z},{cx+r1*cos(B),cy+r1*sin(B),z},{cx+r0*cos(B),cy+r0*sin(B),z},{cx+r0*cos(A),cy+r0*sin(A),z},c);}};
      for(int i=0;i<N;i++){const float A=6.2832f*i/N,B=6.2832f*(i+1)/N;face(o,{cx+.31f*cos(A),cy+.31f*sin(A),zp+.05f},{cx+.31f*cos(A),cy+.31f*sin(A),zd},{cx+.31f*cos(B),cy+.31f*sin(B),zd},{cx+.31f*cos(B),cy+.31f*sin(B),zp+.05f},dk);}
      disc(0,.31f,zd,c,1);disc(0,.31f,zd,{.97f,.97f,.98f},-1);disc(.27f,.31f,zd+.003f,dk,0);beam_(o,{cx-.30f,cy-.032f,zd-.01f},{cx+.30f,cy+.032f,zd+.012f},{.22f,.23f,.30f},.004f);disc(0,.12f,zd+.016f,{.22f,.23f,.30f},0);disc(0,.08f,zd+.020f,{.98f,.98f,1.f},0);}
    if(h.text.size()>12){int l=999,r_=0,lo=999,hi_=0;for(auto&t:h.text){l=std::min(l,t[0]);r_=std::max(r_,t[0]);lo=std::min(lo,t[1]);hi_=std::max(hi_,t[1]);}const float z=Zf+.05f;beam_(o,{O+(l-2)/16.f,(lo-2)/16.f,Zf},{O+(r_+3)/16.f,(hi_+3)/16.f,z+.03f},white,.02f);for(auto&t:h.text)beam_(o,{O+t[0]/16.f,t[1]/16.f,z+.02f},{O+(t[0]+1)/16.f,(t[1]+1)/16.f,z+.06f},{.86f,.20f,.18f},.005f);}
  }else{   // flat, with a raised edge all round and what stands on such roofs
    const float ov=.08f,a=X0-ov,b=X1+ov,f=Zf+ov,r=Zr-ov,t=.14f,e=.20f;const V3 rim=blend(h.roof,{1,1,.96f},.45f),fl=times(h.roof,.92f);const int m=std::max(2,(int)((b-a)/.5f)),n=std::max(1,(int)((f-r)/.5f));for(int i=0;i<m;i++)for(int j=0;j<n;j++){const float p=a+(b-a)*i/m,q=a+(b-a)*(i+1)/m,u=f+(r-f)*j/n,v=f+(r-f)*(j+1)/n;face(o,{p+.012f,H+.03f,u-.012f},{q-.012f,H+.03f,u-.012f},{q-.012f,H+.03f,v+.012f},{p+.012f,H+.03f,v+.012f},times(fl,.94f+.12f*rnd(i,j,seed)));}face(o,{a,H+.02f,f},{b,H+.02f,f},{b,H+.02f,r},{a,H+.02f,r},times(fl,.6f));
    beam_(o,{a,H-.10f,f-t},{b,H+e,f},rim,.03f);beam_(o,{a,H-.10f,r},{b,H+e,r+t},rim,.03f);beam_(o,{a,H-.10f,r},{a+t,H+e,f},rim,.03f);beam_(o,{b-t,H-.10f,r},{b,H+e,f},rim,.03f);
    if(f-r>1.2f){const float x=b-1.15f,z=(f+r)/2-.25f;const V3 g{.62f,.65f,.70f};beam_(o,{x,H+.03f,z-.25f},{x+.7f,H+.42f,z+.28f},g,.03f);for(int i=0;i<5;i++)face(o,{x+.06f,H+.09f+i*.06f,z+.283f},{x+.64f,H+.09f+i*.06f,z+.283f},{x+.64f,H+.12f+i*.06f,z+.283f},{x+.06f,H+.12f+i*.06f,z+.283f},times(g,.45f));beam_(o,{a+.5f,H+.03f,z},{a+.62f,H+.55f,z+.12f},g,.02f);beam_(o,{a+.46f,H+.55f,z-.04f},{a+.66f,H+.62f,z+.16f},times(g,.8f),.02f);}
  }
}
// Things that stand on the ground, by what their drawing looks like: a wooden signpost, a notice board on two feet, a letter box, a fence, a bed of flowers. False: this one keeps its drawing.
// The writing on a sign is taken from the drawing, dot by dot, and stands out a little.
bool buildThing(Mesh&o,int x,int y,int m){
  const float X=x-EXT,Z=y-EXT;const int i=y*W+x,beh=attr(m)&0x1ff;
  if(k[i]==FLOWER){const V3 leaf{.20f,.46f,.17f},red{.90f,.17f,.13f},heart{1.f,.80f,.24f};const int n=26;
    for(int q=0;q<n;q++){const float a=6.2832f*(q*.618f+rnd(x,y*7+q,81)*.1f),d=.10f+.34f*rnd(x*5+q,y,82),px=X+.5f+cos(a)*d*1.05f,pz=Z+.55f+sin(a)*d*.75f,h=.10f+.22f*(1-d/.44f)+.10f*rnd(x,y+q,83),s=.11f+.05f*rnd(x+q,y,84);const V3 c=times(leaf,.75f+.75f*rnd(q,x+y,85));const V3 t{px+cos(a)*s*1.5f,h+.02f,pz+sin(a)*s*1.5f};
      face(o,{px-sin(a)*s*.55f,h*.8f,pz+cos(a)*s*.55f},{px+sin(a)*s*.55f,h*.8f,pz-cos(a)*s*.55f},t,{px,h+.09f,pz},c,3);face(o,{px,0,pz+.02f},{px+.02f,0,pz},{px+.02f,h,pz},{px,h,pz},times(leaf,.6f),3);}
    for(int q=0;q<5;q++){static const float U[5]={-.27f,.24f,-.02f,-.24f,.27f},V[5]={.10f,.16f,-.02f,-.20f,-.18f},T[5]={.40f,.36f,.50f,.46f,.44f};const float px=X+.5f+U[q]+.05f*(rnd(x,y,86+q)-.5f),pz=Z+.55f+V[q],py=T[q]+.05f*rnd(y,x,87+q),R=.155f+.03f*rnd(x,q,88),tw=rnd(x,y+q,89)*6;const V3 up=norm(V3{U[q]*.8f,1.f,.75f+V[q]}),s=norm(cross(up,{0,0,-1})),f=cross(s,up);
      auto P=[&](float a,float r,float h){return V3{px,py,pz}+s*(cos(a)*r)+f*(sin(a)*r)+up*h;};for(int e=0;e<5;e++){const float a=tw+e*1.2566f;const V3 c=times(red,.86f+.22f*rnd(e,q+x,90));face(o,P(a,.02f,0),P(a-.52f,R*.72f,.035f),P(a,R*1.12f,.015f),P(a+.52f,R*.72f,.035f),c,3);}
      for(int e=0;e<6;e++){const float a=e*1.0472f;face(o,P(a,.052f,.03f),P(a+1.0472f,.052f,.03f),P(a+.5f,.0f,.055f),P(a+.5f,.0f,.055f),heart,3);}face(o,{px-.01f,.05f,pz},{px+.01f,.05f,pz},{px+.01f,py,pz},{px-.01f,py,pz},times(leaf,.8f),3);}
    return true;}
  if(m==0xdf||m==0x354||m==0x289){putModel(o,"posts",{X+.5f,0,Z+.6f},1,0,1);return true;}
  if(beh!=0x84)return false;const auto P=pic(m);int brown=0,red=0,pale=0,all=0;for(int q=0;q<256;q++)if(P[q]){const u32 c=rgbOf(P[q]);const int r=c>>16,g=c>>8&255,b=c&255;all++;brown+=r>b+24&&r>g+10&&!redDot(c);red+=redDot(c);pale+=b>=r&&b>150;}
  if(all<100)return false;const float cx=X+.5f,z=Z+.62f;
  auto write=[&](int r0,int r1,int q0,int q1,float y1,float zf,auto ok,V3 col){for(int r=r0;r<r1;r++)for(int q=q0;q<q1;q++){if(!P[r*16+q]||!ok(rgbOf(P[r*16+q])))continue;int e=q;while(e<q1&&P[r*16+e]&&ok(rgbOf(P[r*16+e])))e++;const float s=.062f,a=cx+(q-8)*s,b=cx+(e-8)*s,t=y1-(r-r0)*s;beam_(o,{a,t-s,zf-.01f},{b,t,zf+.022f},col,.004f);q=e;}};
  if(brown*3>all){const V3 wood{.62f,.42f,.26f},pale_{.86f,.70f,.48f};   // a signpost: one post, two boards, a small roof
    beam_(o,{cx-.055f,0,z-.05f},{cx+.055f,.98f,z+.05f},times(wood,.75f));for(int q=0;q<2;q++)beam_(o,{cx-.43f+(q?.02f:0),.36f+q*.235f,z+.03f},{cx+.43f-(q?0:.02f),.585f+q*.235f,z+.10f},q?pale_:times(pale_,.95f),.02f);
    for(float a:{cx-.46f,cx+.40f})beam_(o,{a,.33f,z+.02f},{a+.06f,.86f,z+.125f},wood,.015f);tiles_(o,cx-.52f,cx+.52f,.84f,z+.20f,.98f,z,{.60f,.30f,.20f},x+y,true,0,0,.17f);tiles_(o,cx-.52f,cx+.52f,.84f,z-.16f,.98f,z,{.60f,.30f,.20f},x+y,false);
    write(4,11,2,14,.80f,z+.10f,[](u32 c){return darkDot(c);},{.30f,.17f,.12f});for(int q=0;q<4;q++)putModel(o,"pebbles",{cx+.2f*cos(q*1.6f),0,z+.1f+.1f*sin(q*1.6f)},.35f,q,1);return true;}
  if(red>6){const V3 steel{.42f,.48f,.60f},plate{.90f,.93f,.97f};   // a notice board
    for(float a:{cx-.36f,cx+.28f}){beam_(o,{a,0,z-.05f},{a+.08f,.40f,z+.05f},steel,.015f);beam_(o,{a-.05f,0,z-.13f},{a+.13f,.07f,z+.16f},times(steel,.8f),.02f);}
    beam_(o,{cx-.50f,.26f,z-.05f},{cx+.50f,1.02f,z+.045f},steel,.03f);beam_(o,{cx-.44f,.32f,z},{cx+.44f,.955f,z+.062f},plate,.01f);beam_(o,{cx-.53f,1.02f,z-.10f},{cx+.53f,1.08f,z+.13f},times(steel,.85f),.025f);
    const bool arena=m!=2;write(arena?1:3,13,2,14,arena?.96f:.92f,z+.060f,[](u32 c){return redDot(c);},{.86f,.20f,.17f});if(arena)write(4,9,2,14,.96f-.062f*3,z+.060f,[](u32 c){return std::max({c>>16,c>>8&255,c&255})<0x90;},{.30f,.33f,.42f});else beam_(o,{cx-.36f,.37f,z+.05f},{cx+.36f,.41f,z+.072f},times(steel,1.2f),.006f);return true;}
  if(pale*3>all){const V3 body{.86f,.90f,.96f},blue{.28f,.44f,.72f};   // a letter box on a post, with a rounded lid and a small flag
    beam_(o,{cx-.05f,0,z-.05f},{cx+.05f,.46f,z+.05f},{.46f,.34f,.26f},.012f);beam_(o,{cx-.12f,0,z-.12f},{cx+.12f,.05f,z+.12f},{.60f,.60f,.62f},.02f);beam_(o,{cx-.27f,.44f,z-.20f},{cx+.27f,.72f,z+.20f},body,.004f);const int N=8;const float zf=z+.20f,zb=z-.20f;
    for(int q=0;q<N;q++){const float A=3.1416f*q/N,B=3.1416f*(q+1)/N;const float ax=cx+.27f*cos(A),ay=.72f+.20f*sin(A),bx=cx+.27f*cos(B),by=.72f+.20f*sin(B);face(o,{ax,ay,zf},{ax,ay,zb},{bx,by,zb},{bx,by,zf},times(blue,1.05f));face(o,{ax,ay,zf},{bx,by,zf},{cx,.72f,zf},{cx,.72f,zf},times(blue,.92f));}
    beam_(o,{cx-.285f,.705f,z-.21f},{cx+.285f,.74f,z+.215f},times(blue,.75f),.008f);beam_(o,{cx-.16f,.60f,zf-.01f},{cx+.16f,.635f,zf+.012f},{.14f,.16f,.22f},.004f);beam_(o,{cx-.20f,.64f,zf-.01f},{cx+.20f,.665f,zf+.05f},times(body,.95f),.008f);beam_(o,{cx+.275f,.56f,z-.02f},{cx+.305f,.98f,z+.02f},{.80f,.22f,.18f},.005f);beam_(o,{cx+.275f,.88f,z-.02f},{cx+.305f,.98f,z+.13f},{.88f,.24f,.18f},.005f);return true;}
  return false;
}

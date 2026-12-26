// ---------- how far things reach into the squares one can walk on ----------
// The original knows whole squares: a table fills some, and beside it one can walk. Its drawing does not keep to that. The front of a table, a shelf or a house often comes down into the square before it,
// where the original's hero, always in the middle of a square, never gets in its way. Ours walks freely and would stand inside it. So the shapes themselves say how far everything reaches.
// Included by engine.cpp before world.h: every area has its own Bodies, filled while its pieces are laid out.
struct Front{short x0,x1,z;short lo,hi;};   // one face that looks towards us, in dots: from x0 to x1 (without), at z, from lo to hi above the ground
// the faces of a finished piece that may stop somebody: upright, no leaves, no grass, no water
static void frontsOf(const Mesh& m,std::vector<Front>& out){
  for(size_t v=0;v+2<m.size();v+=3){
    const Vtx*q=&m[v];const float nx=q->n[0],ny=q->n[1],nz=q->n[2];const int kind=(int)std::lround(q->c[3]);
    if(nz<.2f||std::fabs(ny)>.5f||kind==2||kind==3||kind==8)continue;
    float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f,z=0;for(int i=0;i<3;i++){x0=std::min(x0,q[i].p[0]);x1=std::max(x1,q[i].p[0]);y0=std::min(y0,q[i].p[1]);y1=std::max(y1,q[i].p[1]);z+=q[i].p[2]/3;}
    Front f{(short)std::lround(x0*16),(short)std::lround(x1*16),(short)std::lround(z*16),(short)std::floor(y0*16+.1f),(short)std::ceil(y1*16-.1f)};
    if(f.x1<=f.x0||f.hi<=f.lo||f.lo>12)continue;
    if(std::fabs(nx)>.05f){   // round or slanted: every column of dots has a place of its own
      const float mid=(q[0].p[0]+q[1].p[0]+q[2].p[0])/3;for(int x=f.x0;x<f.x1;x++){Front g=f;g.x0=x;g.x1=x+1;g.z=(short)std::lround((z-((x+.5f)/16-mid)*nx/nz)*16);out.push_back(g);}continue;}
    if(out.size()){const Front&l=out.back();if(l.x0==f.x0&&l.x1==f.x1&&l.z==f.z&&l.lo==f.lo&&l.hi==f.hi)continue;}   // the other half of the same face
    out.push_back(f);}}
struct Bodies{
  static constexpr float LANE=.78f;   // whoever stands where the original's hero stands (.88 down the square) is never in the way of anything
  static constexpr float LEAN=.10f;   // the pictures of people lean back a little: so far must the feet stay before a front, or it cuts through the shins
  struct Cell{std::array<short,256> lo,hi;std::array<float,16> far;bool any=false,shut=false;Cell(){lo.fill(999);hi.fill(-1);far.fill(0);}};
  std::unordered_map<int,Cell> cells;
  // solid: may nobody walk there; ground: how high the floor of a square is, in dots
  template<class S,class G> void add(const std::vector<Front>& L,int w,int h,const S& solid,const G& ground){
    std::set<int> met;
    for(auto&f:L){const int y=(f.z-1)>>4;if(y<0||y>=h||f.z<1)continue;const int row=f.z-1-y*16;
      for(int x=std::max<int>(0,f.x0);x<f.x1&&x<w*16;x++){if(solid(x>>4,y)){x|=15;continue;}const int c=y*w+(x>>4);Cell&q=cells[c];met.insert(c);short&lo=q.lo[row*16+(x&15)],&hi=q.hi[row*16+(x&15)];lo=std::min(lo,f.lo);hi=std::max(hi,f.hi);}}
    for(int c:met){Cell&q=cells[c];const int x=c%w,y=c/w,g=ground(x,y);const bool through=y>0&&!solid(x,y-1),shutL=x==0||solid(x-1,y),shutR=x==w-1||solid(x+1,y);   // shut: nobody comes in from that side, so there something may fill the edge of the square to its very end
      int middle=0,full=0;q.any=q.shut=false;
      for(int d=0;d<16;d++){q.far[d]=0;for(int r=15;r>=0;r--){const int i=r*16+d;if(q.hi[i]-g>=4&&q.lo[i]-g<=10){full+=d>=4&&d<12&&r>=13;q.far[d]=std::min((d<4&&shutL)||(d>=12&&shutR)?1.f:LANE,(r+1)/16.f);break;}}if(d>=4&&d<12)middle+=q.far[d]>0;}
      // One can also walk through this square from the one behind it: then the way down its middle stays open, and what goes right across it is a step, no body
      for(int d=0;d<16&&through;d++)if(middle==8||(d>=4&&d<12))q.far[d]=0;
      q.shut=full>=6;for(float f:q.far)q.any|=f>0;}}
  // a doorway or a flight of stairs whose front closes the whole square: nobody can stand half inside it
  bool shut(int x,int y,int w)const{static const bool old=getenv("HD_NOBODIES");auto it=cells.find(y*w+x);return !old&&it!=cells.end()&&it->second.shut;}
  // how deep somebody with these feet stands in something, 0: not at all
  float deep(float px,float pz,float r,int w)const{
    if(cells.empty())return 0;static const bool old=getenv("HD_NOBODIES");if(old)return 0;   // the fault of build 21, for the check
    const int y=(int)std::floor(pz-.02f);float most=0;
    for(int x=(int)std::floor((px-r)*16+.5f),e=(int)std::floor((px+r)*16-.5f);x<=e;x++){if(x<0||x>=w*16||y<0)continue;auto it=cells.find(y*w+(x>>4));if(it==cells.end()||!it->second.any){x|=15;continue;}
      const float f=it->second.far[x&15];if(f>0)most=std::max(most,y+std::min(f+LEAN,f>LANE?9.f:.87f)-pz);}
    // what fills the side of the square behind this one to its very end is still right in front of the feet
    for(int x=(int)std::floor((px-r)*16+.5f),e=(int)std::floor((px+r)*16-.5f);x<=e;x++){if(x<0||x>=w*16||y<1)continue;auto it=cells.find((y-1)*w+(x>>4));if(it==cells.end()||!it->second.any){x|=15;continue;}
      const float f=it->second.far[x&15];if(f>LANE)most=std::max(most,y-1+f+LEAN-pz);}
    return most;}
  // how far down this square things reach where these feet are
  float reach(float px,int y,float r,int w)const{float m=0;for(int x=(int)std::floor((px-r)*16+.5f),e=(int)std::floor((px+r)*16-.5f);x<=e;x++){if(x<0||x>=w*16)continue;auto it=cells.find(y*w+(x>>4));if(it!=cells.end())m=std::max(m,it->second.far[x&15]);}return m;}
};

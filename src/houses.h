// The outline of the houses, included inside struct Area (world.h).
// The original paints a house over the ground: in the corners of its squares lies grass or path, and round its walls a thin grey shadow. Put on a box as they are, both stand up in the air:
// patches of ground on the corners of a roof, grey strips and a jagged edge along the walls. So the outline is read from the drawing, dot by dot, and the house is built to it:
// where the foot of a wall climbs towards the end of a house, the corner is cut off (a health centre, a shop, an arena); what is ground or shadow is not drawn on the house at all.
static constexpr u32 LINE=0x424a6b,SHADE=0x7b7b84;   // the colours of the outline and of the painted shadow (r, g, b)
struct Side{float C[17];float c0;int in[2];bool own,next[2];};   // for one square along the foot of a front: how many rows of dots each edge between two columns lies further back; the usual row; how far the wall stands in at the left and right end
std::map<int,int> eaveOf;std::set<int> blueRoof,warmRoof;std::map<int,Side> sideOf;std::map<int,std::array<u8,16>> topOf;std::map<int,std::array<u16,16>> shedOf;std::map<int,int> soilOf;std::map<int,std::pair<int,int>> barOf;   // by square; by square of the last roof row: rows of dots above the roof; by drawing: the dots that are not the house
static u32 rgbOf(u32 c){return (c&255)<<16|(c>>8&255)<<8|(c>>16&255);}
void outline(){
  homes.clear();homeOf.clear();eaveOf.clear();blueRoof.clear();warmRoof.clear();sideOf.clear();topOf.clear();shedOf.clear();soilOf.clear();if(indoor||cave)return;
#if !TARGET_OS_IPHONE
  static const bool boxy=getenv("HD_BOXY");if(boxy)return;   // makes the fault of build 16 on purpose: every house is a plain box with its whole drawing on it
#endif
  const int PWX=W*16,PHX=H*16;std::map<int,std::vector<u32>> px;auto dots=[&](int m)->const std::vector<u32>&{auto&v=px[m];if(v.empty()){v.resize(256);for(int i=0;i<256;i++)v[i]=rgbOf(cellPx(m,i&15,i>>4));}return v;};
  auto house=[&](int x,int y){return x>=0&&y>=0&&x<W&&y<H&&k[y*W+x]==BLOCK;};
  std::vector<const std::vector<u32>*> pic_(W*H,nullptr);std::vector<std::shared_ptr<std::set<u32>>> soil(W*H);
  auto ground=[&](int x,int y)->const std::set<u32>&{auto&s=soil[y*W+x];if(!s){s=std::make_shared<std::set<u32>>();for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){int X=x+a,Y=y+b;if(X<0||Y<0||X>=W||Y>=H||k[Y*W+X]!=FLAT||(grid[Y*W+X]>>10&3))continue;const auto&p=dots(grid[Y*W+X]&0x3ff);{int dark=0,grey=0;for(u32 c:p){dark+=std::max({c>>16,c>>8&255,c&255})<0x78;grey+=c==SHADE;}if(dark>3||grey>24)continue;}/* steps and doorways belong to the house */for(u32 c:p)s->insert(c);}
    // what lies behind the first row of a roof is seen in its corners, be it water or a wood
    if(y>0&&y<H-1&&!house(x,y-1)&&house(x,y+1)){const auto&p=dots(grid[(y-1)*W+x]&0x3ff);s->insert(p.begin(),p.end());}
    s->erase(SHADE);s->erase(LINE);s->erase(0);}return *s;};
  auto at=[&](int X,int Y){auto&p=pic_[(Y>>4)*W+(X>>4)];if(!p)p=&dots(grid[(Y>>4)*W+(X>>4)]&0x3ff);return (*p)[(Y&15)*16+(X&15)];};
  // ground first, from outside, then the shadow as a thin rim round it
  std::vector<u8> away((size_t)PWX*PHX,9);std::deque<std::pair<int,int>> todo;auto put=[&](int X,int Y,int d,bool front){size_t j=(size_t)Y*PWX+X;if(away[j]<=d)return;away[j]=(u8)d;if(front)todo.push_front({(int)j,d});else todo.push_back({(int)j,d});};
  auto soilAt=[&](int X,int Y){return ground(X>>4,Y>>4).count(at(X,Y))>0;};
  std::vector<std::pair<int,int>> rim;const int DX[4]={1,-1,0,0},DY[4]={0,0,1,-1};
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(house(x,y))for(int s=0;s<4;s++){int nx=x+DX[s],ny=y+DY[s];if(nx<0||ny<0||nx>=W||ny>=H||house(nx,ny))continue;for(int q=0;q<16;q++)rim.push_back({x*16+(s==0?15:s==1?0:q),y*16+(s==2?15:s==3?0:q)});}
  for(auto&r:rim)if(soilAt(r.first,r.second))put(r.first,r.second,0,true);for(auto&r:rim)if(at(r.first,r.second)==SHADE)put(r.first,r.second,1,false);
  while(!todo.empty()){auto q=todo.front();todo.pop_front();int X=q.first%PWX,Y=q.first/PWX,d=q.second;if(away[q.first]<d)continue;for(int s=0;s<4;s++){int nx=X+DX[s],ny=Y+DY[s];if(nx<0||ny<0||nx>=PWX||ny>=PHX||!house(nx>>4,ny>>4))continue;if(d==0&&soilAt(nx,ny))put(nx,ny,0,true);else if(d<4&&at(nx,ny)==SHADE)put(nx,ny,d+1,false);}}
  // a square that would lose more than half to the ground is no corner, its colours are only like the ground's. Not so in the first row of a roof and in the last row of a front one can walk along
  for(int y=1;y<H;y++)for(int x=0;x<W;x++){if(!house(x,y)||!house(x,y-1)||frontRows[y*W+x])continue;int n=0;for(int q=0;q<256;q++)n+=away[(size_t)(y*16+(q>>4))*PWX+x*16+(q&15)]==0;if(n>110)for(int q=0;q<256;q++)away[(size_t)(y*16+(q>>4))*PWX+x*16+(q&15)]=9;}
  auto gone=[&](int X,int Y){return away[(size_t)Y*PWX+X]<9;};
  std::vector<u8> may((size_t)PWX*PHX,0);
  // what lies in the corners a house leaves free: the ground beside it that has the colours seen there in the drawing
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(house(x,y)){std::map<u32,int> seen;int n=0;for(int q=0;q<256;q++)if(away[(size_t)(y*16+(q>>4))*PWX+x*16+(q&15)]==0){seen[at(x*16+(q&15),y*16+(q>>4))]++;n++;}if(n<4)continue;int best=0,g=-1;
    auto look=[&](int X,int Y,int least){if(X<0||Y<0||X>=W||Y>=H||k[Y*W+X]!=FLAT||(grid[Y*W+X]>>10&3))return;const auto&p=dots(grid[Y*W+X]&0x3ff);std::map<u32,int> has;for(u32 c:p)has[c]++;int fit=0;for(auto&c:seen){auto h=has.find(c.first);if(h!=has.end())fit+=std::min(c.second*24,h->second);}if(fit>=least&&fit>best){best=fit;g=grid[Y*W+X]&0x3ff;}};
    // a square that is nearly all of these colours, also from further along the front; else the best one right beside it
    static const int A[8]={-1,1,0,0,-1,1,-1,1},B[8]={0,0,1,-1,1,1,-1,-1};for(int d=0;d<8;d++)look(x+A[d],y+B[d],180);for(int q=2;q<9&&g<0;q++)for(int s:{-1,1})for(int d=0;d<2;d++)look(x+s*q,y+d,180);if(g<0)for(int d=0;d<8;d++)look(x+A[d],y+B[d],1);
    if(g>=0)soilOf[y*W+x]=g;}
  std::set<int> bare;for(auto&q:soilOf)bare.insert(q.first);
  // the columns of every house: which squares stand on one line
  std::map<std::pair<int,int>,std::pair<int,int>> cols;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(house(x,y)){int a,b;erun(x,y,a,b);if(y>b)continue;auto it=cols.emplace(std::make_pair(b,x),std::make_pair(a,y)).first;it->second.first=std::min(it->second.first,a);it->second.second=std::max(it->second.second,y);}
  for(auto it=cols.begin();it!=cols.end();){
    const int b=it->first.first,x0=it->first.second;std::vector<std::pair<int,int>> run_;for(int x=x0;it!=cols.end()&&it->first.first==b&&it->first.second==x;++it,x++)run_.push_back(it->second);
    const int n=(int)run_.size()*16;std::vector<int> raw(n,-1);std::vector<int> known;std::vector<u8> far_(n,0);int f=0;
    for(int i=0;i<n;i++){int x=x0+i/16,a=run_[i/16].first,y=run_[i/16].second;if(frontRows[b*W+x])f=frontRows[b*W+x];
      {auto&t=topOf[a*W+x];bool found=false;int r=0,lim=trim[a*W+x]+14;while(r<lim&&r<(b-a+1)*16&&gone(x*16+i%16,a*16+r))r++;far_[i]=r>=lim;if(!(grid[a*W+x]>>10&3)||trim[a*W+x]){int e=0;while(e<16){const u32 c=at(x*16+i%16,a*16+e);if(c==LINE||c==0x5a5a73||c==0x52526b||c==SHADE)break;e++;}if(e<=trim[a*W+x]+(grid[a*W+x]>>10&3?1:15)&&e<16){r=e;found=true;}}/* one can walk behind the roof: whatever lies above its outline is what is seen there, a shore or a tuft */{const u32 c=r<lim?at(x*16+i%16,a*16+r):0,u=r&&r<lim?at(x*16+i%16,a*16+r-1):0;if(!found&&c!=LINE&&c!=SHADE&&c!=0x5a5a73&&u!=SHADE)r=lim;/* a roof begins with its outline */}t[i%16]=(u8)(found?r:std::max<int>(trim[a*W+x],r<lim?r:0));for(int q=0;q<t[i%16];q++)may[(size_t)(a*16+q)*PWX+x*16+i%16]=1;}
      if(y!=b||pb[b*W+x]>=0)continue;int c=0;while(c<40&&c<(b-a+1)*16&&gone(x*16+i%16,b*16+15-c))c++;raw[i]=c;}
    // a column with nothing but shadow up to its middle says nothing about where the roof ends: it ends where the one beside it does
    for(int s=0;s<2;s++)for(int i=0;i<4&&i<n-1;i++){const int j=s?n-1-i:i;if(!far_[j])continue;int e=j;while(e>=0&&e<n&&far_[e])e+=s?-1:1;if(e>=0&&e<n&&std::abs(e-j)<=4)topOf[run_[j/16].first*W+x0+j/16][j%16]=(u8)std::min(250,topOf[run_[e/16].first*W+x0+e/16][e%16]+(run_[j/16].first==run_[e/16].first?0:0));}
    {std::vector<int> t(n);for(int i=0;i<n;i++)t[i]=topOf[run_[i/16].first*W+x0+i/16][i%16];
      for(int i=0;i<n;i++)if(!t[i]){int l=i,h=i;while(l>=0&&i-l<9&&!t[l])l--;while(h<n&&h-i<9&&!t[h])h++;if(l<0||h>=n||!t[l]||!t[h]||run_[l/16].first!=run_[i/16].first||run_[h/16].first!=run_[i/16].first||std::abs(t[l]-t[h])>2)continue;const int g=std::min(t[l],t[h]);bool all=true;for(int q=0;q<g-1;q++){const u32 c=at(x0*16+i,run_[i/16].first*16+q);all&=gone(x0*16+i,run_[i/16].first*16+q)||c==SHADE;}if(!all)continue;auto&T=topOf[run_[i/16].first*W+x0+i/16][i%16];T=(u8)g;for(int q=0;q<g;q++)may[(size_t)(run_[i/16].first*16+q)*PWX+x0*16+i]=1;}}
    for(int c:raw)if(c>=0&&c<=13)known.push_back(c);int c0=0;if(known.size()){std::nth_element(known.begin(),known.begin()+known.size()/2,known.end());c0=known[known.size()/2];if(c0>(f?13:6))c0=0;}
    const int cap=c0+13;std::vector<int> v(n);std::vector<float> C(n+1,(float)c0);for(int i=0;i<n;i++)v[i]=raw[i]>cap?-2:std::max(raw[i],c0);
    int in[2]={0,0};while(in[0]<n&&v[in[0]]==-2)in[0]++;while(in[1]<n&&v[n-1-in[1]]==-2)in[1]++;bool own=true;bool next[2];for(int s=0;s<2;s++){const int nx=s?x0+(int)run_.size():x0-1;next[s]=house(nx,b)||house(nx,b-1);if(in[s]>5){in[s]=0;own=false;}if(next[s])in[s]=0;/* wall to wall with another house: no slit between them, light would never reach its bottom */}
    for(int i=0;i<n;i++)if(v[i]==-2){int l=i,r=i;while(l>=0&&v[l]==-2)l--;while(r<n&&v[r]==-2)r++;const int big=std::max(l>=0?v[l]:c0,r<n?v[r]:c0);v[i]=r-l>8?c0:big;if(r-l<=8)for(int q=l+1;q<r;q++)v[q]=big;i=r-1;if(r>=n)break;}
    // from the highest point of the foot down to the usual line on both sides: one plane, not a stair of dots
    auto down=[&](int p,int s){int j=p;while(j>=0&&j<n&&v[j]>c0){int q=j+s;if(q>=0&&q<n&&v[q]>v[j]+1)return 0;j+=s;}return (j<0||j>=n)?0:std::abs(j-p);};
    auto edge=[&](int i){int dark=0,all=0;for(int r=std::max(0,v[i]);r<30&&r<(b-run_[i/16].first+1)*16;r++){const int X=x0*16+i,Y=b*16+15-r;const u32 c=at(X,Y);all++;dark+=gone(X,Y)||c==LINE||c==SHADE||c==0x5a5a73;}return all>4&&dark*4>=all*3;};   // a house ends in an outline from the ground up: a flower box or a sign before it does not
    for(int i=0;i<n;i++){if(v[i]<c0+3)continue;int e=i;while(e+1<n&&v[e+1]==v[i])e++;if((i&&v[i-1]>v[i])||(e+1<n&&v[e+1]>v[i])){i=e;continue;}const int R=down(e,1),L=down(i,-1);
      if((R>=3||L>=3)&&(R||e==n-1)&&(L||i==0)&&(edge(i)||edge(e)||(i&&edge(i-1))||(e+1<n&&edge(e+1)))){const float top=v[i]+.5f;if(R>=2)for(int q=e;q<=e+R;q++)C[q]=std::max(C[q],c0+(top-c0)*(e+R-q)/R);if(L>=2)for(int q=i+1;q>=i+1-L;q--)C[q]=std::max(C[q],c0+(top-c0)*(q-(i+1-L))/L);for(int q=i;q<=e+1;q++)C[q]=std::max(C[q],top);}
      i=e;}
    {float up=0;for(int i=0;i<n;i++){const float mid=(C[i]+C[i+1])*.5f;if(mid>c0+.2f)up=std::max(up,std::min(1.5f,v[i]-mid));}for(float&q:C)if(q>c0+.2f)q+=up;}
    // an entrance that stands out before such a front (the arenas): it comes forward by the rows its foot lies lower
    if(f)for(int i=0;i<n;i++){if(raw[i]<0||raw[i]>=c0-2)continue;int e=i;while(e+1<n&&raw[e+1]>=0&&raw[e+1]<c0-2)e++;if(e-i>=11){for(int q=i+1;q<=e;q++)C[q]=(raw[q-1]+raw[q])*.5f;}i=e;}
    // a door set back between two bays, and a part of the wall whose foot ends higher in its square than the others: they stand further back by those rows
    if(f)for(int w=0;w<(int)run_.size();w++){std::vector<int> r_(raw.begin()+w*16,raw.begin()+w*16+16);std::nth_element(r_.begin(),r_.begin()+8,r_.end());const int m_=r_[8];if(m_<=c0+2||m_>c0+12)continue;int same=0;for(int q=0;q<16;q++)same+=std::abs(raw[w*16+q]-m_)<2;if(same>=(wallRows(grid[b*W+x0+w]&0x3ff)?9:14))for(int q=w?1:0;q<=(w+1<(int)run_.size()?15:16);q++)C[w*16+q]=(float)m_;}
    // the same ground goes on under the foot of the whole front, except before a door
    for(int w=0;w<(int)run_.size();w++){const int j=b*W+x0+w;if(k[j]!=BLOCK||soilOf.count(j)||!(grid[j]>>10&3))continue;for(int q=1;q<8&&!soilOf.count(j);q++)for(int s:{-1,1}){const int u=w+s*q;if(u>=0&&u<(int)run_.size()&&bare.count(b*W+x0+u)){soilOf[j]=soilOf[b*W+x0+u];break;}}}
    // the shadow beside a wall runs along it: a line of the same grey that only crosses the edge (a beam that joins it) stays
    for(int s=0;s<2;s++){if(next[s])continue;const int rows=(b-run_[s?run_.size()-1:0].first+1)*16;std::vector<int> l(rows,0),low(rows,0),o(rows,0);auto X=[&](int q){return x0*16+(s?n-1-q:q);};for(int r=0;r<rows;r++)while(l[r]<5&&l[r]<n&&gone(X(l[r]),b*16+15-r))l[r]++;
      for(int r=0;r+6<=rows;r++)low[r]=*std::min_element(l.begin()+r,l.begin()+r+6);for(int r=0;r<rows;r++)for(int q=std::max(0,r-5);q<=r;q++)o[r]=std::max(o[r],low[q]);for(int r=0;r<rows;r++)for(int q=0;q<o[r];q++)may[(size_t)(b*16+15-r)*PWX+X(q)]=1;}
    for(int i=0;i<n;i++){const int top=C[i]>c0+.2f||C[i+1]>c0+.2f?std::min(40,(int)C[i]+3):0;for(int q=0;q<top;q++)may[(size_t)(b*16+15-q)*PWX+x0*16+i]=1;}
    if(getenv("HD_TOPS")){for(int w=0;w<n/16;w++)printf("soil %d %d %x\n",x0-EXT+w,b-EXT,soilOf.count(b*W+x0+w)?soilOf[b*W+x0+w]:0);}
    if(getenv("HD_TOPS")){printf("house %d %d c0 %d in %d %d trim %d top",x0-EXT,b-EXT,c0,in[0],in[1],trim[run_[0].first*W+x0]);for(int i=0;i<n;i++)printf(" %d%s",topOf[run_[i/16].first*W+x0+i/16][i%16],far_[i]?"f":"");printf("\n   foot");for(int i=0;i<n;i++)printf(" %d/%.1f",raw[i],C[i]);printf("\n");}
    // Where does the roof begin? A dark line that runs along nearly the whole house near the height of the front. Below it the wall steps back (houseWall).
    if(looks(L_HOUSE)&&run_.size()>3&&pb[b*W+x0]<0){auto dot_=[&](int i,int r){return at(x0*16+i,b*16+15-r);};auto dark=[&](int i,int r){const u32 c=dot_(i,r);return c==LINE||(std::max({c>>16,c>>8&255,c&255})<0x70);};auto same_=[&](int i,int r){/* a blue roof is even for a long way, glass has a frame */const u32 c=dot_(i,r);int run=1;for(int s:{-1,1})for(int q=1;q<22;q++){const int j=i+s*q;if(j<0||j>=n)break;const u32 e=dot_(j,r);if((int)(e&255)<130||(int)(e&255)-(int)(e>>16)<16)break;run++;}(void)c;return run>19;};auto jump=[&](int i,int r){const u32 c=dot_(i,r-1),e=dot_(i,r+2);int d=0;for(int q=0;q<24;q+=8)d+=std::abs((int)(c>>q&255)-(int)(e>>q&255));return d>110;};int best=0,most=0;int panes=0;/* no window may lie above the edge of a roof */for(int r=22;r<=96;r++){int g=0;for(int i=2;i<n-2;i++)if(r<(b-run_[i/16].first+1)*16){const u32 c=dot_(i,r);const int R_=c>>16,G_=c>>8&255,B_=c&255;g+=B_>148&&B_-R_>40&&G_>R_+10&&!same_(i,r);}if(g>=6)panes=r;}
      for(int r=std::max(22,panes+1);r<=39;r++){int hit=0,all=0;for(int i=2;i<n-2;i++){const int q=(int)std::lround((C[i]+C[i+1])*.5f)+r;if(q+2>=(b-run_[i/16].first+1)*16)continue;all++;hit+=((dark(i,q)||dark(i,q+1))&&!dark(i,q+3))||jump(i,q);}if(all*10>=n*6&&hit*100>all*62&&hit*100/all-std::abs(r-31)>most){most=hit*100/all-std::abs(r-31);best=r;}}
      {int g=0,all=0;long warm=0;for(int r=36;r<96;r++)for(int i=2;i<n-2;i++)if(r<(b-run_[i/16].first+1)*16){all++;const u32 c=dot_(i,r);const int R_=c>>16,B_=c&255;g+=B_>150&&B_-R_>40;warm+=R_-B_;}if(all&&warm>30L*all)for(size_t w=0;w<run_.size();w++)warmRoof.insert(b*W+x0+(int)w);/* tiles, not a flat roof of concrete */if(g*4>all)for(size_t w=0;w<run_.size();w++)blueRoof.insert(b*W+x0+(int)w);}
      /* cut corners and flat roofs keep the edge they are drawn with */if(best&&getenv("HD_TOPS"))printf("why %d %d warm %d corner %d\n",x0-EXT,b-EXT,(int)warmRoof.count(b*W+x0),(int)(std::max(C[0],C[n])-c0));if(std::max(C[0],C[n])>c0+4)best=0;
      if(best)for(size_t w=0;w<run_.size();w++)eaveOf[b*W+x0+(int)w]=best;if(getenv("HD_TOPS"))printf("eave %d %d wide %d row %d share %d\n",x0-EXT,b-EXT,(int)run_.size(),best,most);}
    if(const char*D_=getenv("HD_DUMP")){char f_[300];snprintf(f_,300,"%s_%d_%d_w%d_h%d_c%d_f%d_s%d_p%d.ppm",D_,x0-EXT,b-EXT,(int)run_.size(),b-run_[0].first+1,c0,f,trim[run_[0].first*W+x0],pb[b*W+x0]);if(FILE*q=fopen(f_,"wb")){const int h=(b-run_[0].first+1)*16;fprintf(q,"P6 %d %d 255\n",n,h);for(int r=0;r<h;r++)for(int i=0;i<n;i++){u32 c=at(x0*16+i,run_[0].first*16+r);if(gone(x0*16+i,run_[0].first*16+r))c=0xff00ff;fputc(c>>16,q);fputc(c>>8&255,q);fputc(c&255,q);}fclose(q);}}
    if(looks(L_MODEL)&&pb[b*W+x0]<0)for(size_t g=0;g<run_.size();){size_t e=g;while(e<run_.size()&&run_[e].first==run_[g].first)e++;const int top_=run_[g].first,i0=(int)g*16,i1=(int)e*16;   // houses that stand wall to wall end where the height changes
      if(e-g>2){std::vector<int> t;for(int i=i0;i<i1;i++)t.push_back(topOf[top_*W+x0+i/16][i%16]);std::nth_element(t.begin(),t.begin()+t.size()/2,t.end());auto cut=[&](int l,int r){return std::max(C[i0+l],C[i0+r])>c0+4||c0>=7;};
        planHomes(x0+(int)g,b,top_,(int)(e-g),(float)c0,cut,std::min(t[t.size()/2],(b-top_+1)*16-40),[&](int i,int r){return at(x0*16+i0+i,b*16+15-r);});}g=e;}
    for(size_t w=0;w<run_.size();w++){Side s;for(int q=0;q<=16;q++)s.C[q]=C[w*16+q];s.c0=(float)c0;s.in[0]=w?0:in[0];s.in[1]=w+1<run_.size()?0:in[1];s.own=own;s.next[0]=next[0]&&!w;s.next[1]=next[1]&&w+1==run_.size();sideOf[b*W+x0+(int)w]=s;}
  }
  // only at the ends of a house, in its cut corners and above its roof dots are left out: a wall in the middle may have the colours of the ground.
  // One drawing serves many houses: its dots stay as soon as one house needs them. Where whole columns at the end of this house are shadow, this house's wall is simply built that much narrower (barOf)
  barOf.clear();{std::set<int> seen;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(house(x,y)){int m=grid[y*W+x]&0x3ff;std::array<u16,16> b{};for(int r=0;r<16;r++)for(int q=0;q<16;q++)if(gone(x*16+q,y*16+r)&&may[(size_t)(y*16+r)*PWX+x*16+q])b[r]|=1<<q;if(seen.insert(m).second)shedOf[m]=b;else{auto&o=shedOf[m];for(int r=0;r<16;r++)o[r]&=b[r];}
      u16 all=0xffff;for(u16 v:b)all&=v;int l=0,r=0;while(l<5&&(all>>l&1))l++;while(r<5&&(all>>(15-r)&1))r++;if(l||r)barOf[y*W+x]={l,r};}}
}
// A plain block of one colour, seen from the front, above and both sides.
static void block(Mesh&o,V3 lo,V3 hi,V3 col){auto side=[&](V3 a,V3 b,V3 c,V3 d,float s){size_t f=o.size();quad(o,a,b,c,d,{0,0,0,0},1);for(;f<o.size();f++){o[f].c[0]=col.x*s;o[f].c[1]=col.y*s;o[f].c[2]=col.z*s;}};
  side({lo.x,lo.y,hi.z},{hi.x,lo.y,hi.z},{hi.x,hi.y,hi.z},{lo.x,hi.y,hi.z},1);side({lo.x,hi.y,hi.z},{hi.x,hi.y,hi.z},{hi.x,hi.y,lo.z},{lo.x,hi.y,lo.z},1.08f);side({lo.x,lo.y,lo.z},{lo.x,lo.y,hi.z},{lo.x,hi.y,hi.z},{lo.x,hi.y,lo.z},.9f);side({hi.x,lo.y,hi.z},{hi.x,lo.y,lo.z},{hi.x,hi.y,lo.z},{hi.x,hi.y,hi.z},.8f);}
// The edge of a roof reaches out over the wall and has a thickness: it takes the rows of the drawing from its lower line upwards, so its colours are the house's own.
// Small houses with a plain front also get a chimney.
template<class HF> void eave(Mesh&o,int x,int b,int a,const Side&S,const std::array<u8,16>&T,const HF&H_,int F){
  const auto it=eaveOf.find(b*W+x);if(it==eaveOf.end()||!it->second)return;const int R=it->second,len=b-a+1;const float X=x-EXT,Z=b-EXT+1.f,D=looks(L_DRAMA)?.36f:.19f;const int THICK=looks(L_DRAMA)?6:4;
  auto touches=[&](int c){if(c>=0&&c<W)for(int r=a;r<=b;r++)if(k[r*W+c]==BLOCK)return true;return false;};/* another house stands right beside it */
  auto high=[&](float c,float r){return r<=c+F?(r-c)*H_(c+F)/F:H_(r);};auto back=[&](float c,float r){return r<=c+F?c:r-F;};
  auto uvAt=[&](float c0_,float c1_,float r0,float r1){const int row=(int)std::floor(r0/16+.001f),m=grid[std::max(a,b-row)*W+x]&0x3ff;UV f=cellUV(m,1),t;t.u0=f.u0+(c0_+.02f)/AW;t.u1=f.u0+(c1_-.02f)/AW;const float hi=row*16+16.f;t.v1=f.v0+(hi-r0-.1f)/AH;t.v0=f.v0+(hi-std::min(r1,hi)+.1f)/AH;return t;};
  for(int q=S.in[0];q<16-S.in[1];){int e=q+1;while(e<16-S.in[1]&&S.C[e]==S.C[q]&&S.C[e+1]==S.C[q])e++;const float cl=S.C[q],cr=S.C[e],rl=cl+R,rr=cr+R;if(rl+THICK>=len*16-T[q]){q=e;continue;}
    const bool first=q==S.in[0]&&S.C[0]==S.c0&&!S.next[0]&&!touches(x-1),last=e==16-S.in[1]&&S.C[16]==S.c0&&!S.next[1]&&!touches(x+1);const float xl=X+q/16.f-(first?.10f:0),xr=X+e/16.f+(last?.10f:0);
    const float yl=high(cl,rl),yr=high(cr,rr),hl=high(cl,rl+THICK)+.01f,hr=high(cr,rr+THICK)+.01f,zl=Z-back(cl,rl)/16+D,zr=Z-back(cr,rr)/16+D,bl=Z-back(cl,rl+THICK)/16,br=Z-back(cr,rr+THICK)/16;
    quad(o,{xl,yl,zl},{xr,yr,zr},{xr,hr,zr},{xl,hl,zl},uvAt(q,e,rl,rl+2),0);quad(o,{xl,hl,zl},{xr,hr,zr},{xr,hr,br},{xl,hl,bl},uvAt(q,e,rl+2,rl+THICK+1),0);quad(o,{xl,yl,bl},{xr,yr,br},{xr,yr,zr},{xl,yl,zl},uvAt(q,e,rl,rl+1),0,.4f);
    if(first)quad(o,{xl,yl,bl},{xl,yl,zl},{xl,hl,zl},{xl,hl,bl},uvAt(q,q+1,rl+1,rl+THICK),0,.8f);if(last)quad(o,{xr,yr,zr},{xr,yr,br},{xr,hr,br},{xr,hr,zr},uvAt(e-1,e,rl+1,rl+THICK),0,.8f);q=e;}
  // along both ends the roof reaches out as well
  for(int s=0;s<2;s++){const int nx=s?x+1:x-1;if(S.next[s]||S.in[s]||S.C[s?16:0]!=S.c0||touches(nx))continue;const float x0=X+s,x1=x0+(s?.10f:-.10f);const int c=s?15:0;const float end=len*16-T[c];
    for(float r=S.c0+std::max(R+THICK,F);r<end-.5f;){const float n=std::min(end,(std::floor(r/16+.001f)+1)*16);const float y0=H_(r)+.012f,y1=H_(n)+.012f,z0=Z-(r-F)/16,z1=Z-(n-F)/16;UV t=uvAt(s?14:0,s?16:2,r,n);if(s){quad(o,{x0-.02f,y0,z0},{x1,y0,z0},{x1,y1,z1},{x0-.02f,y1,z1},t,0);quad(o,{x1,y0-.13f,z0},{x1,y1-.13f,z1},{x1,y1,z1},{x1,y0,z0},t,0,.75f);}else{quad(o,{x1,y0,z0},{x0+.02f,y0,z0},{x0+.02f,y1,z1},{x1,y1,z1},t,0);quad(o,{x1,y1-.13f,z1},{x1,y0-.13f,z0},{x1,y0,z0},{x1,y1,z1},t,0,.75f);}
      quad(o,{std::min(x0,x1),y0-.13f,z0},{std::max(x0,x1),y0-.13f,z0},{std::max(x0,x1),y0,z0},{std::min(x0,x1),y0,z0},t,0,.9f);r=n;}}
  // the chimney
  int l=x,r=x;while(l>0&&eaveOf.count(b*W+l-1))l--;while(r<W-1&&eaveOf.count(b*W+r+1))r++;const int wide=r-l+1;if(wide<4||wide>6||x!=r-1||len<4||frontRows[b*W+x]||!warmRoof.count(b*W+x))return;for(int c=l;c<=r;c++){auto q=sideOf.find(b*W+c);if(q==sideOf.end())return;for(float v:q->second.C)if(v!=q->second.c0)return;}
  const float row=F+S.c0+(len*16-F)*.52f,y=H_(row),z=Z-(row-F)/16;const V3 brick{.70f,.42f,.33f},stone{.86f,.82f,.76f};block(o,{X+.30f,y-.35f,z-.21f},{X+.72f,y+.50f,z+.21f},brick);block(o,{X+.24f,y+.50f,z-.27f},{X+.78f,y+.62f,z+.27f},stone);block(o,{X+.38f,y+.60f,z-.13f},{X+.64f,y+.625f,z+.13f},{.10f,.08f,.09f});
}
// How far a place on the ground is from the nearest wall, for the soft shade where the two meet.
float fromWall(float px,float pz,int x,int y){float best=9;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){const int X=x+a,Y=y+b;if(X<0||Y<0||X>=W||Y>=H||k[Y*W+X]!=BLOCK)continue;{int a_,b_;erun(X,Y,a_,b_);if(b_-a_<2||Y<a_+2)continue;}/* the rear of a house lies two squares further forward than the drawing of its roof */const auto q=sideOf.find(Y*W+X);const float front=Y+1-(q==sideOf.end()?0:q->second.c0/16);const float dx=std::max({0.f,X-px,px-X-1}),dz=std::max({0.f,Y-pz,pz-front});best=std::min(best,std::sqrt(dx*dx+dz*dz));}return best;}
// One column of squares of a house, the part that this square (y) draws: its share of the front, of the roof, and at the foot the sides and the rear.
void houseWall(Mesh& o,int x,int y,int a,int b,int m,bool foot,bool skin=true){
  if(homeOf.size()){const auto h=homeOf.find(b*W+x);if(h!=homeOf.end()){if(foot&&homes[h->second].x==x){const Home&q=homes[h->second];if(q.style!=9){buildHome(o,q);if(looks(L_DECOR))dressHome(o,q);}}return;}}
  auto q0=sideOf.find(b*W+x);if(q0==sideOf.end())return;const Side&S=q0->second;const auto tt=topOf.find(a*W+x);if(tt==topOf.end())return;const auto&T=tt->second;const float X=x-EXT,Z=b-EXT+1.f;const int len=b-a+1,F=std::min(2,len)*16,lo=(b-y)*16,hi=lo+16;const float slope=.38f;const UV full=cellUV(m,1);
  auto H1=[&](float r){return F/16.f+slope*std::min(std::max(0.f,(r-F-S.c0)/16),3.2f);};auto H_=[&](float r){const float k=std::floor(r/16+.0001f)*16,t=(r-k)/16;return k<F+S.c0?H1(r):H1(k)*(1-t)+H1(k+16)*t;};   // the height of the roof at row r of the drawing, counted from the foot
  auto v4=[&](float x0,float x1,const float*yy,const float*zz,const float*rr,float kind,float shade=1){   // bottom left, bottom right, top right, top left; rr: the rows of the drawing there
    V3 p[4]={{X+x0/16,yy[0],Z-zz[0]/16},{X+x1/16,yy[1],Z-zz[1]/16},{X+x1/16,yy[2],Z-zz[2]/16},{X+x0/16,yy[3],Z-zz[3]/16}};V3 n=norm(cross(p[1]-p[0],p[2]-p[0])+cross(p[2]-p[0],p[3]-p[0]));if(kind>4&&zz[0]!=zz[1])/* a cut corner that looks away from the sun, or stands close to the next house: the drawing already has its shade, it must not turn black */shade*=1+(n.x>0?.75f:S.next[0]?.6f:0)*std::min(1.f,std::fabs(n.x)*1.42f);const float e=.02f,us[4]={x0+e,x1-e,x1-e,x0+e};Vtx q[4];
    for(int i=0;i<4;i++){float r=std::min(std::max(rr[i],lo+.1f),hi-.1f);q[i]={{p[i].x,p[i].y,p[i].z},{n.x,n.y,n.z},{full.u0+us[i]/AW,full.v0+(hi-r)/AH},{shade,shade,shade,kind}};}for(int i:{0,1,2,0,2,3})o.push_back(q[i]);};
  const auto bar=barOf.find(y*W+x);const int q0_=bar==barOf.end()?0:bar->second.first,q1_=bar==barOf.end()?16:16-bar->second.second;
  // a blue roof is no window: whole rows of glass colour from edge to edge get no glint (5.3 instead of 5)
  int wide_=0;if(looks(L_HOUSE))for(int r=0;r<16;r++){int n=0;for(int q=0;q<16;q++)n+=glassDot(cellPx(m,q,r));wide_+=n==16;}const float pane5=wide_>=5?5.3f:5.f;
  if(skin)for(int q=q0_;q<q1_;){int e=q+1;auto even=[&](int c){return S.C[c]==S.C[c+1];};while(e<q1_&&even(q)&&even(e)&&S.C[e]==S.C[q]&&T[e]==T[q])e++;
    const float cl=S.C[q],cr=S.C[e];const float end=len*16-T[q];
    // the front
    {const float l=lo,h=hi,m_=std::max(end,(float)F),ll=std::max(cl,l),lr=std::max(cr,l),hl=std::min({cl+F,h,m_}),hr=std::min({cr+F,h,m_});if(hl>ll||hr>lr){const float tl=H_(cl+F)/F,tr=H_(cr+F)/F,b0=std::min(ll,hl),b1=std::min(lr,hr);const float yy[4]={(b0-cl)*tl,(b1-cr)*tr,(hr-cr)*tr,(hl-cl)*tl},zz[4]={cl,cr,cr,cl},rr[4]={b0,b1,hr,hl};/* what lies above the edge of the roof is roof: no glass there */const auto ev=eaveOf.find(b*W+x);const float R_=ev!=eaveOf.end()&&ev->second?ev->second+2.f:blueRoof.count(b*W+x)?23.f:999;const float roofKind=blueRoof.count(b*W+x)?5.3f:0.f;const float s0=(b0-cl),s1=(hl-cl);if(R_>s0&&R_<s1&&cl==cr&&b0==b1&&hl==hr){const float ym=R_*tl,rm=R_+cl;const float y1[4]={yy[0],yy[1],ym,ym},r1[4]={b0,b1,rm,rm},y2[4]={ym,ym,yy[2],yy[3]},r2[4]={rm,rm,hr,hl};v4(q,e,y1,zz,r1,pane5);v4(q,e,y2,zz,r2,roofKind);}else v4(q,e,yy,zz,rr,R_<=s0?roofKind:pane5);}}
    // the roof
    {const float fl=std::max(cl+F,(float)lo),fr=std::max(cr+F,(float)lo),top=std::min(end,(float)hi);if(top>fl||top>fr){auto piece=[&](float bl,float br,float tl,float tr){const float yy[4]={H_(bl),H_(br),H_(tr),H_(tl)},zz[4]={bl-F,br-F,tr-F,tl-F},rr[4]={bl,br,tr,tl};v4(q,e,yy,zz,rr,0);};
      const float bl=std::min(fl,top),br=std::min(fr,top),knee=S.c0+F;if(knee>std::min(bl,br)&&knee<top){piece(bl,br,std::max(bl,knee),std::max(br,knee));piece(std::max(bl,knee),std::max(br,knee),top,top);}else piece(bl,br,top,top);}}
    q=e;}
  if(!foot)return;
  const bool open=!(grid[a*W+x]>>10&3);const int ref=frontRows[b*W+x]&&k[(b-1)*W+x]==BLOCK?grid[(b-1)*W+x]&0x3ff:m;auto rear=[&](int q){return std::max(4.f,std::min(len*16-F-(float)T[q],open?len*16-F-8.8f:999.f));};
  for(int s=0;s<2;s++){int nx=s?x+1:x-1,na=0,nb=-1;if(nx>=0&&nx<W&&k[b*W+nx]==BLOCK)erun(nx,b,na,nb);if(nb==b&&nb-na==b-a)continue;if(sunk[y*W+x]>=0&&nx>=0&&nx<W&&k[y*W+nx]==BLOCK&&sunk[y*W+nx]==sunk[y*W+x])continue;
    const int in=S.in[s],q=s?15-in:in;const float sx=s?X+1-std::max(in,1)/16.f:X+std::max(in,1)/16.f,z0=S.C[s?16-in:in],z1=rear(q);UV t;{const auto sh=shedOf.find(ref);int c=s?12:3,r=5;if(sh!=shedOf.end())while(c>0&&c<15&&(sh->second[r]>>c&1))c+=s?-1:1;t.u0=((ref%32)*16+c+.5f)/AW;t.u1=t.u0+.01f/AW;t.v0=t.v1=((ref/32)*16+512+r+.5f)/AH;}
    for(float z=z0;z<z1-.01f;){const float e=std::min(z1,(std::floor(z/16+.001f)+1)*16);V3 p0{sx,0,Z-z/16},p1{sx,0,Z-e/16},p2{sx,H_(e+F)-.03f,Z-e/16},p3{sx,H_(z+F)-.03f,Z-z/16};const float sh=S.next[s]?1.25f:.8f;if(s)quad(o,p0,p1,p2,p3,t,0,sh);else quad(o,p1,p0,p3,p2,t,0,sh);z=e;}}
  if(looks(L_HOUSE))eave(o,x,b,a,S,T,H_,F);
  UV t=cellUV(ref,1);t.u0=((ref%32)*16+8)/AW;t.u1=t.u0+.01f/AW;t.v0=t.v1=((ref/32)*16+512+5.5f)/AH;
  for(int q=S.in[0];q<16-S.in[1];){int e=q+1;while(e<16-S.in[1]&&T[e]==T[q])e++;const float d=rear(q),h=H_(d+F)-.06f,z=Z-d/16;quad(o,{X+e/16.f,0,z},{X+q/16.f,0,z},{X+q/16.f,h,z},{X+e/16.f,h,z},t,0,.6f);q=e;}
}

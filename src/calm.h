// ---------- a calm picture while the camera moves ----------
// Fine things (the lines of a roof, flowers, blades of grass) are thinner than a dot of the picture. While the camera moves they fall between the dots and flash on and off.
// So every picture looks at the world from a place shifted by a part of a dot, and is mixed with the pictures before it: each place of the world is found again where it was seen last.
// People and creatures are pictures made of dots: they are neither shifted nor mixed, and stay as sharp as they are.
static const char* CALMFS = R"(in vec2 uv;uniform sampler2D a,old,aot;uniform float crease;uniform mat4 now,was;uniform vec4 pj;uniform vec2 tilt;uniform float time,roll;uniform int steps;uniform vec3 eye,vx,vy,vz;uniform vec2 jit;uniform float keep,room,slack;out vec4 o;
vec3 low(vec3 c){return c/(1.+max(c.r,max(c.g,c.b)));}   // bright dots count less, or one spark would outshine all pictures before it
vec3 hard(vec3 c){return c/max(1.-max(c.r,max(c.g,c.b)),.001);}
// what a polished floor or the water mirrors: along the reflected line of sight until something stands in the way. tilt: up, seen from the camera
vec3 P(vec2 u){float z=ld(u);return vec3((u*2.-1.+pj.zw)*z/pj.xy,-z);}
// a hit: the line is behind the thing seen there or only just before it . Never the water or the floor itself, never a figure
bool hits(vec3 q,out vec2 u){u=((q.xy*pj.xy)/-q.z-pj.zw)*.5+.5;float g=-q.z-ld(u);return g>.02&&g<.45&&textureLod(a,u,0.).a<1.5&&texelFetch(a,ivec2(u*vec2(textureSize(a,0))),0).a>.5;}
vec4 mirror(vec3 p,vec3 n,float reach,float r0){vec3 r=reflect(normalize(p),n);float was_=0.;vec2 u;for(int i=0;i<steps;i++){float t=reach*(float(i)+r0+.35)/float(steps);t*=.35+.65*t/reach;bool h=hits(p+r*t,u);if(u.x<0.||u.x>1.||u.y<0.||u.y>1.)break;
 if(h){vec2 v;float m;for(int k=0;k<4;k++){m=.5*(was_+t);if(hits(p+r*m,v)){t=m;u=v;}else was_=m;}return vec4(min(textureLod(a,u,0.).rgb,vec3(3)),1.-t/reach);}was_=t;}return vec4(0);}
// people and creatures are flat cards that always face the sight, a line of sight runs along them and hits only every second dot (a comb). Their mirror picture is the card itself, turned over at the feet.
// fig: the feet in the picture, half the width, how far away
uniform vec4 fig[12];uniform int figN;
vec4 figure(float wave){float tall=pj.y/pj.x;for(int i=0;i<figN;i++){vec4 f_=fig[i];vec2 v=vec2(uv.x+wave,2.*f_.y-uv.y);float up=(v.y-f_.y)/(f_.z*tall*2.6);if(up<0.||up>1.||abs(v.x-f_.x)>f_.z||v.y>1.)continue;
 if(texelFetch(a,ivec2(v*vec2(textureSize(a,0))),0).a>.25||abs(ld(v)-f_.w)>1.4)continue;vec4 q=textureLod(a,v,0.);return vec4(min(q.rgb,vec3(3)),(1.-min(q.a,1.))*(1.-.55*up));}return vec4(0);}
vec4 sharp(vec2 u,vec2 k){   // the old picture between its dots, without growing softer every time (Catmull-Rom in five looks)
 vec2 p=u*k,c=floor(p-.5)+.5,t=p-c,w0=t*(-.5+t*(1.-.5*t)),w1=1.+t*t*(-2.5+1.5*t),w2=t*(.5+t*(2.-1.5*t)),w3=t*t*(-.5+.5*t),w=w1+w2;
 vec2 m=(c+w2/w)/k,l=(c-1.)/k,h=(c+2.)/k;
 vec4 s=texture(old,m)*w.x*w.y;float q=w.x*w.y;
 s+=texture(old,vec2(m.x,l.y))*w.x*w0.y+texture(old,vec2(l.x,m.y))*w0.x*w.y+texture(old,vec2(h.x,m.y))*w3.x*w.y+texture(old,vec2(m.x,h.y))*w.x*w3.y;
 q+=w.x*w0.y+w0.x*w.y+w3.x*w.y+w.x*w3.y;return s/q;}
void main(){ivec2 at=ivec2(gl_FragCoord.xy);vec4 c=texelFetch(a,at,0);
 // the dark of corners comes in here, so that its grain is smoothed as well
 vec2 g=1./vec2(textureSize(aot,0));float ao=.25*(texture(aot,uv+g*vec2(.8,.8)).r+texture(aot,uv+g*vec2(-.8,.8)).r+texture(aot,uv+g*vec2(.8,-.8)).r+texture(aot,uv+g*vec2(-.8,-.8)).r);
 vec3 dark=mix(vec3(.20,.17,.26),vec3(1),mix(1.,ao,(1.-.6*abs(coc(ld(uv))))*crease));c.rgb*=dark;vec3 plain=c.rgb;
 if((look&144)>0&&c.a>1.5){vec3 p=P(uv),n_=normalize(vec3(0.,tilt));float r0=fract(52.98*fract(dot(gl_FragCoord.xy,vec2(.0671,.00584)))+roll);
  if(c.a>2.5){n_=normalize(n_+vec3(.014*sin(uv.y*120.+time*1.6+uv.x*9.),0.,.010*sin(uv.y*70.-time*1.2)));float much=(look&128)>0?.72:.42;vec4 q=mirror(p,n_,3.0,r0);c.rgb=mix(c.rgb,q.rgb*vec3(.62,.80,.95),much*smoothstep(0.,.6,q.a));q=figure(.0016*sin(uv.y*170.+time*1.9));c.rgb=mix(c.rgb,q.rgb*vec3(.62,.80,.95),.8*much*q.a);}
  else{vec4 q=mirror(p,n_,1.9,r0);c.rgb=mix(c.rgb,q.rgb,.30*smoothstep(0.,.8,q.a));q=figure(0.);c.rgb=mix(c.rgb,q.rgb,.26*q.a);}}
 if(keep<=0.||c.a<.5){o=c;return;}
 ivec2 end=textureSize(a,0)-1;vec3 m=vec3(0),s=vec3(0);float near=1.;
 for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ivec2 q=clamp(at+ivec2(x,y),ivec2(0),end);vec3 v=low(texelFetch(a,q,0).rgb*dark);m+=v;s+=v*v;if(x*y==0)near=min(near,texelFetch(dep,q,0).r);}
 m/=9.;s=sqrt(max(s/9.-m*m,0.));vec3 more=low(c.rgb)-low(plain);m+=more;s+=abs(more)*.5;
 float zz=near*2.-1.,z=2.*n*f/(f+n-zz*(f-n));vec2 r=(uv*2.-1.-jit+pj.zw)/pj.xy;vec3 w=eye+(vx*r.x+vy*r.y-vz)*z;   // the place in the world
 vec4 p1=now*vec4(w,1),p0=was*vec4(w,1);vec2 u=uv+(p0.xy/p0.w-p1.xy/p1.w)*.5;
 if(u.x<0.||u.y<0.||u.x>1.||u.y>1.){o=c;return;}
 vec4 h=sharp(u,vec2(end+1));vec3 v=low(max(h.rgb,0.));vec3 d=v-m,b=s*room+.002+m*(1.-dark)*slack /* the grain of the corners is no reason to forget */;float far=max(abs(d.x)/b.x,max(abs(d.y)/b.y,abs(d.z)/b.z));if(far>1.)v=m+d/far;   // what was there before but cannot be there now
 float k=keep;if(h.a<.8)k*=.6;   // somebody stood here
 o=vec4(hard(mix(low(c.rgb),v,k)),c.a);})";

static std::map<int, GLuint> calmP;   // one version for every look
static struct { GLuint tex[2] = {0, 0}, fb[2] = {0, 0}, over = 0; int at = 0, w = 0, h = 0, turn = 0; bool on = true, have = false; M4 vp; V3 eye{0, 0, 0}, org{0, 0, 0}; float jx = 0, jy = 0; } calm;
static void calmGL() { calmP.clear(); calm.w = calm.h = 0; calm.have = false; calm.tex[0] = calm.tex[1] = calm.over = 0; }
// the calm picture together with the depths of the scene, to draw the light and fire of a fight on it (they are quick, and would only smear)
static GLuint calmOver(GLuint dep) {
  if (!calm.over) calm.over = fbo(calm.tex[calm.at], dep);
  else { glBindFramebuffer(GL_FRAMEBUFFER, calm.over); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, calm.tex[calm.at], 0); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, dep, 0); }
  return calm.over;
}
void engineCalm(bool on) { if (getenv("HD_CALM")) on = atoi(getenv("HD_CALM")); calm.on = on; calm.have = false; }
static float halton(int i, int b) { float f = 1, r = 0; for (; i > 0; i /= b) { f /= b; r += f * (i % b); } return r; }
// the shift for the picture that comes now, in parts of the picture (-1..1)
static void calmBegin(bool use, int w, int h) {
  if (!calm.on || !use) { calm.jx = calm.jy = 0; calm.have = false; return; }
  calm.turn = calm.turn % 8 + 1; calm.jx = (halton(calm.turn, 2) - .5f) * 2 / w; calm.jy = (halton(calm.turn, 3) - .5f) * 2 / h;
}
static struct { float ft[48]; int n = 0; } figs;   // the feet of all figures of this picture: x, z, half the width
static void blit(GLuint p, GLuint target, int w, int h, float x0, float y0, float x1, float y1, bool over);
// the picture to go on with: the one just drawn, or that one made calm
static GLuint calmPicture(GLuint col, GLuint dep, GLuint ao, float crease, float focus, float dead, int w, int h, const M4& vp, const M4& pr, V3 eye, V3 foc, V3 org) {
  if (!calm.on || (calm.jx == 0 && calm.jy == 0)) return col;
  if (calm.w != w || calm.h != h) {
    for (int i = 0; i < 2; i++) { if (calm.tex[i]) { glDeleteTextures(1, &calm.tex[i]); glDeleteFramebuffers(1, &calm.fb[i]); } calm.tex[i] = tex(w, h, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, GL_LINEAR); calm.fb[i] = fbo(calm.tex[i], 0); }
    calm.w = w; calm.h = h; calm.have = false;
  }
  const V3 move{org.x - calm.org.x, 0, org.z - calm.org.z}, was = calm.eye - move;   // the area the hero stands in counts from its own corner
  const V3 step = eye - was; if (dot(step, step) > 9) calm.have = false;   // a jump of the camera
  M4 shift; for (int i = 0; i < 4; i++) shift.m[i * 5] = 1; shift.m[12] = move.x; shift.m[14] = move.z;
  const M4 old = mul(calm.vp, shift); float moved = 0; for (int i = 0; i < 16; i++) moved = std::max(moved, std::fabs(old.m[i] - vp.m[i])); const bool resting = moved < 1e-4f; /* nothing moves: the older pictures count for more */ const V3 f = norm(foc - eye), sd = norm(cross(f, {0, 1, 0})), up = cross(sd, f), bk = f * -1.f;
  GLuint& p = calmP[lookOn]; if (!p) p = prog(QVS, CALMFS, DEPTHFN, ("#define look " + std::to_string(lookOn) + "\n").c_str()); const int to = calm.at ^ 1; glUseProgram(p);
  glUniform1i(U(p, "a"), 0); glUniform1i(U(p, "dep"), 1); glUniform1i(U(p, "old"), 2); glUniform1i(U(p, "aot"), 3);
  glUniform1f(U(p, "crease"), crease); glUniform1f(U(p, "focus"), focus); glUniform1f(U(p, "dead"), dead); glUniform1f(U(p, "soft"), looks(L_BLUR) ? 1 : 0);
  glUniformMatrix4fv(U(p, "now"), 1, 0, vp.m); glUniformMatrix4fv(U(p, "was"), 1, 0, old.m); glUniform4f(U(p, "pj"), pr.m[0], pr.m[5], pr.m[8], pr.m[9]);
  glUniform3fv(U(p, "eye"), 1, &eye.x); glUniform3fv(U(p, "vx"), 1, &sd.x); glUniform3fv(U(p, "vy"), 1, &up.x); glUniform3fv(U(p, "vz"), 1, &bk.x);
  glUniform2f(U(p, "tilt"), std::sqrt(f.x * f.x + f.z * f.z), -f.y); glUniform1f(U(p, "time"), T); glUniform1f(U(p, "roll"), calm.turn * .618f); glUniform1i(U(p, "steps"), qual == 2 ? 14 : qual == 1 ? 8 : 4);
  { float q[48]; int n = 0; for (int i = 0; i < figs.n; i++) { const float x = figs.ft[i * 4], z = figs.ft[i * 4 + 1], cw = vp.m[3] * x + vp.m[11] * z + vp.m[15]; if (cw < .1f || figs.ft[i * 4 + 2] <= 0) continue;
      q[n * 4] = (vp.m[0] * x + vp.m[8] * z + vp.m[12]) / cw * .5f + .5f; q[n * 4 + 1] = (vp.m[1] * x + vp.m[9] * z + vp.m[13]) / cw * .5f + .5f; q[n * 4 + 2] = (figs.ft[i * 4 + 2] + .25f) * pr.m[0] / cw * .5f; q[n * 4 + 3] = cw; n++; }
    glUniform1i(U(p, "figN"), n); if (n) glUniform4fv(U(p, "fig"), n, q); }
  static const float wide = getenv("HD_ROOM") ? atof(getenv("HD_ROOM")) : 2.2f; glUniform1f(U(p, "room"), resting ? wide : 1.35f); static const float slack = getenv("HD_SLACK") ? atof(getenv("HD_SLACK")) : .5f; glUniform1f(U(p, "slack"), slack);
  glUniform2f(U(p, "jit"), calm.jx, calm.jy); glUniform1f(U(p, "keep"), calm.have ? resting ? .96f : .90f : 0.f);
  glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, ao); glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, calm.tex[calm.at]); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, dep); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, col);
  blit(p, calm.fb[to], w, h, -1, -1, 1, 1, false);
  calm.at = to; calm.vp = vp; calm.eye = eye; calm.org = org; calm.have = true;
  return calm.tex[to];
}

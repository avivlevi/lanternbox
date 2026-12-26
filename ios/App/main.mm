// Lanternbox: iPhone shell around the shared engine. The player picks their own game file; none is included.
#import <UIKit/UIKit.h>
#import <AVFoundation/AVFoundation.h>
#import <GameController/GameController.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <atomic>
#include <cmath>
#include "engine.h"
#include "settings.h"
enum{KA=1,KB=2,KSel=4,KStart=8,KRight=16,KLeft=32,KUp=64,KDown=128,KR=256,KL=512};
static NSString* docs(){return NSSearchPathForDirectoriesInDomains(NSDocumentDirectory,NSUserDomainMask,YES).firstObject;}
static NSString* P(NSString* n){return [docs() stringByAppendingPathComponent:n];}
static NSString* resumePath(){NSString* d=NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory,NSUserDomainMask,YES).firstObject;[NSFileManager.defaultManager createDirectoryAtPath:d withIntermediateDirectories:YES attributes:nil error:nil];return [d stringByAppendingPathComponent:@"resume.state"];}
static NSString* keptPath(){return [resumePath().stringByDeletingLastPathComponent stringByAppendingPathComponent:@"kept.state"];}   // where one was when "Main screen" was pressed (with kept.state.sav), see src/title.h
static NSString* packPath(){return [resumePath().stringByDeletingLastPathComponent stringByAppendingPathComponent:@"creatures.pack"];}   // the walking creatures, taken once out of the person's own file of Explorers of Sky
// A personal build made on the owner's own Mac carries their own two files; the ordinary app has none and these find nothing. A file that is already there always stays.
static NSString* carried(NSString* n){return [[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"Mine"] stringByAppendingPathComponent:n];}
static bool takeCarried(NSString* n,NSString* to){NSFileManager* f=NSFileManager.defaultManager;NSString* from=carried(n),*part=[to stringByAppendingString:@".part"];if(![f fileExistsAtPath:from])return false;[f removeItemAtPath:part error:nil];return [f copyItemAtPath:from toPath:part error:nil]&&!rename(part.fileSystemRepresentation,to.fileSystemRepresentation);}
// ---- sound: a small ring between the game loop and the speaker ----
static int16_t ring[32768*2];static std::atomic<uint32_t> wr{0},rd{0};static std::atomic<int> gaps{0};
// ---- picture quality steps: sharpness of the screen surface, inner drawing scale, effects. The app moves between them by itself. ----
static const struct{float px,rs;int q,hz;} STEP[]={{3,.65f,2,60},{3,.55f,2,60},{3,.48f,2,60},{2,.65f,2,60},{2,.55f,2,60},{2,.55f,1,60},{2,.45f,1,60}};static const int STEPS=7;   // always sixty pictures a second: the last step costs a third of the first, and thirty is what one sees as stuttering
#if TARGET_OS_SIMULATOR
static const int pretend=NSProcessInfo.processInfo.environment[@"LB_LADDER"].intValue;   // test: this many seconds count as too slow, then all is well
#define LADDER (pretend>0)
#else
#define LADDER true
static const int pretend=0;
#endif
// ---- touch pad ----
// The looks and the feel of the walking buttons come from the Vitro app: one glass cross, a thumb slides between its arms, a small lean does not turn the hero.
// In a real-time fight one moves freely, so the cross turns into a stick before one's eyes, under the thumb that is already there, and back again afterwards.
// The hero walks wherever the stick points (free.h), so walking and fighting share one stick. In talk and menus the same ring shows four arrows and gives one direction at a time.
// Fingers have a role from the moment they come down until they are lifted: 0-3 moves, 4 dodge, 5 back, 6 bag, 7 flee, 9 stick, 10 a window of the game itself (touch.h); 20 nothing, 21 A, 22 B, 23 start, 24 select, 25 L, 26 R.
enum{TStick=9,TGame=10,TCross=20,TA,TB,TStart,TSel,TL,TR};
static const uint32_t ARROWS=KRight|KLeft|KUp|KDown,KEYOF[7]={0,KA,KB,KStart,KSel,KL,KR};
@interface PadView:UIView @property(nonatomic) CGRect bA,bB,bMenu,bStart,bSel,bFast,bRun,bL,bR;@property(nonatomic) BOOL fast,run,onMap;@property(nonatomic,copy) void(^onMenu)(void);@property(nonatomic) CGRect freeArea,zone,cam,fold;@property(nonatomic) BOOL laptop,fight,noStick,arrows,bare,hand;@property(nonatomic,copy) BOOL(^onGame)(int,CGPoint);@property(nonatomic) RtLook look;-(uint32_t)keys;-(void)letGo;-(RtInput)fightInput;-(CGPoint)walk;-(void)show:(const RtPadInfo&)i;-(int)heldBits;-(void)poke:(NSString*)s;@end
static CATextLayer* label(CGFloat size,UIFontWeight w){CATextLayer* x=[CATextLayer layer];x.fontSize=size;x.font=(__bridge CFTypeRef)([UIFont fontWithName:w>=UIFontWeightBold?@"AvenirNext-DemiBold":@"AvenirNext-Medium" size:size]?:[UIFont systemFontOfSize:size weight:w]);x.alignmentMode=kCAAlignmentCenter;x.contentsScale=3;x.foregroundColor=UIColor.whiteColor.CGColor;x.shadowColor=UIColor.blackColor.CGColor;x.shadowOpacity=.6;x.shadowRadius=1.5;x.shadowOffset=CGSizeMake(0,1);return x;}
static UIColor* glass(CGFloat a){return [UIColor colorWithRed:.063 green:.118 blue:.173 alpha:MIN(1,a*1.45)];}
static CGPathRef ringPath(CGFloat r){UIBezierPath* p=[UIBezierPath bezierPath];for(int i=0;i<12;i++){CGFloat w=(-105+30*i)*M_PI/180,d=M_PI/12;auto at=[&](CGFloat g,CGFloat l){return CGPointMake(cos(g)*l,sin(g)*l);};if(i)[p addLineToPoint:at(w-d,r)];else [p moveToPoint:at(w-d,r)];[p addQuadCurveToPoint:at(w+d,r) controlPoint:at(w,r/cos(d))];}[p closePath];return CGPathRetain(p.CGPath);}

@implementation PadView{UIImpactFeedbackGenerator *hap,*thump;NSMutableDictionary<NSString*,CALayer*>* lay;NSMapTable<id,NSNumber*>* role;
  CAShapeLayer *base,*knob,*arrow[4],*pulse;CGPoint dc,org,at_;CGFloat half,sr,rr;uint32_t dir;BOOL shut;   // dc: where the cross rests; org: the middle the thumb steers from; half: half the cross; sr: how far the thumb goes for full speed; rr: the ring that is drawn
  CGPoint fc[8];CGFloat fr[8];BOOL laid;RtInput fin,tap;RtPadInfo last;}
-(instancetype)initWithFrame:(CGRect)f{self=[super initWithFrame:f];self.multipleTouchEnabled=YES;self.backgroundColor=UIColor.clearColor;hap=[[UIImpactFeedbackGenerator alloc]initWithStyle:UIImpactFeedbackStyleLight];thump=[[UIImpactFeedbackGenerator alloc]initWithStyle:UIImpactFeedbackStyleMedium];role=[NSMapTable weakToStrongObjectsMapTable];lay=[NSMutableDictionary new];_onMap=YES;
  pulse=[CAShapeLayer layer];pulse.fillColor=nil;pulse.strokeColor=UIColor.whiteColor.CGColor;pulse.lineWidth=3;pulse.opacity=0;[self.layer addSublayer:pulse];
  base=[CAShapeLayer layer];base.lineWidth=1.5;base.strokeColor=[UIColor colorWithWhite:1 alpha:.8].CGColor;base.fillColor=glass(.38).CGColor;[self.layer addSublayer:base];knob=[CAShapeLayer layer];knob.fillColor=[UIColor colorWithWhite:1 alpha:.62].CGColor;[base addSublayer:knob];
  for(int n=0;n<4;n++){CAShapeLayer* a=arrow[n]=[CAShapeLayer layer];UIBezierPath* p=[UIBezierPath bezierPath];[p moveToPoint:CGPointMake(0,-6)];[p addLineToPoint:CGPointMake(8,6)];[p addLineToPoint:CGPointMake(-8,6)];[p closePath];a.path=p.CGPath;a.fillColor=UIColor.whiteColor.CGColor;a.affineTransform=CGAffineTransformMakeRotation(n*M_PI_2);[base addSublayer:a];}return self;}
-(CALayer*)shape:(NSString*)k rect:(CGRect)r title:(NSString*)t size:(CGFloat)fs lit:(BOOL)on{
  CAShapeLayer* s=[CAShapeLayer layer];s.frame=r;BOOL tab=r.size.width!=r.size.height;if(tab){CGFloat w=r.size.width,h=r.size.height,l=h*.24;UIBezierPath* p=[UIBezierPath bezierPath];[p moveToPoint:CGPointMake(l,0)];[p addLineToPoint:CGPointMake(w,0)];[p addLineToPoint:CGPointMake(w-l,h)];[p addLineToPoint:CGPointMake(0,h)];[p closePath];s.path=p.CGPath;s.lineJoin=kCALineJoinRound;}else s.path=[UIBezierPath bezierPathWithOvalInRect:(CGRect){0,0,r.size}].CGPath;s.fillColor=(on?[UIColor colorWithWhite:1 alpha:.42]:glass(.38)).CGColor;s.strokeColor=(tab?[UIColor colorWithRed:.212 green:.816 blue:.863 alpha:on?1:.85]:[UIColor colorWithWhite:1 alpha:.85]).CGColor;s.lineWidth=1.5;
  CATextLayer* x=label(fs,fs>25?UIFontWeightBold:UIFontWeightSemibold);x.string=t;x.frame=CGRectMake(0,(r.size.height-fs*1.2)/2,r.size.width,fs*1.3);[s addSublayer:x];[self.layer addSublayer:s];lay[k]=s;return s;}
-(void)layoutSubviews{[super layoutSubviews];NSDictionary<NSString*,CALayer*>* old=[lay copy];[lay removeAllObjects];[CATransaction begin];[CATransaction setDisableActions:YES];
  // zone: where the buttons live (the whole screen, or the lower half when the Duo stands half folded). cam: the camera corner. fold: the crease while half open.
  CGRect Z=_laptop?_zone:self.bounds;CGSize z=Z.size;UIEdgeInsets i=self.safeAreaInsets;BOOL hasCam=!CGRectIsNull(_cam)&&!CGRectIsEmpty(_cam),book=!_laptop&&!CGRectIsNull(_fold);if(hasCam){i.right=0;i.left=0;i.top=MIN(i.top,12);}
  CGFloat X=CGRectGetMinX(Z)+i.left,XR=CGRectGetMaxX(Z)-i.right,Y=CGRectGetMaxY(Z)-MAX(0,i.bottom-21),T=CGRectGetMinY(Z)+(_laptop?12:i.top+10),mid=CGRectGetMidX(Z),sh=34,a,b,pw,gap,ry;CGPoint A,Bp;BOOL land=z.width>z.height*1.1,small=MIN(z.width,z.height)<560&&!(_laptop&&z.width>800);
  if(land){CGFloat k=small?.9:1;half=88*k;dc=CGPointMake(X+(small?108:128),Y-(small?118:141));a=88*k;b=80*k;A=CGPointMake(XR-(small?72:83),Y-(small?150:169));Bp=CGPointMake(XR-(small?156:175),Y-(small?82:97));pw=84;gap=small?8:12;ry=Y-42;}
  else if(z.width>560){half=110;dc=CGPointMake(X+158,Y-229);a=108;b=100;A=CGPointMake(XR-99,Y-283);Bp=CGPointMake(XR-207,Y-183);pw=100;gap=14;ry=Y-51;}
  else{half=85;dc=CGPointMake(X+108,Y-172);a=84;b=80;A=CGPointMake(XR-64,Y-216);Bp=CGPointMake(XR-144,Y-138);pw=88;gap=10;ry=Y-44;}
  // the four small ones: one row at the bottom, between the thumbs, where they cover nothing. Half open like a book, two on each page.
  CGFloat inner=book?MAX(gap,_fold.size.width+16):gap,room=land?(Bp.x-b/2)-(dc.x+half)-20:XR-X-28;pw=MIN(pw,(room-2*gap-inner)/4);auto slot=[&](int n){CGFloat x=n<2?mid-inner/2-pw*(2-n)-gap*(1-n):mid+inner/2+(pw+gap)*(n-2);return CGRectMake(x,ry-20,pw,40);};
  CGRect mv=CGRectMake(X+18,T,44,sh);if(hasCam&&CGRectIntersectsRect(CGRectInset(mv,-8,-8),_cam))mv.origin.x=CGRectGetMaxX(_cam)+12;_bMenu=_laptop?CGRectMake(X+18,T,54,sh):mv;
  _bA=CGRectMake(A.x-a/2,A.y-a/2,a,a);_bB=CGRectMake(Bp.x-b/2,Bp.y-b/2,b,b);_bFast=slot(0);_bRun=slot(1);_bSel=slot(2);_bStart=slot(3);CGFloat hw=(pw-6)/2;_bL=CGRectMake(_bRun.origin.x,ry-20,hw,40);_bR=CGRectMake(CGRectGetMaxX(_bRun)-hw,ry-20,hw,40);
  sr=small?56:60;rr=sr*1.28;CGFloat W=self.bounds.size.width,Hh=self.bounds.size.height;
  if(_fight)[self layoutFight:small land:land right:XR-18 slots:slot(land&&small?0:1) and:slot(land&&small?1:2) top:T];   // on the closed phone sideways one place further from Dodge
  else{CGFloat ps=pw<72?13:15;if(_bare){[self shape:@"m" rect:_bMenu title:@"\u2022\u2022\u2022" size:15 lit:NO];}else{[self shape:@"A" rect:_bA title:@"A" size:a*.4 lit:NO];[self shape:@"B" rect:_bB title:@"B" size:b*.4 lit:NO];[self shape:@"m" rect:_bMenu title:@"\u2022\u2022\u2022" size:15 lit:NO];[self shape:@"f" rect:_bFast title:@"FAST" size:ps lit:_fast];
    if(_onMap){[self shape:@"r" rect:_bRun title:@"RUN" size:ps lit:_run];[self shape:@"i" rect:_bSel title:@"ITEM" size:ps lit:NO];[self shape:@"e" rect:_bStart title:@"MENU" size:ps lit:NO];}
    else{[self shape:@"L" rect:_bL title:@"L" size:15 lit:NO];[self shape:@"R" rect:_bR title:@"R" size:15 lit:NO];[self shape:@"i" rect:_bSel title:@"SELECT" size:ps-1 lit:NO];[self shape:@"e" rect:_bStart title:@"START" size:ps lit:NO];}}
    // the game's own text panels stay clear of the thumbs: between them on a wide screen, above them otherwise
    CGFloat top=T+sh+8,bot=dc.y-half-10;if(_laptop){top=i.top+4;bot=CGRectGetMinY(_fold)-4;}else if(_bare){bot=Hh-MAX(i.bottom-10,4);}
    CGRect f=CGRectMake(i.left+6,top,W-i.left-i.right-12,bot-top);if(book)f.size.width=CGRectGetMinX(_fold)-6-f.origin.x;   // half open like a book: the game's texts stay on one page
    if(hasCam){CGFloat pw=MIN(f.size.width,f.size.height*1.5);CGRect p=CGRectMake(CGRectGetMidX(f)-pw/2,CGRectGetMidY(f)-pw/3,pw,pw/1.5);if(CGRectIntersectsRect(p,_cam)){CGFloat n=CGRectGetMaxY(_cam)+6;f.size.height-=n-f.origin.y;f.origin.y=n;}}
    _freeArea=f;}
  // whatever comes fades in, whatever goes fades out
  for(NSString* k in old){CALayer* l=old[k];CALayer* n=lay[k];if(n&&CGRectEqualToRect(CGRectMake(n.position.x,n.position.y,n.bounds.size.width,n.bounds.size.height),CGRectMake(l.position.x,l.position.y,l.bounds.size.width,l.bounds.size.height))){[l removeFromSuperlayer];continue;}float o=l.opacity;CABasicAnimation* q=[CABasicAnimation animationWithKeyPath:@"opacity"];q.fromValue=@(o);q.toValue=@0;q.duration=.2;l.opacity=0;[CATransaction begin];[CATransaction setCompletionBlock:^{[l removeFromSuperlayer];}];[l addAnimation:q forKey:@"go"];[CATransaction commit];}
  for(NSString* k in lay)if(!old[k]&&![k hasPrefix:@"f"]){CABasicAnimation* q=[CABasicAnimation animationWithKeyPath:@"opacity"];q.fromValue=@0;q.toValue=@1;q.duration=.25;[lay[k] addAnimation:q forKey:@"come"];}
  [CATransaction commit];[self ring];[self paint];}
// ---- the stick ----
-(BOOL)held:(int)r{for(id t in role)if([role objectForKey:t].intValue==r)return YES;return NO;}
-(void)ring{if(![self held:TStick])org=dc;CGPathRef to=ringPath(rr);const CGFloat kr=sr*.44;base.hidden=_noStick||(_bare&&!_fight);const BOOL four=_arrows&&!_fight;[CATransaction begin];[CATransaction setDisableActions:YES];base.path=to;knob.path=[UIBezierPath bezierPathWithOvalInRect:CGRectMake(-kr,-kr,kr*2,kr*2)].CGPath;base.position=org;const CGPoint u[4]={{0,-1},{1,0},{0,1},{-1,0}};for(int n=0;n<4;n++)arrow[n].position=CGPointMake(u[n].x*rr*.74,u[n].y*rr*.74);[CATransaction commit];CGPathRelease(to);
  [CATransaction begin];[CATransaction setAnimationDuration:.2];for(int n=0;n<4;n++)arrow[n].opacity=four?1:0;knob.opacity=four?.55:1;knob.transform=four?CATransform3DMakeScale(.6,.6,1):CATransform3DIdentity;[CATransaction commit];[self light];}
-(void)light{const uint32_t k[4]={KUp,KRight,KDown,KLeft};const BOOL four=_arrows&&!_fight;[CATransaction begin];[CATransaction setAnimationDuration:.06];for(int n=0;n<4;n++)arrow[n].fillColor=[UIColor colorWithWhite:1 alpha:!dir||dir==k[n]?1:.4].CGColor;base.fillColor=glass([self held:TStick]?.50:.38).CGColor;knob.position=four?CGPointMake((dir&KRight?1:dir&KLeft?-1:0)*sr*.34,(dir&KDown?1:dir&KUp?-1:0)*sr*.34):CGPointMake(fin.mx*sr*.8,fin.my*sr*.8);[CATransaction commit];}
-(void)turn:(uint32_t)d{if(d==dir)return;dir=d;if(d&&_arrows&&!_fight)[hap impactOccurredWithIntensity:.55];}
-(void)stick:(CGPoint)p{CGFloat x=p.x-org.x,y=p.y-org.y,l=hypot(x,y);if(l>sr*1.25){CGFloat q=(l-sr*1.25)/l;org.x+=x*q;org.y+=y*q;x=p.x-org.x;y=p.y-org.y;l=sr*1.25;}   // a thumb that wanders off takes the stick along
  CGFloat k=l<sr*.14?0:1/MAX(l,sr);fin.mx=x*k;fin.my=y*k;
  // the same as one of four directions, for menus: a small lean does not change it, the middle lets go
  if(shut||l<sr*.24)[self turn:0];else{CGFloat across=fabs(x)*(dir&(KLeft|KRight)?1.35:1),along=fabs(y)*(dir&(KUp|KDown)?1.35:1);[self turn:across>along?(x>0?KRight:KLeft):(y>0?KDown:KUp)];}
  [CATransaction begin];[CATransaction setAnimationDuration:.04];base.position=org;[CATransaction commit];[self light];}
-(CGPoint)walk{return _fight||_bare?CGPointZero:CGPointMake(fin.mx,fin.my);}
// Somebody starts to talk while the thumb still steers: it presses nothing there until it has been lifted once.
-(void)setArrows:(BOOL)a{if(a==_arrows)return;_arrows=a;shut=a&&[self held:TStick];if(shut)[self turn:0];[self ring];}
// ---- the buttons of a real-time fight: 0-3 moves, 4 dodge, 5 back, 6 bag, 7 flee or swap. The engine draws them, here are only their places and the fingers ----
-(void)layoutFight:(BOOL)small land:(BOOL)land right:(CGFloat)R slots:(CGRect)bag and:(CGRect)flee top:(CGFloat)T{
  UIEdgeInsets i=self.safeAreaInsets;CGFloat r=small?46:54,s=small?51:60,q=small?.85:1,low=land?CGRectGetMaxY(_bB)+8:CGRectGetMinY(bag)-8;CGPoint m=CGPointMake(R-s-r,MIN(dc.y,low-s-r-24));if(!CGRectIsNull(_cam)&&_cam.origin.y>dc.y){m.x-=8;m.y-=8;}
  fc[0]=CGPointMake(m.x,m.y+s);fc[1]=CGPointMake(m.x+s,m.y);fc[2]=CGPointMake(m.x-s,m.y);fc[3]=CGPointMake(m.x,m.y-s);for(int n=0;n<4;n++)fr[n]=r;fr[4]=small?40:46;fr[5]=small?31:36;fc[4]=CGPointMake(m.x-160*q,m.y+78*q);fc[5]=CGPointMake(m.x-150*q,m.y-50*q);_bSel=bag;_bStart=flee;laid=YES;
  [self shape:@"m" rect:_bMenu title:@"\u2022\u2022\u2022" size:15 lit:NO];
  CGFloat W=self.bounds.size.width,sh=34;RtLook k={};k.k=small&&!_laptop?.92:1;k.plateX=_laptop?CGRectGetMaxX(_bMenu)+14:_bMenu.origin.x;k.plateY=_laptop?i.top+10:T+sh+10;if(_laptop)k.plateX=i.left+18;k.toastX=_laptop||CGRectIsNull(_fold)?W/2:(i.left+6+CGRectGetMinX(_fold))/2;k.toastY=_laptop?i.top+10:T;if(!_laptop&&W<520)k.toastY=T+sh+96;
  for(int n=0;n<6;n++){k.bx[n]=fc[n].x;k.by[n]=fc[n].y;k.br[n]=fr[n];}CGRect o[2]={flee,bag};for(int n=0;n<2;n++){k.bx[6+n]=CGRectGetMidX(o[n]);k.by[6+n]=CGRectGetMidY(o[n]);k.br[6+n]=o[n].size.width/2;}
  k.fromA[0]=CGRectGetMidX(_bA);k.fromA[1]=CGRectGetMidY(_bA);k.fromB[0]=CGRectGetMidX(_bB);k.fromB[1]=CGRectGetMidY(_bB);_look=k;   // the moves fly out of the places of A and B: whoever looks sees at once that the buttons mean something else now
  CGFloat top=_laptop?i.top+4:T+sh+8;_freeArea=CGRectMake(i.left+6,top,W-i.left-i.right-12,(_laptop?CGRectGetMinY(_fold)-4:small?dc.y-half-8:self.bounds.size.height*.86)-top);last.buzz=0;}   // the fight sits above the thumbs on the closed phone, between them on the open one
-(int)heldBits{int b=0;for(int n=0;n<8;n++)if([self held:n])b|=1<<(n==6?7:n==7?6:n);return b;}
// The thumb that steers keeps steering when a fight begins or ends. Every other finger left over presses nothing until it is lifted.
-(void)setFight:(BOOL)f{if(f==_fight)return;base.opacity=1;pulse.hidden=NO;id thumb=nil;for(id t in role)if([role objectForKey:t].intValue==TStick)thumb=t;_fight=f;last=RtPadInfo();RtInput was=fin;fin=tap=RtInput();[role removeAllObjects];if(thumb){[role setObject:@(TStick) forKey:thumb];fin.mx=was.mx;fin.my=was.my;}else dir=0;
  if(!_noStick&&!_bare){CGPathRef p=ringPath(rr);pulse.path=p;CGPathRelease(p);[CATransaction begin];[CATransaction setDisableActions:YES];pulse.position=org;[CATransaction commit];CABasicAnimation* s=[CABasicAnimation animationWithKeyPath:@"transform.scale"];s.fromValue=@(f?1:1.5);s.toValue=@(f?1.7:1);CAKeyframeAnimation* o=[CAKeyframeAnimation animationWithKeyPath:@"opacity"];o.values=@[@0,@.85,@0];o.keyTimes=@[@0,@.3,@1];CAAnimationGroup* g=[CAAnimationGroup animation];g.animations=@[s,o];g.duration=.6;g.timingFunction=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseOut];[pulse addAnimation:g forKey:@"pulse"];if(f)[thump impactOccurredWithIntensity:.8];else [hap impactOccurredWithIntensity:.6];}
  [self setNeedsLayout];}
-(void)setOnMap:(BOOL)m{if(m==_onMap)return;_onMap=m;if(!_fight){for(id t in role.keyEnumerator.allObjects)if([role objectForKey:t].intValue>=TStart)[role removeObjectForKey:t];[self setNeedsLayout];}}
-(void)letGo{[role removeAllObjects];fin=tap=RtInput();dir=0;shut=NO;[self setNeedsLayout];}
-(void)setHand:(BOOL)b{if(b==_hand)return;_hand=b;id g=nil;for(id t in role)if([role objectForKey:t].intValue==TGame)g=t;[self letGo];if(g)[role setObject:@(TGame) forKey:g];if(!b)self.layer.mask=nil;[UIView animateWithDuration:.16 animations:^{self.alpha=b?.011:1;}completion:^(BOOL f){if(self->_hand)self.layer.mask=[CALayer layer];}];}   // the empty mask: nothing at all is seen, fingers still arrive
   // our own menu is up: no buttons, every finger belongs to it
-(void)setBare:(BOOL)b{if(b==_bare)return;_bare=b;[self letGo];}
-(uint32_t)keys{uint32_t k=shut||_bare?0:dir;for(id t in role){int r=[role objectForKey:t].intValue;if(r>TCross)k|=KEYOF[r-TCross];}return k;}
-(RtInput)fightInput{RtInput o=fin;if(tap.move)o.move=tap.move;o.dodge=tap.dodge;o.back|=tap.back;o.bag=tap.bag;o.run=tap.run;o.go=tap.go;o.name=tap.name;o.pick=tap.pick;o.no=tap.no;tap=RtInput();return o;}
-(int)spot:(CGPoint)p{int b=-1;CGFloat best=1;for(int n=0;n<6;n++){CGFloat q=(fabs(p.x-fc[n].x)+fabs(p.y-fc[n].y))/(fr[n]*1.45);if(q<best){best=q;b=n;}}if(b<0){if(CGRectContainsPoint(CGRectInset(_bSel,-5,-8),p))b=6;else if(CGRectContainsPoint(CGRectInset(_bStart,-5,-8),p))b=7;}return b;}
-(int)walkSpot:(CGPoint)p{int b=-1;CGFloat best=1e9;auto far=[&](CGRect q){return hypot(MAX(0,fabs(p.x-CGRectGetMidX(q))-q.size.width/2),MAX(0,fabs(p.y-CGRectGetMidY(q))-q.size.height/2));};auto look=[&](int n,CGFloat d,CGFloat reach){if(d<=reach&&d<best){best=d;b=n;}};
  look(TA,MAX(0,hypot(p.x-CGRectGetMidX(_bA),p.y-CGRectGetMidY(_bA))-_bA.size.width/2),18);look(TB,MAX(0,hypot(p.x-CGRectGetMidX(_bB),p.y-CGRectGetMidY(_bB))-_bB.size.width/2),18);look(TStart,far(_bStart),8);look(TSel,far(_bSel),8);if(!_onMap){look(TL,far(_bL),5);look(TR,far(_bR),5);}return b;}
-(BOOL)left:(CGPoint)p{CGRect Z=_laptop?_zone:self.bounds;return p.x<CGRectGetMidX(Z)-20&&p.y>CGRectGetMinY(Z)+(_laptop?50:110)&&!_noStick;}
-(void)finger:(id)t at:(CGPoint)p phase:(UITouchPhase)ph{NSNumber* had=[role objectForKey:t];int r=had?had.intValue:-1;
  if(r==TGame&&ph==UITouchPhaseMoved&&!_hand&&!engineTouchKind()&&!_bare&&[self left:p]&&![self held:TStick]){_onGame(3,p);[role setObject:@(TStick) forKey:t];org=at_=p;[self stick:p];return;}   // the talk is over and the thumb is still there: it steers
  if(r==TGame){if(ph==UITouchPhaseMoved)_onGame(1,p);else{_onGame(ph==UITouchPhaseEnded?2:3,p);[role removeObjectForKey:t];}return;}
  if(ph==UITouchPhaseBegan){r=-1;if(_hand){if(![self held:TGame]&&_onGame(0,p))[role setObject:@(TGame) forKey:t];return;}if(CGRectContainsPoint(CGRectInset(_bMenu,-8,-8),p)){if(_onMenu)_onMenu();return;}
    if(engineHealShows()||engineStarting()){if(engineHealing()||engineStarting()){engineHealSkip();engineStarterSkip();[hap impactOccurredWithIntensity:.5];}return;}   // a finger anywhere shortens the healing, and the first creature coming out of its ball (before anything else: neither of them is a fight)
    if(!_fight){auto in=[&](CGRect q){return !self->_bare&&CGRectContainsPoint(CGRectInset(q,-5,-8),p);};if(in(_bFast)){self.fast=!_fast;[hap impactOccurredWithIntensity:.6];[self setNeedsLayout];return;}if(_onMap&&in(_bRun)){self.run=!_run;[NSUserDefaults.standardUserDefaults setBool:_run forKey:@"run"];[hap impactOccurredWithIntensity:.6];[self setNeedsLayout];return;}
      r=_bare?-1:[self walkSpot:p];const BOOL cross=!_bare&&!_noStick&&hypot(p.x-dc.x,p.y-dc.y)<rr*1.2;if(r<0&&!cross&&![self held:TGame]&&_onGame(0,p)){[role setObject:@(TGame) forKey:t];return;}/* a window of the game: a tap chooses, a stroke scrolls */if(r<0&&!_bare&&[self left:p])r=TStick;if(r<0||(r==TStick&&[self held:TStick]))return;[role setObject:@(r) forKey:t];if(r==TStick){at_=p;/* the ring comes to the thumb; in a menu a tap on one of its arrows is a step */org=_arrows&&hypot(p.x-dc.x,p.y-dc.y)<rr*1.35?dc:p;[self stick:p];}else [hap impactOccurredWithIntensity:.6];[self paint];return;}
    if(last.choosing){   // the fight stands still and the team is laid out: only its cards and "Back" can be touched
      const CGSize B=self.bounds.size;
      auto in=[&](const float*g){return g[2]>0&&CGRectContainsPoint(CGRectMake(g[0]*B.width-3,g[1]*B.height-4,(g[2]-g[0])*B.width+6,(g[3]-g[1])*B.height+8),p);};
      for(int i=0;i<last.cards;i++)if(in(last.card[i]))tap.pick=i+1;
      tap.no=in(last.cardBack);
      if(tap.pick||tap.no)[hap impactOccurredWithIntensity:.6];
      return;
    }
    if(!laid)return;if(last.phase==8){auto in=[&](const float*g){const CGSize B=self.bounds.size;return g[2]>0&&CGRectContainsPoint(CGRectMake(g[0]*B.width-14,g[1]*B.height-16,(g[2]-g[0])*B.width+28,(g[3]-g[1])*B.height+32),p);};
      if(in(last.stop))tap.back=true;else if(in(last.go))tap.go=true;else tap.dodge=true;[hap impactOccurredWithIntensity:.6];return;}   // a creature changes its shape: "Stop", "Continue", anywhere else shortens it
    r=[self spot:p];if(r==7&&last.team==1)return;if(r<0&&[self left:p])r=TStick;if(last.phase==2&&last.shows){const CGSize B=self.bounds.size;const float*g=last.go;auto on=[&](const float*g,CGFloat x){return g[2]>0&&CGRectContainsPoint(CGRectMake(g[0]*B.width-x,g[1]*B.height-16,(g[2]-g[0])*B.width+2*x,(g[3]-g[1])*B.height+32),p);};
      if(on(last.name,4)){tap.name=true;[hap impactOccurredWithIntensity:.6];}else if(on(g,last.name[2]>0?4:14)){tap.go=true;[hap impactOccurredWithIntensity:.6];}else if(g[2]<=0)tap.dodge=true;if(r!=TStick)return;}   // the list of prizes: a tap anywhere shows all of it at once, only "Continue" sends it away
    if(last.phase==2||(last.phase==0&&last.vis<.05f)){tap.dodge=true;if(r!=TStick)return;}/* a tap anywhere shortens the opening */if(r<0||(r==TStick&&[self held:TStick]))return;
    [role setObject:@(r) forKey:t];if(r<4)tap.move=r+1;if(r==4)tap.dodge=true;if(r==6)tap.bag=true;if(r==7)tap.run=true;if(r==TStick){org=at_=p;[self stick:p];}else [hap impactOccurredWithIntensity:.6];}
  else if(ph==UITouchPhaseEnded||ph==UITouchPhaseCancelled){if(!had)return;[role removeObjectForKey:t];if(r==TStick){org=dc;fin.mx=fin.my=0;shut=NO;dir=0;[self light];[CATransaction begin];[CATransaction setAnimationDuration:.22];base.position=org;knob.position=CGPointZero;[CATransaction commit];}}
  else if(!had)return;
  else if(r<4){int n=[self spot:p];if(n>=0&&n<4&&n!=r){[role setObject:@(n) forKey:t];tap.move=n+1;[hap impactOccurredWithIntensity:.4];}}   // a thumb may slide from one move to the next, and between A and B
  else if(r==TA||r==TB){int n=[self walkSpot:p];if((n==TA||n==TB)&&n!=r){[role setObject:@(n) forKey:t];[hap impactOccurredWithIntensity:.4];}}
  else if(r==TStick){at_=p;[self stick:p];}
  if(_fight){fin.move=0;fin.back=false;for(id k in role){int n=[role objectForKey:k].intValue;if(n<4)fin.move=n+1;if(n==5)fin.back=true;}}[self paint];}
-(void)paint{[CATransaction begin];[CATransaction setAnimationDuration:.06];auto on=[&](NSString* k,int r){CAShapeLayer* l=(CAShapeLayer*)lay[k];if(!l)return;BOOL h=[self held:r];l.fillColor=(h?[UIColor colorWithWhite:1 alpha:.42]:glass(.38)).CGColor;l.transform=h?CATransform3DMakeScale(.93,.93,1):CATransform3DIdentity;};
  if(!_fight){on(@"A",TA);on(@"B",TB);on(@"i",TSel);on(@"e",TStart);on(@"L",TL);on(@"R",TR);}[CATransaction commit];}
-(void)show:(const RtPadInfo&)i{last=i;const BOOL away=_fight&&(i.choosing||(i.shows&&(i.phase==0||i.phase==2))||i.phase>=8);static int since=99;since=away&&i.phase==2?0:since+1;const float see=away?i.vis:i.phase==4&&since<22?0:1;/* 22: until the list has slid out */if(fabsf(base.opacity-see)>.01f){[CATransaction begin];[CATransaction setAnimationDuration:.12];base.opacity=see;[CATransaction commit];}pulse.hidden=away&&i.vis<.05f;   // the stick is no more in the way of the opening and the list of prizes than the other buttons
  if(_fight&&i.buzz)[thump impactOccurredWithIntensity:i.buzz>1?1:.55];}
-(void)poke:(NSString*)s{NSArray* a=[s componentsSeparatedByString:@","];if(a.count<4)return;NSString* id=a[0];static NSMutableDictionary* keep;if(!keep)keep=[NSMutableDictionary new];if(!keep[id])keep[id]=[NSObject new];int n=[a[3] intValue];[self finger:keep[id] at:CGPointMake([a[1] doubleValue],[a[2] doubleValue]) phase:n==0?UITouchPhaseBegan:n==1?UITouchPhaseMoved:UITouchPhaseEnded];}   // test: a pretended finger
-(void)touchesBegan:(NSSet*)s withEvent:(UIEvent*)e{for(UITouch* t in s)[self finger:t at:[t locationInView:self] phase:UITouchPhaseBegan];}
-(void)touchesMoved:(NSSet*)s withEvent:(UIEvent*)e{for(UITouch* t in s)[self finger:t at:[t locationInView:self] phase:UITouchPhaseMoved];}
-(void)touchesEnded:(NSSet*)s withEvent:(UIEvent*)e{for(UITouch* t in s)[self finger:t at:[t locationInView:self] phase:UITouchPhaseEnded];}
-(void)touchesCancelled:(NSSet*)s withEvent:(UIEvent*)e{[self touchesEnded:s withEvent:e];}
@end
// The small map is drawn by the engine; this only feels the finger. Small: a tap on it opens it. Opened: a tap anywhere closes it.
@interface MapTap:UIView @property(nonatomic) BOOL open;@property(nonatomic,copy) void(^onTap)(void);@property(nonatomic) CGRect spot;@end
@implementation MapTap{BOOL down_;}
-(BOOL)pointInside:(CGPoint)p withEvent:(UIEvent*)e{return _open||(!CGRectIsEmpty(_spot)&&CGRectContainsPoint(CGRectInset(_spot,-8,-8),p));}
-(void)touchesBegan:(NSSet*)s withEvent:(UIEvent*)e{down_=YES;}
-(void)touchesEnded:(NSSet*)s withEvent:(UIEvent*)e{if(down_&&[self pointInside:[[s anyObject] locationInView:self] withEvent:e]&&_onTap)_onTap();down_=NO;}
-(void)touchesCancelled:(NSSet*)s withEvent:(UIEvent*)e{down_=NO;}
@end
// The settings are drawn by the engine (deskui.h); this feels the finger: a row lights up under it and does its work when it is lifted there.
@interface SetTap:UIView @property(nonatomic,copy) void(^onTouch)(CGPoint,BOOL);@end
@implementation SetTap
-(void)touchesBegan:(NSSet*)s withEvent:(UIEvent*)e{_onTouch([[s anyObject] locationInView:self],NO);}
-(void)touchesMoved:(NSSet*)s withEvent:(UIEvent*)e{_onTouch([[s anyObject] locationInView:self],NO);}
-(void)touchesEnded:(NSSet*)s withEvent:(UIEvent*)e{_onTouch([[s anyObject] locationInView:self],YES);}
@end
@interface GLView:UIView @end @implementation GLView +(Class)layerClass{return CAEAGLLayer.class;}@end
@interface GameVC:UIViewController<UIDocumentPickerDelegate> -(void)suspend;-(void)resume;@end
@implementation GameVC{Settings cfg;UISelectionFeedbackGenerator* feel;SetTap* setTap;std::string say;float sayT;uint32_t shutK;BOOL shutF,backThere,ltHeld;GLView* gv;PadView* pad;MapTap* map;BOOL mapOpen,mapHeld;int mapFor;EAGLContext* ctx;GLuint fb,rb;BOOL padC;NSArray *pokes,*touches;NSInteger fs;int w,h;CADisplayLink* link;BOOL running,classic,active;double acc,last,fpsT;int fpsN,tod;float zoom;AVAudioEngine* ae;UIStackView* intro;UILabel* msg;NSArray* script;id hinge;CGFloat ang;float rs;int ql,quick,step,secs,late,busy,ticks;double tgt,downAt,holdUp,climbAt;GLsync fence;UILabel* speed;BOOL big;NSInteger sf,padT;}
-(BOOL)prefersStatusBarHidden{return YES;}-(BOOL)prefersHomeIndicatorAutoHidden{return YES;}-(UIRectEdge)preferredScreenEdgesDeferringSystemGestures{return UIRectEdgeAll;}
-(void)viewDidLayoutSubviews{[super viewDidLayoutSubviews];[self fit];}
-(void)regions:(CGRect*)pf cam:(CGRect*)pc{CGRect b=self.view.bounds,fold=CGRectNull,cam=CGRectNull;
  if(@available(iOS 27.1,*)){for(UIViewReservedRegion* r in [self.view reservedRegionsOfKind:UIViewReservedRegionKind.divisionRegionKind])if(r.active&&!CGRectIsEmpty(r.frame))fold=r.frame;for(UIViewReservedRegion* r in [self.view reservedRegionsOfKind:UIViewReservedRegionKind.occlusionRegionKind])if(r.active&&!CGRectIsEmpty(r.frame))cam=r.frame;}
  if(!CGRectIsNull(fold)&&(MAX(b.size.width,b.size.height)<800||MIN(fold.size.width,fold.size.height)<6))fold=CGRectNull;*pf=fold;*pc=cam;}
-(void)fit{CGRect b=self.view.bounds,fold,cam;[self regions:&fold cam:&cam];
  BOOL laptop=!CGRectIsNull(fold)&&fold.size.width>fold.size.height;pad.fold=fold;pad.cam=cam;pad.laptop=laptop;pad.zone=laptop?CGRectMake(0,CGRectGetMaxY(fold),b.size.width,b.size.height-CGRectGetMaxY(fold)):b;pad.frame=b;gv.frame=b;[pad setNeedsLayout];
#if TARGET_OS_SIMULATOR
  FILE* lf=fopen(P(@"log.txt").UTF8String,"a");fprintf(lf,"LB fit %s fold %s cam %s hinge %.0f\n",NSStringFromCGRect(b).UTF8String,NSStringFromCGRect(fold).UTF8String,NSStringFromCGRect(cam).UTF8String,ang);fclose(lf);
#endif
}
-(void)viewDidLoad{[super viewDidLoad];self.view.backgroundColor=[UIColor colorWithRed:.05 green:.07 blue:.13 alpha:1];NSUserDefaults* u=NSUserDefaults.standardUserDefaults;tod=[u objectForKey:@"timeOfDay"]?(int)[u integerForKey:@"timeOfDay"]:3;/* 3: time passes (src/clock.h) */if([u objectForKey:@"clock"])engineClockSet([u floatForKey:@"clock"]);zoom=[u floatForKey:@"zoom"]?:1;
  gv=[[GLView alloc]initWithFrame:self.view.bounds];gv.contentScaleFactor=MIN(2,UIScreen.mainScreen.scale);
#if TARGET_OS_SIMULATOR
  gv.contentScaleFactor=.6;   // the simulator draws in software
#endif
  CAEAGLLayer* l=(CAEAGLLayer*)gv.layer;l.opaque=YES;l.contentsGravity=kCAGravityResizeAspectFill;l.masksToBounds=YES;l.drawableProperties=@{kEAGLDrawablePropertyRetainedBacking:@NO,kEAGLDrawablePropertyColorFormat:kEAGLColorFormatRGBA8};[self.view addSubview:gv];ctx=[[EAGLContext alloc]initWithAPI:kEAGLRenderingAPIOpenGLES3];
  pad=[[PadView alloc]initWithFrame:self.view.bounds];pad.cam=pad.fold=CGRectNull;pad.hidden=YES;pad.run=[u boolForKey:@"run"];__weak GameVC* me=self;pad.onMenu=^{[me menu];};[self.view addSubview:pad];map=[MapTap new];map.backgroundColor=UIColor.clearColor;map.onTap=^{[me map:!me.mapIsOpen];};[self.view addSubview:map];pad.onGame=^BOOL(int ph,CGPoint p){return [me game:ph at:p];};setTap=[[SetTap alloc]initWithFrame:self.view.bounds];setTap.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;setTap.backgroundColor=UIColor.clearColor;setTap.hidden=YES;setTap.onTouch=^(CGPoint p,BOOL up){[me setTouch:p up:up];};[self.view addSubview:setTap];[self setUp];
  [NSNotificationCenter.defaultCenter addObserverForName:UIApplicationWillTerminateNotification object:nil queue:nil usingBlock:^(NSNotification*){engineQuiet();}];
  for(NSString* n in @[GCControllerDidConnectNotification,GCControllerDidDisconnectNotification])[NSNotificationCenter.defaultCenter addObserver:self selector:@selector(controllers) name:n object:nil];
  if(@available(iOS 27.1,*)){hinge=[[UIHingeInteraction alloc]initWithUpdateHandler:^(UIHingeInteraction* x,UIHingeInteractionUpdate* u){GameVC* s=me;if(!s)return;s->ang=u.hinge?u.hinge.angle*180/M_PI:0;[s.view setNeedsLayout];}];[self.view addInteraction:hinge];}
  if([NSFileManager.defaultManager fileExistsAtPath:P(@"game.gba")]||takeCarried(@"game.gba",P(@"game.gba")))[self start];else [self showIntro:nil];}
-(void)showIntro:(NSString*)err{[intro removeFromSuperview];UILabel* t=[UILabel new];t.text=@"Lanternbox";t.font=[UIFont systemFontOfSize:40 weight:UIFontWeightHeavy];t.textColor=UIColor.whiteColor;msg=[UILabel new];msg.text=err?:@"Choose your game file once. It stays on this iPhone, and your progress is saved next to it.";msg.numberOfLines=0;msg.textAlignment=NSTextAlignmentCenter;msg.textColor=err?UIColor.systemOrangeColor:[UIColor colorWithWhite:1 alpha:.75];msg.font=[UIFont systemFontOfSize:17];
  UIButtonConfiguration* c=[UIButtonConfiguration filledButtonConfiguration];c.title=@"Choose game file";c.cornerStyle=UIButtonConfigurationCornerStyleCapsule;c.buttonSize=UIButtonConfigurationSizeLarge;c.baseBackgroundColor=[UIColor colorWithRed:.93 green:.58 blue:.22 alpha:1];__weak GameVC* me=self;UIButton* b=[UIButton buttonWithConfiguration:c primaryAction:[UIAction actionWithHandler:^(UIAction* a){[me pick];}]];
  intro=[[UIStackView alloc]initWithArrangedSubviews:@[t,msg,b]];intro.axis=UILayoutConstraintAxisVertical;intro.alignment=UIStackViewAlignmentCenter;intro.spacing=22;intro.translatesAutoresizingMaskIntoConstraints=NO;[self.view addSubview:intro];[NSLayoutConstraint activateConstraints:@[[intro.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],[intro.centerYAnchor constraintEqualToAnchor:self.view.centerYAnchor],[msg.widthAnchor constraintLessThanOrEqualToConstant:330]]];}
-(void)pick{UIDocumentPickerViewController* p=[[UIDocumentPickerViewController alloc]initForOpeningContentTypes:@[UTTypeData] asCopy:YES];p.delegate=self;[self presentViewController:p animated:YES completion:nil];}
-(void)tell:(NSString*)t more:(NSString*)s{[self open:"tell" tab:-1 words:s head:t];}
// The game goes on as it is; only the creatures change
-(BOOL)creatures:(NSString*)nds{std::string e;const bool ok=engineMovesImport(nds.fileSystemRepresentation,packPath().fileSystemRepresentation,e);engineMoves(packPath().fileSystemRepresentation);[self note:ok?"creatures in":"creatures refused"];if(ok)[self tell:@"The walking Pok\u00e9mon are in" more:@"You only had to do this once."];else [self tell:@"That did not work" more:[@(e.c_str()) stringByAppendingString:@" Your game continues as before."]];return ok;}
-(void)askCreatures{if(engineMovesOn()||self.presentedViewController||cfg.open||[NSUserDefaults.standardUserDefaults boolForKey:@"askedCreatures"])return;[NSUserDefaults.standardUserDefaults setBool:YES forKey:@"askedCreatures"];if(engineRtPhase()>=0||engineTouchKind()>0){__weak GameVC* me=self;[NSUserDefaults.standardUserDefaults setBool:NO forKey:@"askedCreatures"];dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(10*NSEC_PER_SEC)),dispatch_get_main_queue(),^{[me askCreatures];});return;}/* not into a fight or a talk */[self open:"creatures" tab:-1 words:nil head:nil];}
-(void)documentPicker:(UIDocumentPickerViewController*)c didPickDocumentsAtURLs:(NSArray<NSURL*>*)u{NSData* d=[NSData dataWithContentsOfURL:u.firstObject options:NSDataReadingMappedIfSafe error:nil];
  if(running&&d.length>0x200&&!memcmp(d.bytes,"POKEDUN",7)){[self creatures:u.firstObject.path];if([u.firstObject.path.stringByStandardizingPath hasPrefix:NSTemporaryDirectory().stringByStandardizingPath])[NSFileManager.defaultManager removeItemAtURL:u.firstObject error:nil];return;}
  if(d.length<0x1000000||memcmp((char*)d.bytes+0xAC,"BPRE",4)){if(running){[self tell:@"That file is not the supported game" more:@"Version 1.0 in English is needed. Your game continues as before."];[self note:"refused file, game kept"];return;}[self note:"refused file"];[self showIntro:@"That file is not the supported game (version 1.0, English). Please choose another one."];return;}
  if(running){cfg.page="";cfg.close();[link invalidate];link=nil;running=NO;[ae stop];engineClose();for(NSString* f in @[resumePath(),keptPath(),[keptPath() stringByAppendingString:@".sav"]])[NSFileManager.defaultManager removeItemAtPath:f error:nil];}[d writeToFile:P(@"game.gba") atomically:YES];[self start];}
-(void)start{std::string err;NSString* a=[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"assets"];if(!engineInit(P(@"game.gba").UTF8String,P(@"game.sav").UTF8String,a.UTF8String,err)){[self showIntro:@(err.c_str())];return;}   // the file stays: it may only have been unreadable for a moment, and choosing another one replaces it
  if(!engineMoves(packPath().fileSystemRepresentation)&&!(takeCarried(@"creatures.pack",packPath())&&engineMoves(packPath().fileSystemRepresentation)))for(NSString* f in [NSFileManager.defaultManager contentsOfDirectoryAtPath:docs() error:nil])if([f.pathExtension.lowercaseString isEqual:@"nds"]&&[self creatures:P(f)])break;   // a file laid into the app's folder counts too
  [intro removeFromSuperview];if([NSFileManager.defaultManager fileExistsAtPath:resumePath()])engineState(resumePath().UTF8String,false);
  for(int i=0;i<3;i++)engineStep(0);[EAGLContext setCurrentContext:ctx];engineGL();rs=.65f;ql=2;
#if TARGET_OS_SIMULATOR
  rs=.6f;ql=0;gv.contentScaleFactor=1;if(NSProcessInfo.processInfo.environment[@"LB_RS"])rs=NSProcessInfo.processInfo.environment[@"LB_RS"].floatValue;   // drawn in software there
  if(NSProcessInfo.processInfo.environment[@"LB_CLASSIC"])classic=YES;if(NSProcessInfo.processInfo.environment[@"LB_SPEED"])[self showSpeed:YES];
#endif
  {static bool asked=false;NSDictionary* e=NSProcessInfo.processInfo.environment;if(!asked&&!e[@"LB_MENU"]&&!e[@"LB_HOME"]&&!e[@"LB_PICK"]&&!e[@"LB_FILE"]&&!e[@"LB_KEYS"])dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(3*NSEC_PER_SEC)),dispatch_get_main_queue(),^{[self askCreatures];});asked=true;}
#if TARGET_OS_SIMULATOR
  static bool once=false;NSDictionary* e=NSProcessInfo.processInfo.environment;if(!once){once=true;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(4*NSEC_PER_SEC)),dispatch_get_main_queue(),^{if(e[@"LB_MENU"]){[self open:"" tab:[e[@"LB_MENU"] intValue] words:nil head:nil];self->cfg.in=1;}if(e[@"LB_PICK"])[self pick];if([e[@"LB_HOME"] isEqual:@"ask"])[self open:"home" tab:0 words:nil head:nil];if([e[@"LB_HOME"] isEqual:@"go"])[self goHome];if([e[@"LB_HOME"] isEqual:@"back"])[self goBack];if([e[@"LB_HOME"] isEqual:@"both"]){/* to the main screen and back, twice: once it crashed on the way */for(int i=0;i<4;i++)dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(i*6*NSEC_PER_SEC)),dispatch_get_main_queue(),^{if(i%2)[self goBack];else [self goHome];});}if(e[@"LB_FILE"])[self documentPicker:nil didPickDocumentsAtURLs:@[[NSURL fileURLWithPath:P(e[@"LB_FILE"])]]];if(e[@"LB_ROUTE"]){[self->ae stop];[NSNotificationCenter.defaultCenter postNotificationName:AVAudioEngineConfigurationChangeNotification object:self->ae];}});}
#endif
  engineQuality(ql);running=YES;active=YES;[self controllers];[self sound];tgt=0;link=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];link.preferredFrameRateRange=CAFrameRateRangeMake(60,60,60);holdUp=60;[self pickStep];if([NSUserDefaults.standardUserDefaults boolForKey:@"speed"])[self showSpeed:YES];[link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
  if(NSProcessInfo.processInfo.environment[@"LB_SLOW"])pad.layer.speed=NSProcessInfo.processInfo.environment[@"LB_SLOW"].floatValue;touches=[NSProcessInfo.processInfo.environment[@"LB_TOUCH"] componentsSeparatedByString:@";"];pokes=[NSProcessInfo.processInfo.environment[@"LB_POKE"] componentsSeparatedByString:@";"];NSString* s=NSProcessInfo.processInfo.environment[@"LB_KEYS"];if(s)script=[s componentsSeparatedByString:@","];if(NSProcessInfo.processInfo.environment[@"LB_TOD"])tod=NSProcessInfo.processInfo.environment[@"LB_TOD"].intValue;}
-(void)sound{[AVAudioSession.sharedInstance setCategory:AVAudioSessionCategoryAmbient error:nil];[AVAudioSession.sharedInstance setActive:YES error:nil];ae=[AVAudioEngine new];AVAudioFormat* f=[[AVAudioFormat alloc]initStandardFormatWithSampleRate:48000 channels:2];AVAudioSourceNode* n=[[AVAudioSourceNode alloc]initWithFormat:f renderBlock:^OSStatus(BOOL* sil,const AudioTimeStamp* ts,AVAudioFrameCount c,AudioBufferList* o){float* L=(float*)o->mBuffers[0].mData;float* R=(float*)o->mBuffers[1].mData;uint32_t r=rd.load(),w=wr.load();static float hl=0,hr=0;static double fr=0,rate=1;static bool primed=false;const int want=3000;int have=(int)(w-r);if(!primed&&have>=want)primed=true;double goal=1+std::max(-.012,std::min(.012,(have-want)/(double)want*.012));rate+=(goal-rate)*.05;
    for(uint32_t i=0;i<c;i++){if(primed&&w-r>=2){const int16_t*p=ring+(r&32767)*2,*q=ring+((r+1)&32767)*2;hl=(p[0]+(q[0]-p[0])*fr)/32768.f;hr=(p[1]+(q[1]-p[1])*fr)/32768.f;fr+=rate;while(fr>=1&&w-r>=2){fr-=1;r++;}}else{if(primed){primed=false;gaps++;}hl*=.995f;hr*=.995f;}L[i]=hl;R[i]=hr;}rd.store(r);return noErr;}];[ae attachNode:n];[ae connect:n to:ae.mainMixerNode format:f];
#if TARGET_OS_SIMULATOR
  if(!NSProcessInfo.processInfo.environment[@"LB_SOUND"])ae.mainMixerNode.outputVolume=0;   // checks on the Mac make no sound
#endif
  [ae startAndReturnError:nil];
  static bool watching=false;if(!watching){watching=true;__weak GameVC* me=self;for(NSString* q in @[AVAudioEngineConfigurationChangeNotification,AVAudioSessionInterruptionNotification])[NSNotificationCenter.defaultCenter addObserverForName:q object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification* k){GameVC* s=me;NSNumber* ty=k.userInfo[AVAudioSessionInterruptionTypeKey];if(!s||!s->running||!s->active||(ty&&ty.unsignedIntegerValue==AVAudioSessionInterruptionTypeBegan))return;[AVAudioSession.sharedInstance setActive:YES error:nil];if(!s->ae.running)[s->ae startAndReturnError:nil];[s note:s->ae.running?"sound restarted":"sound NOT running"];}];}}
-(void)controllers{BOOL c=NO;for(GCController* g in GCController.controllers)if(g.extendedGamepad)c=YES;
#if TARGET_OS_SIMULATOR
  c=NSProcessInfo.processInfo.environment[@"LB_PAD"]!=nil;   // test: as if a controller were connected
#endif
  if(c!=padC&&running)[self say:c?"Controller connected":"Controller gone"];padC=c;[self mode];}
// During a real-time fight the pad shows the moves even with a gamepad connected, because of their waiting times.
-(void)palm{static int told=0,hand=1;if(!feel){feel=[UISelectionFeedbackGenerator new];NSString* e=NSProcessInfo.processInfo.environment[@"LB_HAND"];hand=e?e.intValue:1;}engineHand(classic?0:hand);pad.hand=engineHandOn();map.userInteractionEnabled=!pad.hand;const UIEdgeInsets i=self.view.safeAreaInsets;engineHandScale(gv.contentScaleFactor);engineHandSafe(i.left,i.top,i.right,i.bottom);{const CGRect c=pad.cam;if(CGRectIsNull(c)||CGRectIsEmpty(c))engineHandCam(0,0,0,0);else engineHandCam(CGRectGetMinX(c),CGRectGetMinY(c),CGRectGetMaxX(c),CGRectGetMaxY(c));}if(engineHandSettings()&&!cfg.open)[self menu];if(engineHandTicks()!=told){told=engineHandTicks();if(!padC)[feel selectionChanged];}}   // the menus made for a hand
-(void)mode{BOOL f=running&&engineRtPhase()>=0;pad.noStick=padC;pad.hidden=!running;pad.bare=padC;if(f!=pad.fight)pad.fight=f;[pad setNeedsLayout];}
-(void)surface{CGSize z=gv.bounds.size;int nw=z.width*gv.contentScaleFactor,nh=z.height*gv.contentScaleFactor;if(nw==w&&nh==h&&fb)return;if(fb){glDeleteFramebuffers(1,&fb);glDeleteRenderbuffers(1,&rb);}glGenFramebuffers(1,&fb);glGenRenderbuffers(1,&rb);glBindRenderbuffer(GL_RENDERBUFFER,rb);[ctx renderbufferStorage:GL_RENDERBUFFER fromDrawable:(CAEAGLLayer*)gv.layer];glBindFramebuffer(GL_FRAMEBUFFER,fb);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);w=nw;h=nh;}
// ---- the controller ----
// Which of the two lies below differs from maker to maker, and so does taste: the settings say which one is A. The game itself never knows.
-(BOOL)rightIsA{return [NSUserDefaults.standardUserDefaults integerForKey:@"buttons"]==2;}
#if TARGET_OS_SIMULATOR
-(uint32_t)pretended{static NSArray* l=nil;if(!l)l=[NSProcessInfo.processInfo.environment[@"LB_PAD"] componentsSeparatedByString:@","]?:@[];uint32_t k=0;for(NSString* q in l){NSArray* a=[q componentsSeparatedByString:@"@"];if(a.count<2)continue;NSInteger at=[a[1] integerValue],n=a.count>2?[a[2] integerValue]:4;if(padT>=at&&padT<at+n)k|=1u<<[a[0] intValue];}return k;}   // test: LB_PAD="bit@picture@pictures,...", bits: 0 below, 1 right, 2 left, 3 above, 4 options, 5 menu, 6 L, 7 R, 8 LT, 9 RT, 10 left stick, 11 right stick, 12 up, 13 down, 14 left, 15 right
#endif
-(uint32_t)padRaw{uint32_t k=0;for(GCController* c in GCController.controllers){GCExtendedGamepad* g=c.extendedGamepad;if(!g)continue;GCControllerButtonInput* b[16]={g.buttonA,g.buttonB,g.buttonX,g.buttonY,g.buttonOptions,g.buttonMenu,g.leftShoulder,g.rightShoulder,g.leftTrigger,g.rightTrigger,g.leftThumbstickButton,g.rightThumbstickButton,g.dpad.up,g.dpad.down,g.dpad.left,g.dpad.right};for(int n=0;n<16;n++)if(b[n].pressed)k|=1u<<n;}
#if TARGET_OS_SIMULATOR
  k|=[self pretended];
#endif
  return k;}
-(void)padStick:(float&)x :(float&)y{x=y=0;for(GCController* c in GCController.controllers){GCExtendedGamepad* g=c.extendedGamepad;if(!g)continue;const float a=g.leftThumbstick.xAxis.value,b=-g.leftThumbstick.yAxis.value;if(a*a+b*b>=.04f){x=a;y=b;}}if(!x&&!y){const uint32_t k=[self padRaw];x=(k>>15&1)-(float)(k>>14&1);y=(k>>13&1)-(float)(k>>12&1);}}
-(uint32_t)padKeys{const uint32_t r=[self padRaw];const BOOL e=[self rightIsA];uint32_t k=0;if(r&1)k|=e?KB:KA;if(r&2)k|=e?KA:KB;if(r&16)k|=KSel;if(r&32)k|=KStart;if(r&64)k|=KL;if(r&128)k|=KR;float x,y;[self padStick:x :y];if(x>.5)k|=KRight;if(x<-.5)k|=KLeft;if(y<-.5)k|=KUp;if(y>.5)k|=KDown;return k;}
// Once for every picture: the buttons that are not the game's own, and everything while the settings are open
-(void)padOnce{padT++;static uint32_t was=0;const uint32_t r=[self padRaw],fresh=r&~was;was=r;ltHeld=(r&256)&&engineRtPhase()<0&&!cfg.open;
  if(fresh&2048){if(cfg.open)cfg.close();else [self menu];}
  else if(fresh&1024&&!cfg.open&&engineRtPhase()<0){cfg.set("run",!pad.run);[self say:pad.run?"Always running":"Running only while the button is held"];}
  if(cfg.open){cfg.keys([self padKeys]);return;}
  const BOOL press=fresh&(1|2|512);if(press&&!pad.fight){if(mapOpen)[self map:NO];else if(fresh&512)[self map:YES];}}
-(RtInput)fightKeys{if(!pad.fight)return RtInput();RtInput o=[pad fightInput];float x,y;[self padStick:x :y];if(x||y){o.mx=x;o.my=y;}const uint32_t r=[self padRaw];if(!(r&0xfff))shutF=NO;static BOOL was=NO;
  if(!shutF){for(int n=0;n<4;n++)if(r&1u<<n)o.move=n+1;o.dodge|=(r&(128|512))!=0;o.back|=(r&(64|256))!=0;o.bag|=(r&16)!=0;o.run|=(r&32)!=0;
    if((engineRtPhase()==8||engineChoosing())&&r&0xfff){const uint32_t k=[self padKeys];o.move=k&KB?2:k&(KA|KStart)?1:0;o.dodge=o.back=o.run=false;}   // a creature changes its shape: only yes and no
    const BOOL yes=(r&(1|128|512))||([self padKeys]&KA);o.go|=yes&&!was;was=yes;}else was=YES;   // what is still held from walking or from the settings does nothing until it was let go once
#if TARGET_OS_SIMULATOR
  for(NSString* q in pokes){NSArray* a=[q componentsSeparatedByString:@"@"];if(a.count==2&&[a[1] integerValue]==fs)[pad poke:a[0]];}
  {NSDictionary* v=NSProcessInfo.processInfo.environment;if(v[@"LB_OFF"]&&[v[@"LB_OFF"] integerValue]==fs)[NSUserDefaults.standardUserDefaults setBool:NO forKey:@"live"];if(v[@"LB_OLD"]&&[v[@"LB_OLD"] integerValue]==fs)classic=YES;static int was=-2;if(engineRtPhase()!=was){was=engineRtPhase();[self note:[NSString stringWithFormat:@"fight step %ld phase %d",(long)fs,was].UTF8String];}}
  if(o.mx||o.my||o.move||o.dodge||o.back||o.bag||o.run)[self note:[NSString stringWithFormat:@"input %ld stick %.2f,%.2f move %d dodge %d back %d bag %d run %d phase %d",(long)fs,o.mx,o.my,o.move,o.dodge,o.back,o.bag,o.run,engineRtPhase()].UTF8String];
#endif
  fs++;return o;}
-(uint32_t)keys{uint32_t q=[self padKeys];if(mapOpen||mapHeld){mapHeld=mapOpen||(q&(KA|KB));return 0;}uint32_t k=pad.hidden||pad.fight?0:pad.keys;shutK&=q;k|=q&~shutK;if(pad.run&&(engineFreeNow()||(k&ARROWS))&&engineWalking()==2)k^=KB;   // always running: then the button walks instead
  if(script){NSInteger f=sf;for(NSString* t in script){if(t.length<2)continue;NSInteger n=[t substringFromIndex:1].integerValue;if(f<n){const char* nm="ABsSRLUDrl";const char* q=strchr(nm,[t characterAtIndex:0]);return q&&[t characterAtIndex:0]!='_'?1u<<(q-nm):0;}f-=n;}}return k;}
// where the hero is to walk: the thumb, or the stick or cross of a gamepad
-(void)steer{CGPoint p=mapOpen||mapHeld||pad.hidden?CGPointZero:pad.walk;if(!mapOpen&&!mapHeld){float x,y;[self padStick:x :y];if(x||y)p=CGPointMake(x,y);}engineStick(p.x,p.y);
#if TARGET_OS_SIMULATOR
  if((p.x||p.y)&&sf%10==0)[self note:[NSString stringWithFormat:@"walk %ld stick %.2f,%.2f %s",(long)sf,p.x,p.y,engineFreeLine().c_str()].UTF8String];
#endif
}
-(BOOL)mapIsOpen{return mapOpen;}
-(void)map:(BOOL)on{if(on==mapOpen||(on&&CGRectIsEmpty(map.spot)))return;mapOpen=map.open=on;mapFor=0;[pad letGo];[[[UIImpactFeedbackGenerator alloc]initWithStyle:UIImpactFeedbackStyleLight]impactOccurred];[UIView animateWithDuration:.2 animations:^{self->pad.alpha=on?0:1;}];}
// where the map goes: the upper right corner, but beside the camera on the open phone and under it on the closed one
-(void)mapBox:(float)s{if(classic||![self on:@"map"]){engineMap(nullptr,false);map.spot=CGRectZero;if(mapOpen)[self map:NO];return;}
  CGSize z=self.view.bounds.size;UIEdgeInsets i=self.view.safeAreaInsets;CGRect cam=pad.cam;const BOOL large=MIN(z.width,z.height)>=560,has=!CGRectIsNull(cam)&&!CGRectIsEmpty(cam);if(has){i.left=i.right=0;i.top=MIN(i.top,12);}CGFloat r=z.width-i.right-14,t=i.top+14,mw=large?168:128,mh=large?132:106,x0=i.left+20,y0=i.top+12,x1=z.width-i.right-20,y1=pad.laptop?CGRectGetMinY(pad.fold)-12:z.height-MAX(i.bottom,16);
  if(has&&CGRectIntersectsRect(CGRectMake(r-mw-6,t-6,mw+12,mh+12),cam)){if(z.width>=600){r=CGRectGetMinX(cam)-8;x1=MIN(x1,r);}else{t=CGRectGetMaxY(cam)+6;y0=CGRectGetMaxY(cam)-26;}}
  MapBox b{(float)(r*s),(float)(t*s),(float)mw,(float)mh,s,(float)(x0*s),(float)(y0*s),(float)(x1*s),(float)(y1*s)};engineMap(&b,mapOpen);}
-(void)mapAfter:(float)s{float o[4];int st=engineMapSeen(o);map.frame=self.view.bounds;map.spot=st?CGRectMake(o[0]/s,o[1]/s,o[2]/s,o[3]/s):CGRectZero;if(mapOpen&&++mapFor>20&&st!=2)[self map:NO];   // a trainer came or somebody talks: the game goes on
}
-(BOOL)live{NSNumber* n=[NSUserDefaults.standardUserDefaults objectForKey:@"live"];return n?n.boolValue:YES;}
-(void)showSpeed:(BOOL)on{[NSUserDefaults.standardUserDefaults setBool:on forKey:@"speed"];if(!on){[speed removeFromSuperview];speed=nil;return;}if(speed)return;speed=[UILabel new];speed.font=[UIFont monospacedDigitSystemFontOfSize:11 weight:UIFontWeightSemibold];speed.textColor=UIColor.whiteColor;speed.backgroundColor=[UIColor colorWithWhite:0 alpha:.55];speed.text=@" measuring ";speed.userInteractionEnabled=NO;[self.view addSubview:speed];}
// The step that worked last time on this screen (inner and outer are remembered apart)
-(void)pickStep{big=self.view.bounds.size.width*self.view.bounds.size.height>450000;NSNumber* k=[NSUserDefaults.standardUserDefaults objectForKey:big?@"sharp_inner":@"sharp_outer"];[self useStep:k?k.intValue:1];}
-(void)useStep:(int)n{step=MAX(0,MIN(STEPS-1,n));secs=quick=late=busy=ticks=0;fpsT=fpsN=0;
  if(LADDER){gv.contentScaleFactor=STEP[step].px/(pretend?3:1);rs=STEP[step].rs;engineQuality(ql=STEP[step].q);}
  link.preferredFrameRateRange=CAFrameRateRangeMake(STEP[step].hz,STEP[step].hz,STEP[step].hz);[NSUserDefaults.standardUserDefaults setInteger:step forKey:big?@"sharp_inner":@"sharp_outer"];}
// Once a second: did frames come late, or was the graphics chip still busy when the next frame began?
-(void)judge{double now=CACurrentMediaTime();NSProcessInfoThermalState heat=NSProcessInfo.processInfo.thermalState;double fps=fpsN/MAX(.01,fpsT);NSLog(@"LB fps %.1f late %d busy %d/%d %dx%d step %d heat %d gaps %d",fps,late,busy,ticks,w,h,step,(int)heat,gaps.load());
  [self note:[NSString stringWithFormat:@"second: fps %.1f late %d busy %d/%d step %d sound store %d gaps %d",fps,late,busy,ticks,step,(int)(wr.load()-rd.load()),gaps.load()].UTF8String];
  if(speed){static const char* hn[4]={"cool","warm","hot","very hot"};speed.text=[NSString stringWithFormat:@" %.0f fps  late %d  busy %d%%  %dx%d  step %d  %s  sound gaps %d ",fps,late,ticks?busy*100/ticks:0,w,h,step+1,hn[MIN(3,(int)heat)],gaps.load()];[speed sizeToFit];CGRect f=pad.freeArea;speed.center=CGPointMake(CGRectGetMidX(f),!pad.fight?CGRectGetMinY(f)+speed.bounds.size.height/2+4:pad.laptop?CGRectGetMinY(pad.fold)-14:self.view.bounds.size.height-13);if(!CGRectIsEmpty(map.spot)&&!mapOpen&&CGRectIntersectsRect(CGRectInset(speed.frame,-4,-4),map.spot))speed.center=CGPointMake(speed.center.x,CGRectGetMaxY(map.spot)+speed.bounds.size.height/2+8);[self.view bringSubviewToFront:speed];}
  [self keepHour];
  secs++;BOOL hot=heat>=NSProcessInfoThermalStateSerious,bad=late>=3||busy*4>ticks;static int badRun=0;static double hotAt=0;static int lived=0;if(pretend){lived++;bad=lived<=pretend;if(lived==1)holdUp=6;}
  if(LADDER&&!pad.fast&&!ltHeld&&!cfg.open&&secs>1){badRun=bad?badRun+1:0;if((badRun>=(secs<12?1:2)||(hot&&now-hotAt>30))&&step<STEPS-1){if(hot)hotAt=now;badRun=0;if(climbAt>0&&now-climbAt<30)holdUp=MIN(900,holdUp*2);climbAt=0;downAt=now;[self useStep:step+1];return;}
    quick=late==0&&busy==0&&heat<NSProcessInfoThermalStateFair+1&&!bad?quick+1:0;if(quick>=(pretend?4:20)&&step>0&&now-downAt>holdUp){climbAt=now;[self useStep:step-1];return;}}
  fpsT=fpsN=late=busy=ticks=0;}
-(void)tick:(CADisplayLink*)dl{if(!running||!active)return;static int look=0;if(look<20||look%30==0){CGRect f,c;[self regions:&f cam:&c];if(!CGRectEqualToRect(f,pad.fold)||!CGRectEqualToRect(c,pad.cam))[self fit];if((self.view.bounds.size.width*self.view.bounds.size.height>450000)!=big)[self pickStep];}look++;
  // The game advances by whole screen refreshes: one step per shown frame at 60, two at 30. Never by a clock, which would sometimes give 0 or 2.
  const int per=60/STEP[step].hz;double t=dl.targetTimestamp,e=tgt>0?(t-tgt)*60:per;tgt=t;double dt=MIN(.1,e/60);int whole=(int)lround(e);if(fabs(e-whole)>.08){acc+=e-whole;if(fabs(acc)>=1){whole+=acc>0?1:-1;acc=0;}}int n=MAX(1,MIN(4,whole));if(n>per&&!pad.fast&&!ltHeld)late++;if(pad.fast)n=4*per;
#if TARGET_OS_SIMULATOR
  {static int k=0;NSDictionary* v=NSProcessInfo.processInfo.environment;NSArray* d=[v[@"LB_DUEL"] componentsSeparatedByString:@":"];if(++k==(d.count>3?[d[3] intValue]:2)&&d){engineRealtime(true,false);engineDuel([d[0] UTF8String],[d[1] UTF8String]);int n=d.count>2?[d[2] intValue]:150;static int16_t junk[8192];for(int i=0;i<n;i++){engineStep(0);engineAudio(junk,4096);}}}   // test: jump into a fight, a number of steps in
#endif
  static int16_t ab[8192];int was=engineRtPhase();if(was>=0&&self.presentedViewController){tgt=0;return;}[self padOnce];if(cfg.open)n=0;else if(ltHeld&&!pad.fast)n=4*per;if(was>=0&&pad.fast)n=MIN(n,per);engineRealtime([self live]&&!classic,false);engineRtSelf([self on:@"self"]);engineFree(!classic&&[self on:@"free"]);engineHeal(!classic);engineStarter(!classic);engineDoorways(!classic);if(was<0)engineLook([self on:@"look"]);engineWild(!classic&&[self on:@"roam"],!classic&&[self on:@"mate"]);for(int i=0;i<n;i++){
#if TARGET_OS_SIMULATOR
    for(NSString* q in touches){NSArray* a=[q componentsSeparatedByString:@"@"];if(a.count!=2||[a[1] integerValue]!=sf)continue;NSArray* b=[a[0] componentsSeparatedByString:@","];CGPoint p=CGPointMake([b[1] doubleValue],[b[2] doubleValue]);if([map pointInside:p withEvent:nil]){if([b[3] intValue]==2)map.onTap();}else [pad poke:a[0]];}   // test: pretended fingers at a step of the game, also while walking
    {NSString* q=NSProcessInfo.processInfo.environment[@"LB_WILD"];if(q&&q.integerValue==sf)engineTestWild();}   // test: at this step a real wild creature comes, if the hero stands in tall grass
#endif
    if(engineRtPhase()>=0){RtInput q=[self fightKeys];if(classic||![self live])q.bag=true;engineRtInput(q);}[self steer];engineStep([self keys]);sf++;[self palm];int c=engineAudio(ab,4096);uint32_t a=wr.load();if(a-rd.load()<8000){for(int j=0;j<c;j++){ring[(a&32767)*2]=ab[j*2];ring[(a&32767)*2+1]=ab[j*2+1];a++;}wr.store(a);}}
  [EAGLContext setCurrentContext:ctx];if(fence){ticks++;if(glClientWaitSync(fence,0,0)==GL_TIMEOUT_EXPIRED)busy++;glDeleteSync(fence);fence=0;}[self surface];if(w<8||h<8)return;{static int off=0;off=engineWalking()?0:off+1;if(!off)pad.onMap=YES;else if(off>24)pad.onMap=NO;const BOOL ask=engineTalks()||(off>24&&engineRtPhase()<0)||(!engineFreeNow()&&(classic||![self on:@"free"]));if(ask)pad.arrows=YES;else if(engineFreeNow())pad.arrows=NO;}   // a door or a short dark moment does not change the buttons
  {static BOOL healing=NO;const BOOL now=engineHealShows();if(now!=healing){healing=now;[UIView animateWithDuration:.2 delay:0 options:UIViewAnimationOptionAllowUserInteraction|UIViewAnimationOptionBeginFromCurrentState animations:^{self->pad.alpha=self->cfg.open?0:now?.02:self->mapOpen?0:1;} completion:nil];}}/* the buttons are not in the way of the list; .02 and not 0, or no finger would reach them */if((engineRtPhase()>=0)!=pad.fight){[self mode];[pad layoutIfNeeded];}if(pad.fight){RtPadInfo q;engineRtPad(q);if(q.go[2]>0&&pad.laptop){const float k=(pad.fold.origin.y)/MAX(1,pad.bounds.size.height);q.go[1]*=k;q.go[3]*=k;q.stop[1]*=k;q.stop[3]*=k;q.name[1]*=k;q.name[3]*=k;}
    if(pad.laptop){   // half folded the picture is only the upper half
      const float k=pad.fold.origin.y/MAX(1,pad.bounds.size.height);
      for(auto& c:q.card){c[1]*=k;c[3]*=k;}
      q.cardBack[1]*=k;q.cardBack[3]*=k;
    }
    [pad show:q];}float s=gv.contentScaleFactor;CGRect f=pad.freeArea;if(pad.fight){RtLook k=pad.look;k.k*=s;k.plateX*=s;k.plateY*=s;k.toastX*=s;k.toastY*=s;for(int n=0;n<8;n++){k.bx[n]*=s;k.by[n]*=s;k.br[n]*=s;}for(int n=0;n<2;n++){k.fromA[n]*=s;k.fromB[n]*=s;}{const uint32_t r=[self padRaw];k.held=pad.heldBits|(r&15)|(r&(128|512)?16:0)|(r&(64|256)?32:0)|(r&32?64:0)|(r&16?128:0);}engineRtLook(&k);[self hints];}int low=pad.laptop?h-(int)(CGRectGetMinY(pad.fold)*s):0;if(low<0||low>h-8)low=0;EngineView v{w,h-low,(float)f.origin.x*s,(float)f.origin.y*s,(float)CGRectGetMaxX(f)*s,(float)CGRectGetMaxY(f)*s,rs,low};[self mapBox:s];EngineInfo inf=engineRender(fb,v,tod,zoom,classic);[self mapAfter:s];[self over:s low:low];
#if TARGET_OS_SIMULATOR
  FILE* lf=fopen(P(@"log.txt").UTF8String,"a");int pk=0;for(int z=0;z<65536;z++)pk=std::max(pk,std::abs((int)ring[z]));fprintf(lf,"LB frame world %d battle %d cam %.0f,%.0f sprites %d step %ld pad %d pads %lu sound %d peak %d played %u\n",inf.world,inf.battle,inf.camX,inf.camY,inf.sprites,(long)sf,!pad.hidden,(unsigned long)GCController.controllers.count,ae.running,pk,rd.load());fclose(lf);
#endif
 fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);glBindRenderbuffer(GL_RENDERBUFFER,rb);[ctx presentRenderbuffer:GL_RENDERBUFFER];fpsT+=dt;fpsN++;if(fpsT>=1){[self judge];static int kept=0;if(++kept%60==0&&!inf.battle&&engineRtPhase()<2)engineState(resumePath().UTF8String,true);}}
-(BOOL)on:(NSString*)key{id v=[NSUserDefaults.standardUserDefaults objectForKey:key];return v?[v boolValue]:YES;}   // switches of the menu that are on until someone turns them off
// "Main screen": straight to the game's own list with Continue and New Game. The place is kept with everything that was not saved, and one press never leaves the game by itself
-(void)endFight{[EAGLContext setCurrentContext:ctx];for(int i=0;i<900&&engineRtPhase()>=2;i++){if(engineRtPhase()==8){RtInput q{};q.go=i%20<2;engineRtInput(q);}engineStep(0);}}   // a fight that is just ending ends first, so that what is kept is the ordinary game
-(void)goHome{[self endFight];if(engineBegun()&&!engineKeep(keptPath().fileSystemRepresentation)){[self tell:@"That did not work" more:@"This place could not be kept, perhaps the phone is full. Your game continues as before."];return;}
  const int at=engineTitle();[self note:[NSString stringWithFormat:@"main screen %d",at].UTF8String];tgt=0;}
-(void)goBack{[self endFight];const BOOL other=engineBegun();const bool ok=engineBack(keptPath().fileSystemRepresentation);[self note:ok?"back to the kept place":"no way back"];tgt=0;if(!ok){[self tell:@"That did not work" more:@"The kept place could not be opened. Your game continues as before."];return;}
  if(engineState(resumePath().UTF8String,true)&&!other)for(NSString* f in @[keptPath(),[keptPath() stringByAppendingString:@".sav"]])[NSFileManager.defaultManager removeItemAtPath:f error:nil];}   // nothing else was played meanwhile: the place is no longer kept, one stands in it
// ---- the settings (settings.h; drawn by deskui.h). The game stands still behind them ----
-(void)setUp{__weak GameVC* me=self;cfg.most=4;
  cfg.get=[me](const std::string& k)->float{GameVC* v=me;NSUserDefaults* u=NSUserDefaults.standardUserDefaults;NSString* n=@(k.c_str());if(!v)return 0;if(k=="time")return v->tod;if(k=="zoom")return v->zoom;if(k=="classic")return v->classic;if(k=="speed")return v->speed!=nil;if(k=="run")return v->pad.run;if(k=="buttons")return [u integerForKey:n]==2?2:1;return [v on:n];};
  cfg.set=[me](const std::string& k,float x){GameVC* v=me;NSUserDefaults* u=NSUserDefaults.standardUserDefaults;NSString* n=@(k.c_str());if(!v)return;if(k=="time"){v->tod=(int)x;[u setInteger:v->tod forKey:@"timeOfDay"];}else if(k=="zoom"){v->zoom=x;[u setFloat:x forKey:n];}else if(k=="classic")v->classic=x!=0;else if(k=="speed")[v showSpeed:x!=0];else if(k=="buttons")[u setInteger:(int)x forKey:n];else{[u setBool:x!=0 forKey:n];if(k=="run"){v->pad.run=x!=0;[v->pad setNeedsLayout];}}};
  cfg.creatures=[]{return engineMovesOn();};cfg.keptPlace=[]{return (bool)[NSFileManager.defaultManager fileExistsAtPath:keptPath()];};
  cfg.goHome=[me]{[me goHome];};cfg.goBack=[me]{[me goBack];};cfg.pickGame=cfg.pickCreatures=[me]{[me pick];};
  cfg.closed=[me]{GameVC* v=me;if(!v)return;v->shutK=~0u;v->shutF=YES;v->tgt=0;v->setTap.hidden=YES;v->speed.hidden=NO;[UIView animateWithDuration:.15 animations:^{v->pad.alpha=v->mapOpen?0:1;}];};
  cfg.foot=[me]{GameVC* v=me;return std::string(v&&v->padC?"A  choose     B  back     L R  pages":"");};
  cfg.buttons=[me]{const bool e=[me rightIsA];typedef std::array<std::string,2> R;return std::vector<R>{R{"Move","left stick or cross"},R{"Talk, confirm (A)",e?"right button":"lower button"},R{"Back, run (B)",e?"lower button":"right button"},R{"Always run, on and off","press the left stick"},R{"Game menu, item","menu, options"},R{"Battle: moves","the four buttons"},R{"Battle: dodge, next Pok\u00e9mon","R, L"},R{"Battle: bag, flee","options, menu"},R{"Map, faster","right, left trigger"},R{"Settings","press the right stick"}};};}
-(void)open:(const char*)page tab:(int)t words:(NSString*)w head:(NSString*)h{if(!running)return;[pad letGo];if(mapOpen)[self map:NO];cfg.show(page,t,w?w.UTF8String:"",h?h.UTF8String:"");setTap.hidden=NO;[self.view bringSubviewToFront:setTap];speed.hidden=YES;[UIView animateWithDuration:.15 animations:^{self->pad.alpha=0;}];}
-(void)menu{[self open:"" tab:-1 words:nil head:nil];}
-(void)setTouch:(CGPoint)p up:(BOOL)up{const float s=gv.contentScaleFactor;if(!cfg.open)return;if(!up){cfg.over(p.x*s,p.y*s);return;}[[[UIImpactFeedbackGenerator alloc]initWithStyle:UIImpactFeedbackStyleLight]impactOccurredWithIntensity:.6];cfg.tap(p.x*s,p.y*s);}
-(void)say:(const char*)t{say=t;sayT=1.8f;}
// a finger on one of the game's own windows; with a controller there is a button "Back" for it, because A and B are not on the screen
-(BOOL)game:(int)ph at:(CGPoint)p{const float s=gv.contentScaleFactor;if(ph==0&&backThere&&CGRectContainsPoint(CGRectInset([self backRect],-8,-8),p)){engineTouchBack();return YES;}return engineTouch(ph,p.x*s,p.y*s);}
-(CGRect)backRect{CGRect m=pad.bMenu;return CGRectMake(CGRectGetMaxX(m)+12,m.origin.y,84,34);}
// names on the buttons of a fight, while a controller plays
-(void)hints{if(!padC||![self on:@"hints"]){engineDeskHints(nullptr);return;}const BOOL e=[self rightIsA];const char* const a[8]={"A","B","X","Y","R","L","menu","options"},*const b[8]={"B","A","Y","X","R","L","menu","options"};engineDeskHints(e?b:a);}
// what lies over the finished picture: the settings, a short message, "Back"
-(void)over:(float)s low:(int)low{const CGRect B=self.view.bounds;UIEdgeInsets i=self.view.safeAreaInsets;const BOOL has=!CGRectIsNull(pad.cam)&&!CGRectIsEmpty(pad.cam),fold=!CGRectIsNull(pad.fold);
  if(cfg.open){DeskPanel p=cfg.panel();if(has){i.left=i.right=0;i.top=MIN(i.top,12);}CGRect a=UIEdgeInsetsInsetRect(B,i);if(fold){if(pad.laptop)a.size.height=CGRectGetMinY(pad.fold)-a.origin.y;else a.size.width=CGRectGetMinX(pad.fold)-a.origin.x;}   // half folded: all of it on one side of the crease
    if(has){const CGFloat pw=MIN(a.size.width,656),ph=MIN(a.size.height,360);if(CGRectIntersectsRect(CGRectMake(CGRectGetMidX(a)-pw/2,CGRectGetMidY(a)-ph/2,pw,ph),pad.cam)){if(a.size.width>a.size.height)a=CGRectInset(a,CGRectGetMidX(pad.cam)>CGRectGetMidX(a)?CGRectGetMaxX(a)-CGRectGetMinX(pad.cam):CGRectGetMaxX(pad.cam)-a.origin.x,0);else{const CGFloat y=CGRectGetMaxY(pad.cam);a.size.height-=y-a.origin.y;a.origin.y=y;}}}   // beside the camera
    p.k=s*MIN(1.f,MIN((float)a.size.width/390,(float)a.size.height/330));p.l=a.origin.x*s;p.t=a.origin.y*s;p.r=CGRectGetMaxX(a)*s;p.b=CGRectGetMaxY(a)*s;engineDeskDraw(fb,w,h,p);}
  backThere=pad.bare&&!engineHandOn()&&!cfg.open&&engineRtPhase()<0&&engineTouchCanBack();if(backThere){const CGRect r=[self backRect];engineDeskBack(fb,w,h,r.origin.x*s,r.origin.y*s,s);}
  if(sayT>0&&!cfg.open){engineDeskLine(fb,w,h,say.c_str(),MIN(1.f,sayT*2),true,s,engineTouchKind()?low+(h-low)*.8f:MAX((float)low,(float)(B.size.height-CGRectGetMaxY(pad.freeArea))*s));sayT-=1/60.f;}}
-(void)note:(const char*)s{
#if TARGET_OS_SIMULATOR
  FILE* lf=fopen(P(@"log.txt").UTF8String,"a");fprintf(lf,"LB %s at step %ld\n",s,(long)sf);fclose(lf);
#endif
}
-(void)keepHour{if(running&&engineBegun())[NSUserDefaults.standardUserDefaults setFloat:engineClock() forKey:@"clock"];}   // the hour of the day waits until the next visit
-(void)suspend{if(!running)return;[self endFight];
  [self note:[NSString stringWithFormat:@"stored, phase %d",engineRtPhase()].UTF8String];active=NO;link.paused=YES;[pad letGo];[self keepHour];engineState(resumePath().UTF8String,true);[EAGLContext setCurrentContext:ctx];glFinish();[ae pause];}
-(void)resume{if(!running)return;[self note:"running again"];active=YES;link.paused=NO;tgt=0;[ae startAndReturnError:nil];}
@end
@interface SceneDelegate:UIResponder<UIWindowSceneDelegate> @property(strong,nonatomic) UIWindow* window;@end
@implementation SceneDelegate -(void)scene:(UIScene*)s willConnectToSession:(UISceneSession*)a options:(UISceneConnectionOptions*)o{_window=[[UIWindow alloc]initWithWindowScene:(UIWindowScene*)s];_window.rootViewController=[GameVC new];[_window makeKeyAndVisible];}-(void)sceneWillResignActive:(UIScene*)s{[(GameVC*)_window.rootViewController suspend];}-(void)sceneDidEnterBackground:(UIScene*)s{[(GameVC*)_window.rootViewController suspend];}-(void)sceneDidBecomeActive:(UIScene*)s{[(GameVC*)_window.rootViewController resume];}@end
@interface AppDelegate:UIResponder<UIApplicationDelegate> @end @implementation AppDelegate @end
int main(int c,char** v){@autoreleasepool{return UIApplicationMain(c,v,nil,NSStringFromClass(AppDelegate.class));}}

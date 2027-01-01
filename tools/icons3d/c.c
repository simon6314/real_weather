// 我的帳本角色：SDF 立體渲染（正交、軟陰影、AO）。用法: ./c 角色 服裝 姿勢 每單位像素 輸出.rgba
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef struct{float x,y,z;}V; typedef struct{V a,b,c;}M; // M 的列
#define v(a,b,c) ((V){(a),(b),(c)})
static inline V ad(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);} static inline V sb(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V ml(V a,float s){return v(a.x*s,a.y*s,a.z*s);} static inline V mv(V a,V b){return v(a.x*b.x,a.y*b.y,a.z*b.z);}
static inline float dt(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static inline float ln(V a){return sqrtf(dt(a,a));}
static inline V nr(V a){return ml(a,1/(ln(a)+1e-9f));} static inline V cr(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline V mx(V a,V b,float t){return ad(ml(a,1-t),ml(b,t));}
static inline float cl(float x,float a,float b){return x<a?a:x>b?b:x;} static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static inline V tr(M m,V p){return v(dt(m.a,p),dt(m.b,p),dt(m.c,p));}
static inline V ti(M m,V p){return v(m.a.x*p.x+m.b.x*p.y+m.c.x*p.z,m.a.y*p.x+m.b.y*p.y+m.c.y*p.z,m.a.z*p.x+m.b.z*p.y+m.c.z*p.z);}
static M mm(M a,M b){V x=ti(b,a.a),y=ti(b,a.b),z=ti(b,a.c);return(M){x,y,z};}
static M rot(float rx,float ry,float rz){float c,s;rx*=.0174533f;ry*=.0174533f;rz*=.0174533f;
 c=cosf(rx),s=sinf(rx);M X={v(1,0,0),v(0,c,-s),v(0,s,c)};c=cosf(ry),s=sinf(ry);M Y={v(c,0,s),v(0,1,0),v(-s,0,c)};c=cosf(rz),s=sinf(rz);M Z={v(c,-s,0),v(s,c,0),v(0,0,1)};return mm(Y,mm(X,Z));}
typedef struct{M m;V t;}F; static V fw(F f,V p){return ad(f.t,tr(f.m,p));} static F fr(F f,V p,M m){return(F){mm(f.m,m),fw(f,p)};}
static V hx(unsigned c){return v(powf((c>>16&255)/255.f,2.2f),powf((c>>8&255)/255.f,2.2f),powf((c&255)/255.f,2.2f));}
enum{ELL,CAP,BOX,TOR,PLN}; enum{UN,SUB,INT};
enum{SKIN,HAIR,CLOTH,TORSO,GLOSS,KNIT,METAL,GLASS,PROP,FUR,PLAIN,STRAW,FACE,LENS};
typedef struct{int ty,op;F f;V a,b;float r,r2,k,zs;}P;
typedef struct{int mat,n0,n,pat;V col,col2;V c;float R;}G;
static P ps[400];static G gs[120];static int np,ng;static F HF,TF;static int CH,OU,PO;static int torsoKind;static V shirtC,tieC;
static int grp(int mat,unsigned c){gs[ng]=(G){mat,np,0,0,hx(c),hx(c)};return ng++;}
static P*add(int ty,F f,V a,V b,float r,float r2,float k){P*p=&ps[np++];*p=(P){ty,UN,f,a,b,r,r2,k,1};gs[ng-1].n++;return p;}
static P*ell(F f,V c,V r,float k){F g=f;g.t=fw(f,c);return add(ELL,g,r,r,0,0,k);}
static P*ellr(F f,V c,V r,M m,float k){return ell(fr(f,c,m),v(0,0,0),r,k);}
static P*cap(F f,V a,V b,float r,float r2,float k){return add(CAP,f,a,b,r,r2,k);}
static P*box(F f,V c,V h,float r,float k){F g=f;g.t=fw(f,c);return add(BOX,g,h,h,r,0,k);}
static P*tor(F f,V c,M m,float R,float r,float k){return add(TOR,fr(f,c,m),v(0,0,0),v(0,0,0),R,r,k);}
static P*pln(F f,V n,float h,int op,float k){P*p=add(PLN,f,nr(n),n,h,0,k);p->op=op;return p;}
static inline float prim(const P*p,V w){V q=ti(p->f.m,sb(w,p->f.t));switch(p->ty){
 case ELL:{V r=p->a;float k0=ln(v(q.x/r.x,q.y/r.y,q.z/r.z)),k1=ln(v(q.x/(r.x*r.x),q.y/(r.y*r.y),q.z/(r.z*r.z)));return k0*(k0-1)/(k1+1e-6f);}
 case CAP:{q.z/=p->zs;V a=p->a,ba=sb(p->b,a),pa=sb(q,a);float h=cl(dt(pa,ba)/(dt(ba,ba)+1e-9f),0,1);return(ln(sb(pa,ml(ba,h)))-(p->r+(p->r2-p->r)*h))*(p->zs<1?p->zs:1)*.96f;}
 case BOX:{V d=v(fabsf(q.x)-p->a.x+p->r,fabsf(q.y)-p->a.y+p->r,fabsf(q.z)-p->a.z+p->r);V e=v(fmaxf(d.x,0),fmaxf(d.y,0),fmaxf(d.z,0));return ln(e)+fminf(fmaxf(d.x,fmaxf(d.y,d.z)),0)-p->r;}
 case TOR:{float a=sqrtf(q.x*q.x+q.z*q.z)-p->r;return sqrtf(a*a+q.y*q.y)-p->r2;}
 default:return dt(q,p->a)-p->r;}}
static inline float hsh(int x,int y,int z){unsigned h=x*374761393u+y*668265263u+z*2147483647u;h=(h^(h>>13))*1274126177u;return((h^(h>>16))&0xffff)/65535.f;}
static float ns(V p){int x=floorf(p.x),y=floorf(p.y),z=floorf(p.z);float a=p.x-x,b=p.y-y,c=p.z-z;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
#define L(p,q,t) ((p)+((q)-(p))*(t))
 return L(L(L(hsh(x,y,z),hsh(x+1,y,z),a),L(hsh(x,y+1,z),hsh(x+1,y+1,z),a),b),L(L(hsh(x,y,z+1),hsh(x+1,y,z+1),a),L(hsh(x,y+1,z+1),hsh(x+1,y+1,z+1),a),b),c);}
static float gd(const G*g,V w,int*pi){float d=1e9,bd=1e9;for(int i=g->n0;i<g->n0+g->n;i++){const P*p=&ps[i];float e=prim(p,w);
  if(p->op==UN){if(e<bd){bd=e;if(pi)*pi=i;}if(d>1e8)d=e;else if(p->k>0){float h=fmaxf(p->k-fabsf(d-e),0)/p->k;d=fminf(d,e)-h*h*p->k*.25f;}else d=fminf(d,e);}
  else{if(p->op==SUB)e=-e;if(p->k>0){float h=fmaxf(p->k-fabsf(d-e),0)/p->k;d=fmaxf(d,e)+h*h*p->k*.25f;}else d=fmaxf(d,e);}}
 if(d<.06f){if(g->mat==FUR){V q=v(w.x*17+w.y*3,w.y*11,w.z*17-w.y*3);d-=.02f*ns(q)+.009f*ns(ml(q,2.6f))-.012f;}
  else if(g->mat==KNIT){V q=ti(TF.m,sb(w,TF.t));d+=.0028f*sinf(atan2f(q.x,q.z)*44)*(.6f+.4f*sinf(q.y*150));}
  else if(g->mat==HAIR){V q=ti(HF.m,sb(w,HF.t));d+=.0022f*sinf(atan2f(q.x-.05f,q.z+.02f)*30+q.y*14+3*sinf(q.y*9));}}
 return d;}
static float mapx(V w){float d=1e9;for(int i=0;i<ng;i++){float b=ln(sb(w,gs[i].c))-gs[i].R;if(b>=d)continue;float e=gd(&gs[i],w,0);if(e<d)d=e;}return d;}
static float map(V w,int*gi,int*pi){float d=1e9;for(int i=0;i<ng;i++){float b=ln(sb(w,gs[i].c))-gs[i].R;if(b>=d||(!gi&&b>.12f&&(b<d?(d=b,1):1)))continue;int q=0;float e=gd(&gs[i],w,pi?&q:0);if(e<d){d=e;if(gi)*gi=i;if(pi)*pi=q;}}return d;}
static void bounds(void){for(int i=0;i<ng;i++){V lo=v(9,9,9),hi=v(-9,-9,-9);for(int j=gs[i].n0;j<gs[i].n0+gs[i].n;j++){P*p=&ps[j];if(p->op!=UN||p->ty==PLN)continue;V c[2];float r;int n=1;c[0]=p->f.t;
   if(p->ty==ELL)r=fmaxf(p->a.x,fmaxf(p->a.y,p->a.z));else if(p->ty==CAP){c[0]=fw(p->f,p->a);c[1]=fw(p->f,p->b);n=2;r=fmaxf(p->r,p->r2);}else if(p->ty==BOX)r=ln(p->a);else r=p->r+p->r2;
   for(int k=0;k<n;k++){lo=v(fminf(lo.x,c[k].x-r),fminf(lo.y,c[k].y-r),fminf(lo.z,c[k].z-r));hi=v(fmaxf(hi.x,c[k].x+r),fmaxf(hi.y,c[k].y+r),fmaxf(hi.z,c[k].z+r));}}
  gs[i].c=ml(ad(lo,hi),.5f);gs[i].R=ln(sb(hi,lo))*.5f+.03f;}}
// ───── 角色 ─────
enum{ME,BOOK,CHART,XFER,STOCK,DOG};
enum{SPRING,SUMMER,HOT,AUTUMN,WINTER,SNOW,RAIN,STORM,TYPHOON,SLEEP,XMAS,TEE,LIGHT};
enum{STAND,HAPPY,WALK1,WALK2,REST,CUP,UMB};
typedef struct{unsigned skin,hair,main,pant,tie,shoe,knit,coat,rain,scarf,pj;int f;}C;
static const C cs[5]={
 {0xffd9bd,0x2b2a33,0x34508a,0x2e4576,0xf0788f,0x3a3436,0xc98a4b,0x2f4a78,0xf6c33f,0xe8604c,0x7fa6de,0},
 {0xffdfc8,0x8a5636,0xf48fa6,0xfff6ec,0xffffff,0x8a5a48,0xd9774f,0xe79aa8,0xff9db0,0xfff0dc,0xffc0cc,1},
 {0xffd9bd,0x2e2b36,0x9fd2f3,0x47505f,0xffffff,0x3c4150,0xe0a83c,0x5f93c4,0x6cc3ee,0xffd36b,0xa9d8f5,1},
 {0xffdcc2,0xa35f35,0xb79be8,0x8f76c4,0x55c4da,0x5a4a72,0x8f6bb8,0x7d62b8,0xb692f0,0x6fd0d8,0xcdb6f5,0},
 {0xf9cfae,0x4a352c,0x3f8a6b,0x3d4a50,0xffc84a,0x3d3530,0x6f8f3f,0x39705a,0x58c08c,0xf2a93b,0xa6dcb9,0}};
static int LV=-1;static float WY;static int walk,PF; // PF：6 度以下的長版羽絨衣
static float hatY;
static P*lock(float x0,float y0,float x1,float y1,float r0,float r1,float k){V R=v(.284f,.272f,.262f);float a=1-x0*x0/(R.x*R.x)-y0*y0/(R.y*R.y),b=1-x1*x1/(R.x*R.x)-y1*y1/(R.y*R.y);
 return cap(HF,v(x0,y0,R.z*sqrtf(fmaxf(a,.02f))-.012f),v(x1,y1,R.z*sqrtf(fmaxf(b,.02f))-.004f),r0,r1,k);}
static void santa(F h,unsigned c,unsigned w,float s){F f=fr(h,v(0,.135f*s,-.02f*s),rot(-10,0,-9));grp(CLOTH,c);ell(f,v(0,.03f*s,0),v(.285f*s,.2f*s,.275f*s),0);cap(f,v(0,.12f*s,0),v(-.09f*s,.28f*s,-.02f*s),.15f*s,.085f*s,.1f*s);cap(f,v(-.09f*s,.28f*s,-.02f*s),v(-.27f*s,.25f*s,0),.08f*s,.04f*s,.06f*s);pln(f,v(0,-1,0),.0f,INT,.01f);
 grp(FUR,w);tor(f,v(0,.0f,0),rot(0,0,0),.272f*s,.05f*s,0);ell(f,v(-.31f*s,.22f*s,.01f*s),v(.06f*s,.06f*s,.06f*s),0);}
static void human(void){const C*c=&cs[CH];int wet=OU==RAIN||OU==STORM||OU==TYPHOON,cold=OU==WINTER||OU==SNOW,tee=OU==TEE,hot=OU==SUMMER||OU==HOT||tee,pj=OU==SLEEP,umb=PO==UMB;
 int happy=PO==HAPPY,rest=PO==REST;walk=PO==WALK1||PO==WALK2;float sw=PO==WALK1?1:PO==WALK2?-1:0;
 F R={rot(0,walk?58:24,0),v(0,happy?.03f:walk?.012f:0,0)};F B=fr(R,v(0,0,0),rot(walk?5:0,0,happy?-3:0));if(OU==TYPHOON)B=fr(R,v(0,0,0),rot(walk?9:0,0,walk?0:-6));TF=B;
 HF=fr(B,v(0,1.095f,.01f),rot(rest?9:happy?-6:walk?-3:0,rest?-6:0,rest?-13:happy?5:-2));
 // 腿
 unsigned pant=pj?c->pj:tee?(c->f?0x7c9fd0:0x46618f):OU==LIGHT?(c->f?0x5f7fae:0xd2bf98):c->pant;float hip=.40f;
 for(int s=-1;s<=1;s+=2){float a=sw*s*.17f;V k0=v(s*.082f,hip,0),k1=v(s*.085f+.0f,.10f+fabsf(a)*.18f*(a<0),a);V kn=v(s*.086f,.25f,a*.35f+(walk?.045f:.0f));
  int bare=(c->f&&!pj&&!cold&&CH==CHART)||(hot&&!tee);
  if(bare){grp(SKIN,c->skin);cap(R,k0,kn,.068f,.058f,0);cap(R,kn,k1,.058f,.05f,.02f);if(hot&&!tee&&!c->f){grp(CLOTH,CH==ME?0xe9dcc2:CH==XFER?0xf2ecff:0xd9c9a3);cap(R,k0,ad(k0,v(s*.006f,-.115f,a*.25f)),.092f,.098f,0);}}
  else{grp(CLOTH,CH==CHART&&cold?0x3a4356:pant);gs[ng-1].pat=pj?2:0;cap(R,k0,kn,.085f,.078f,0);cap(R,kn,k1,.078f,.074f,.03f);}
  F ft=fr(R,v(k1.x+s*.008f,k1.y-.052f,k1.z+.0f),rot(a<0?22:a>0?-10:0,s*9,0));
  if(wet||OU==SNOW){grp(wet?GLOSS:CLOTH,wet?(CH==STOCK?0xf3b63a:c->tie==0xffffff?c->main:c->tie):0x8a5a3c);cap(ft,v(0,.12f,-.005f),v(0,.02f,0),.082f,.078f,0);ell(ft,v(0,.012f,.045f),v(.085f,.062f,.125f),.03f);pln(ft,v(0,-1,0),.048f,INT,.012f);
    if(OU==SNOW){grp(FUR,0xfff6e8);tor(ft,v(0,.135f,-.005f),rot(0,0,0),.07f,.03f,0);}}
  else if(pj){grp(FUR,c->main);ell(ft,v(0,.0f,.04f),v(.085f,.058f,.13f),0);}
  else{grp(hot?CLOTH:GLOSS,hot?(c->f?0xfff2df:0xffffff):c->shoe);ell(ft,v(0,.0f,.035f),v(.078f,.056f,.122f),0);pln(ft,v(0,-1,0),.045f,INT,.012f);grp(PLAIN,hot?c->main:0x2c2624);ell(ft,v(0,-.043f,.035f),v(.08f,.018f,.124f),0);}}
 // 軀幹
 unsigned top=PF?(c->f?0x8fb8ea:0xf0a030):tee?(c->f?0xffd166:0x49b3dd):OU==LIGHT?(c->f?0xf48fa6:0x5c86bb):pj?c->pj:wet?c->rain:cold?c->coat:OU==AUTUMN?c->knit:hot?(CH==ME?0xf7fbff:CH==BOOK?0xffb3c1:CH==CHART?0xc7e9ff:CH==XFER?0xd6c6fb:0xa9dcc0):c->main;
 torsoKind=PF?9:pj?6:wet?4:cold?3:OU==AUTUMN?2:tee?7:hot?1:(OU==LIGHT&&!c->f)?8:0;shirtC=hx(CH==CHART||CH==BOOK?0xffffff:0xfffaf2);tieC=hx(c->tie);
 grp(wet?GLOSS:OU==AUTUMN?KNIT:TORSO,top);int tg=ng-1;
 if(PF){for(int i=0;i<6;i++){float y=.70f-i*.092f,w=.168f+i*.0135f;P*p=ell(B,v(0,y,0),v(w,.078f,w*.88f),i?.05f:0);p->zs=.9f;}}
 else if(wet||cold){P*p=cap(B,v(0,.695f,0),v(0,.36f,0),.142f,wet?.225f:.2f,0);p->zs=.86f;pln(B,v(0,-1,0),wet?-.235f:-.27f,INT,.03f);}
 else if(hot&&!tee&&c->f){P*p=cap(B,v(0,.69f,0),v(0,.52f,0),.135f,.14f,0);p->zs=.86f;p=cap(B,v(0,.50f,0),v(0,.33f,0),.145f,.225f,.05f);p->zs=.88f;pln(B,v(0,-1,0),-.255f,INT,.02f);}
 else{P*p=cap(B,v(0,.695f,0),v(0,.50f,0),.14f,c->f?.15f:.162f,0);p->zs=.86f;if(CH!=CHART||pj||OU==AUTUMN){p=cap(B,v(0,.5f,0),v(0,.42f,0),.16f,.176f,.04f);p->zs=.86f;}pln(B,v(0,-1,0),-.35f,INT,.025f);}
 if(pj)gs[tg].pat=2;
 if(CH==CHART&&!wet&&!cold&&!hot&&!pj){grp(CLOTH,c->pant);P*p=cap(B,v(0,.45f,0),v(0,.30f,0),.158f,.182f,0);p->zs=.88f;pln(B,v(0,-1,0),-.235f,INT,.02f);}
 grp(SKIN,c->skin);cap(B,v(0,.74f,0),v(0,.92f,0),.066f,.066f,0);
 // 領子
 if(torsoKind==7){grp(CLOTH,0xffffff);tor(B,v(0,.800f,.004f),rot(14,0,0),.078f,.017f,0);}
 if(torsoKind==8){grp(CLOTH,top);tor(B,v(0,.806f,-.004f),rot(20,0,0),.088f,.026f,0);}
 if(torsoKind==0||torsoKind==1||torsoKind==6){grp(CLOTH,torsoKind==0?0xffffff:torsoKind==6?0xffffff:CH==ME?0xffffff:top);tor(B,v(0,.802f,.004f),rot(18,0,0),.078f,.02f,0);for(int s=-1;s<=1;s+=2)ellr(B,v(s*.048f,.768f,.112f),v(.052f,.026f,.014f),rot(-28,s*18,s*32),.01f);}
 if(OU==AUTUMN){grp(KNIT,c->knit);tor(B,v(0,.815f,.005f),rot(10,0,0),.08f,.034f,0);}
 if(cold||OU==XMAS){grp(FUR,OU==XMAS?0xd8413f:c->scarf);tor(B,v(0,.835f,.012f),rot(9,0,3),.118f,.056f,0);cap(B,v(.07f,.80f,.13f),v(.095f,.60f,.175f),.045f,.05f,.03f);if(OU!=XMAS)gs[ng-1].pat=3;}
 // 手臂
 V hl,hr;int prop=0&&PO!=CUP&&!rest&&!wet&&!pj&&OU!=HOT;int drink=OU==HOT&&PO!=CUP&&!rest&&!umb;int mug=PO==CUP||(PF&&!umb);
 hl=v(-.245f,.425f,.03f);hr=v(.245f,.425f,.03f);
 if(walk){hl=v(-.225f,.45f,-.17f*sw);hr=v(.225f,.45f,.17f*sw);}
 if(prop||drink||mug)hr=v(.135f,.535f,.30f);if(drink||mug)hr=v(.12f,.60f,.245f);if(mug)hr=v(.10f,.62f,.22f);
 if(happy)hl=v(-.40f,.98f,.09f);if(happy&&!prop&&!drink)hr=v(.40f,.98f,.09f);
 if((OU==STORM||OU==TYPHOON)&&PO==STAND){hl=v(-.17f,.70f,.21f);hr=v(.17f,.70f,.21f);}
 if((PO==STAND||umb)&&!mug&&!wet&&!pj&&OU!=HOT){hr=v(.265f,.50f,.10f);hl=v(-.24f,.43f,.05f);}
 if(OU==SNOW&&PO==STAND&&!PF){hl=v(-.06f,.60f,.22f);hr=v(.06f,.60f,.22f);}
 if(umb)hr=v(.255f,.64f,.20f);
 for(int s=0;s<2;s++){V h=s?hr:hl;float sx=s?1:-1;V sh=v(sx*.148f,.725f,0);V mid=ml(ad(sh,h),.5f);float dl=ln(sb(h,sh)),bend=sqrtf(fmaxf(.0f,.165f*.165f-dl*dl*.25f));V el=ad(mid,v(sx*bend*.8f,-bend*.55f,-bend*.4f));if(h.y>.9f)el=ad(mid,v(sx*.03f,-.02f,0));
  float r=cold?.074f:wet?.078f:.062f;V wr=ad(h,ml(nr(sb(el,h)),.045f));
  if(hot){grp(SKIN,c->skin);cap(B,sh,el,.05f,.046f,0);cap(B,el,wr,.046f,.042f,.01f);grp(TORSO,top);cap(B,sh,mx(sh,el,.72f),.066f,.076f,0);}
  else if(PF){grp(CLOTH,top);for(int i=0;i<3;i++){V q=mx(sh,el,i/2.5f);ell(B,q,v(.088f,.074f,.088f),.02f);}for(int i=0;i<3;i++){V q=mx(el,wr,i/2.3f);ell(B,q,v(.083f,.07f,.083f),.02f);}}
  else{grp(wet?GLOSS:OU==AUTUMN?KNIT:CLOTH,top);if(pj)gs[ng-1].pat=2;cap(B,sh,el,r,r*.97f,0);cap(B,el,wr,r*.97f,r*(wet?1.08f:.92f),.02f);if(torsoKind==0){grp(CLOTH,0xffffff);cap(B,wr,mx(wr,h,.35f),.053f,.053f,0);}}
  if(OU==SNOW){grp(KNIT,c->scarf);ell(B,h,v(.066f,.066f,.066f),0);ell(B,ad(h,v(-sx*.045f,.025f,.02f)),v(.028f,.034f,.028f),.02f);}
  else{grp(SKIN,c->skin);ell(B,h,v(.053f,.055f,.053f),0);ell(B,ad(h,v(-sx*.036f,.022f,.022f)),v(.02f,.028f,.02f),.02f);}}
 if(umb){F p=fr(B,ad(hr,v(.0f,.0f,.045f)),rot(-5,0,2));unsigned uc=CH==ME?0x3f8fd6:0xff7f9c;grp(METAL,0xd9dee6);cap(p,v(0,.0f,0),v(0,1.20f,0),.0125f,.0125f,0);grp(PLAIN,0x8a5a3c);cap(p,v(0,-.16f,0),v(0,.05f,0),.022f,.022f,0);cap(p,v(0,-.16f,0),v(-.05f,-.19f,0),.022f,.02f,.01f);
  grp(GLOSS,uc);gs[ng-1].pat=21;F q=fr(p,v(0,.90f,-.06f),rot(0,11,0));ell(q,v(0,0,0),v(.66f,.30f,.66f),0);pln(q,v(0,-1,0),.0f,INT,.012f);for(int i=0;i<8;i++){float a=(i+.5f)*.7854f;P*u=ell(q,v(cosf(a)*.64f,-.035f,sinf(a)*.64f),v(.235f,.085f,.235f),.02f);u->op=SUB;}
  grp(METAL,0xd9dee6);cap(p,v(0,1.18f,-.06f),v(0,1.25f,-.06f),.016f,.009f,0);}
 // 手上的東西
 if(prop){F p=fr(B,v(.045f,.60f,.262f),rot(-14,-6,CH==BOOK?8:-5));
  if(CH==BOOK){grp(PROP,0x3fae9f);gs[ng-1].pat=11;box(p,v(0,.02f,0),v(.105f,.135f,.026f),.014f,0);grp(PLAIN,0xfff8ea);box(p,v(.008f,.02f,0),v(.103f,.125f,.018f),.004f,0);}
  if(CH==CHART){grp(PROP,0xffffff);gs[ng-1].pat=12;box(p,v(0,.02f,0),v(.115f,.145f,.012f),.01f,0);grp(METAL,0xb8c2cc);box(p,v(0,.165f,.006f),v(.04f,.018f,.016f),.008f,0);grp(PLAIN,0xb57a48);box(p,v(0,.02f,-.012f),v(.125f,.158f,.008f),.008f,0);}
  if(CH==XFER){grp(PROP,0xfffdf4);gs[ng-1].pat=13;box(p,v(-.01f,.02f,0),v(.14f,.095f,.012f),.008f,0);}
  if(CH==STOCK){grp(PROP,0x2c3442);gs[ng-1].pat=14;box(p,v(-.005f,.02f,0),v(.145f,.105f,.014f),.02f,0);}}
 if(drink||mug){F p=fr(B,ad(hr,v(-.052f,.03f,.012f)),rot(0,0,0));
  if(mug){grp(GLOSS,CH==ME?0xffffff:c->tie==0xffffff?c->main:c->tie);cap(p,v(0,-.045f,0),v(0,.05f,0),.052f,.054f,0);pln(p,v(0,1,0),.055f,INT,.006f);pln(p,v(0,-1,0),.06f,INT,.01f);grp(PLAIN,0x6b3f26);ell(p,v(0,.055f,0),v(.044f,.005f,.044f),0);}
  else{unsigned dc[5]={0x9a5a34,0xff8fa8,0xffc24d,0x9fd86a,0x7ed0f0};grp(GLASS,dc[CH]);cap(p,v(0,-.06f,0),v(0,.075f,0),.046f,.058f,0);pln(p,v(0,1,0),.085f,INT,.004f);pln(p,v(0,-1,0),.08f,INT,.01f);grp(PLAIN,0xffffff);ell(p,v(0,.085f,0),v(.063f,.012f,.063f),0);grp(PLAIN,0xff6f6f);cap(p,v(0,.08f,0),v(.03f,.20f,0),.009f,.009f,0);}}
 // 頭
 grp(FACE,c->skin);ell(HF,v(0,0,0),v(.272f,.258f,.248f),0);ell(HF,v(0,-.075f,.02f),v(.232f,.175f,.21f),.08f);
 grp(SKIN,c->skin);for(int s=-1;s<=1;s+=2)ell(HF,v(s*.268f,-.035f,-.01f),v(.04f,.056f,.032f),0);
 grp(SKIN,OU==SNOW?0xff8f86:0xffc3a6);ell(HF,v(0,-.058f,.244f),v(.017f,.013f,.014f),0);
 int hood=wet&&OU!=TYPHOON;
 // 頭髮
 grp(HAIR,c->hair);ell(HF,v(0,.035f,-.028f),v(.302f,.282f,.272f),0);
 {P*p=ell(HF,v(0,-.115f,.235f),v(.238f,.245f,.19f),.03f);p->op=SUB;}
 if(CH==BOOK){pln(HF,v(0,-1,0),.16f,INT,.04f);cap(HF,v(-.235f,.03f,.03f),v(-.225f,-.2f,.06f),.075f,.06f,.06f);cap(HF,v(.235f,.03f,.03f),v(.225f,-.2f,.06f),.075f,.06f,.06f);ell(HF,v(0,-.12f,-.12f),v(.25f,.15f,.16f),.08f);lock(-.02f,.235f,-.19f,.085f,.06f,.04f,.04f);lock(-.01f,.23f,-.09f,.07f,.06f,.036f,.03f);lock(.0f,.23f,.02f,.068f,.06f,.036f,.03f);lock(.01f,.23f,.12f,.075f,.06f,.036f,.03f);lock(.03f,.23f,.20f,.08f,.06f,.04f,.03f);}
 else if(CH==CHART){pln(HF,v(0,-1,.25f),.10f,INT,.05f);lock(.05f,.235f,-.20f,.06f,.065f,.03f,.04f);lock(.05f,.235f,-.12f,.075f,.06f,.03f,.03f);lock(.05f,.235f,-.03f,.095f,.06f,.03f,.03f);lock(.05f,.235f,.20f,.08f,.065f,.03f,.04f);cap(HF,v(-.255f,.06f,.07f),v(-.24f,-.16f,.10f),.03f,.014f,.03f);cap(HF,v(.255f,.06f,.07f),v(.24f,-.16f,.10f),.03f,.014f,.03f);
  if(!hood){float w=OU==TYPHOON?1:0,ww=walk?.05f:0;V a=v(-.06f,.17f,-.27f),b=v(-.17f-w*.12f,.12f+w*.08f,-.40f-ww),d=v(-.19f-w*.25f,-.12f+w*.22f,-.42f-ww*1.5f);if(!walk){a=v(-.15f,.20f,-.2f);b=v(-.33f-w*.05f,.14f+w*.05f,-.24f);d=v(-.37f-w*.14f,-.13f+w*.2f,-.2f);}cap(HF,a,b,.06f,.085f,.04f);cap(HF,b,d,.085f,.035f,.04f);grp(CLOTH,0xf58aa2);ell(HF,a,v(.055f,.055f,.055f),0);}}
 else if(CH==ME){pln(HF,v(0,-1,.35f),.085f,INT,.04f);lock(-.13f,.215f,.02f,.12f,.07f,.045f,.05f);lock(-.12f,.22f,.12f,.115f,.075f,.04f,.04f);lock(-.10f,.23f,.215f,.075f,.075f,.034f,.04f);lock(-.14f,.21f,-.215f,.08f,.055f,.03f,.04f);ell(HF,v(.03f,.255f,.04f),v(.2f,.09f,.19f),.08f);}
 else if(CH==XFER){pln(HF,v(0,-1,.3f),.09f,INT,.04f);static const float q[][4]={{-.2f,.13f,.08f},{-.11f,.16f,.2f},{.0f,.145f,.24f},{.11f,.16f,.2f},{.2f,.13f,.09f},{-.16f,.24f,.03f},{.0f,.28f,.06f},{.16f,.24f,.02f},{-.09f,.27f,-.12f},{.1f,.27f,-.13f},{-.27f,.08f,-.05f},{.27f,.08f,-.05f},{-.22f,.16f,-.15f},{.22f,.15f,-.16f}};for(int i=0;i<14;i++)ell(HF,v(q[i][0],q[i][1],q[i][2]),v(.082f,.078f,.078f),.035f);}
 else{pln(HF,v(0,-1,.35f),.07f,INT,.04f);for(int i=0;i<6;i++){float x=-.2f+i*.08f;cap(HF,v(x*.8f,.17f,.14f),v(x+.035f,.315f-fabsf(x)*.35f,.15f),.07f,.02f,.05f);cap(HF,v(x*.8f,.2f,-.02f),v(x+.03f,.33f-fabsf(x)*.35f,-.01f),.075f,.022f,.05f);}lock(-.1f,.2f,-.21f,.10f,.05f,.028f,.04f);lock(.1f,.2f,.215f,.10f,.05f,.028f,.04f);}
 if(OU==TYPHOON&&CH!=CHART){for(int i=0;i<4;i++)cap(HF,v(-.2f,.0f+i*.02f,-.02f-i*.05f),v(-.36f-(i&1)*.05f,.03f+i*.045f,-.04f-i*.04f),.05f,.012f,.04f);}
 {int hat=OU==TYPHOON||OU==SLEEP||OU==XMAS||(OU==SNOW&&CH!=CHART&&CH!=XFER)||(OU==HOT&&(CH==BOOK||CH==CHART));int hg=ng-1;if(CH==CHART&&!hood)hg--;P*q=0;
  if(hat&&!(CH==CHART)){q=pln(HF,v(0,1,0),.165f,INT,.02f);}if(hood){q=ell(HF,v(0,.02f,-.035f),v(.322f,.312f,.30f),0);q->op=INT;}(void)hg;}
 // 眼鏡
 if(CH==BOOK&&OU!=HOT){grp(METAL,0x8a5b44);for(int s=-1;s<=1;s+=2)tor(HF,v(s*.098f,-.02f,.242f),rot(90+2,s*18,0),.066f,.0085f,0);cap(HF,v(-.034f,-.012f,.262f),v(.034f,-.012f,.262f),.008f,.008f,0);for(int s=-1;s<=1;s+=2)cap(HF,v(s*.162f,-.01f,.222f),v(s*.268f,.0f,.03f),.008f,.008f,0);}
 // 帽子與配件
 if(OU==SPRING){F f=fr(B,v(-.085f,.665f,.122f),rot(0,-18,0));F h=fr(HF,v(.215f,.165f,.155f),rot(-18,48,0));if(!c->f)h=f;float s=c->f?1.25f:.8f;for(int i=0;i<5;i++){if(!i)grp(PLAIN,0xffb7cd);float a=i*1.2566f+.3f;ell(h,v(cosf(a)*.036f*s,sinf(a)*.036f*s,0),v(.027f*s,.027f*s,.012f*s),.004f);}grp(PLAIN,0xffd84d);ell(h,v(0,0,.012f*s),v(.016f*s,.016f*s,.012f*s),0);}
 if(OU==HOT){if(CH==BOOK||CH==CHART){F f=fr(HF,v(0,.165f,-.02f),rot(-8,0,-4));grp(STRAW,0xf0cf8a);ell(f,v(0,0,0),v(.45f,.026f,.42f),0);ell(f,v(0,.04f,-.01f),v(.27f,.19f,.255f),.03f);grp(CLOTH,CH==BOOK?0xff7f98:0x4fa8e0);tor(f,v(0,.045f,-.01f),rot(0,0,0),.25f,.026f,0);}
  if(CH!=CHART){int up=CH==ME;F f=up?fr(HF,v(0,.20f,.262f),rot(-38,0,0)):fr(HF,v(0,-.02f,.246f),rot(0,0,0));grp(LENS,CH==BOOK?0x8a3f52:0x20242e);for(int s=-1;s<=1;s+=2)ellr(f,v(s*.095f,0,0),v(.082f,.062f,.022f),rot(0,s*20,0),0);cap(f,v(-.05f,.02f,.016f),v(.05f,.02f,.016f),.012f,.012f,0);for(int s=-1;s<=1;s+=2)cap(f,v(s*.17f,.012f,-.03f),v(s*.275f,.012f,-.2f),.011f,.011f,0);}
 }
 if((OU==HOT)&&!rest){grp(GLASS,0x8fd8ff);F f=fr(HF,v(-.235f,.055f,.16f),rot(0,-45,0));ell(f,v(0,0,0),v(.02f,.026f,.016f),0);cap(f,v(0,.01f,0),v(0,.045f,0),.015f,.003f,.01f);}
 if(OU==AUTUMN&&CH==BOOK){F f=fr(HF,v(-.03f,.235f,-.02f),rot(-8,0,14));grp(CLOTH,0xa8473c);ell(f,v(0,0,0),v(.29f,.10f,.275f),0);cap(f,v(0,.09f,0),v(.01f,.13f,0),.016f,.012f,.02f);}
 if(0){F f=CH==CHART?fr(HF,v(.215f,.165f,.155f),rot(-18,48,20)):fr(B,v(-.08f,.665f,.132f),rot(0,-18,20));float s=CH==CHART?1.3f:.9f;grp(PLAIN,0xd9552e);for(int i=0;i<5;i++){float a=i*.62f+.33f;cap(f,v(0,-.01f*s,0),v(cosf(a)*.055f*s,sinf(a)*.055f*s,0),.016f*s,.007f*s,.006f);}cap(f,v(0,0,0),v(0,-.04f*s,0),.006f,.004f,0);}
 if(OU==SNOW){if(CH==CHART||CH==XFER){grp(METAL,0xffffff);tor(HF,v(0,.0f,-.01f),rot(90,0,0),CH==XFER?.352f:.318f,.017f,0);pln(HF,v(0,-1,0),.0f,INT,0);grp(FUR,c->scarf);for(int s=-1;s<=1;s+=2)ell(HF,v(s*(CH==XFER?.335f:.31f),-.025f,-.005f),v(.055f,.088f,.088f),0);}
  else{F f=fr(HF,v(0,.10f,-.02f),rot(-10,0,-3));grp(KNIT,c->scarf==0xfff0dc?0xf48fa6:c->scarf);ell(f,v(0,.02f,0),v(.312f,.262f,.294f),0);pln(f,v(0,-1,0),.0f,INT,.01f);grp(KNIT,0xfff4e2);tor(f,v(0,.015f,0),rot(0,0,0),.284f,.04f,0);grp(FUR,0xfffaf0);ell(f,v(0,.30f,-.01f),v(.075f,.072f,.075f),0);}}
 if(PF){unsigned hc=c->f?0xf48fa6:0xd8433a;for(int s=-1;s<=1;s+=2){grp(KNIT,hc);cap(HF,v(s*.285f,.08f,.01f),v(s*.262f,-.15f,.05f),.07f,.052f,0);grp(FUR,0xfffaf0);ell(HF,v(s*.262f,-.235f,.06f),v(.045f,.045f,.045f),0);}grp(FUR,0xfff4e4);tor(B,v(0,.80f,-.01f),rot(6,0,0),.165f,.062f,0);}
 if(hood){grp(GLOSS,c->rain);ell(HF,v(0,.03f,-.045f),v(.345f,.338f,.315f),0);cap(HF,v(0,.30f,-.08f),v(0,.36f,-.16f),.09f,.035f,.1f);cap(HF,v(0,-.2f,-.05f),v(0,-.28f,-.02f),.19f,.16f,.06f);P*p=ell(HF,v(0,-.035f,.28f),v(.262f,.268f,.26f),.03f);p->op=SUB;}
 if(OU==TYPHOON){F f=fr(HF,v(0,.115f,-.015f),rot(-7,0,-3));grp(GLOSS,CH==ME?0xffffff:0xffc62e);ell(f,v(0,.0f,0),v(.33f,.255f,.315f),0);cap(f,v(0,.24f,.12f),v(0,.245f,-.12f),.028f,.028f,.03f);pln(f,v(0,-1,0),.0f,INT,.01f);grp(GLOSS,CH==ME?0xffffff:0xffc62e);ell(f,v(0,.004f,.05f),v(.345f,.022f,.36f),0);grp(CLOTH,0x4b5563);for(int s=-1;s<=1;s+=2)cap(HF,v(s*.265f,.09f,.05f),v(s*.10f,-.245f,.105f),.012f,.012f,0);cap(HF,v(-.1f,-.245f,.105f),v(.1f,-.245f,.105f),.013f,.013f,0);}
 if(OU==SLEEP)santa(HF,c->main,0xffffff,1.06f);
 if(OU==XMAS)santa(HF,0xe0413f,0xffffff,1.06f);}
static void dog(void){int rest=PO==REST,happy=PO==HAPPY;walk=PO==WALK1||PO==WALK2;float sw=PO==WALK1?1:PO==WALK2?-1:0;float lie=rest?-.13f:0;int wet=OU==RAIN||OU==STORM||OU==TYPHOON;unsigned W=0xfffaf0;
 F R={rot(0,walk?72:46,0),v(walk?-.02f:-.05f,happy?.045f:walk?.008f:0,0)};TF=fr(R,v(0,.24f+lie,0),rot(happy?-12:0,0,0));F B=TF;HF=fr(B,v(0,.225f+(rest?-.07f:0),.235f),rot(rest?14:happy?0:2,walk?-14:-24,rest?-10:happy?8:0));
 grp(FUR,W);{P*p=cap(B,v(0,.0f,-.17f),v(0,.03f,.14f),.142f,.152f,0);(void)p;}ell(B,v(0,.10f,.18f),v(.13f,.15f,.12f),.08f);
 for(int s=-1;s<=1;s+=2)for(int e=-1;e<=1;e+=2){float a=sw*s*e*.085f;if(rest){cap(B,v(s*.10f,-.06f,e*.16f),v(s*.125f,-.085f,e*.16f+(e>0?.17f:.05f)),.062f,.05f,.05f);continue;}cap(B,v(s*.085f,-.05f,e*.15f),v(s*.088f,-.185f+(a<0?.02f:0)+(happy&&e>0?.05f:0),e*.155f+a+(happy&&e>0?.09f:0)),.064f,.054f,.05f);}
 {float w=happy?.1f:0;cap(B,v(0,.08f,-.28f),v(w*.6f,.21f,-.345f),.055f,.05f,.06f);cap(B,v(w*.6f,.21f,-.345f),v(w,.31f,-.325f),.05f,.022f,.03f);}
 // 衣服
 if(wet){grp(GLOSS,0xf6c33f);P*p=cap(B,v(0,.012f,-.17f),v(0,.04f,.12f),.172f,.178f,0);(void)p;pln(B,v(0,-1,0),.075f,INT,.03f);pln(B,v(0,0,-1),.25f,INT,.03f);}
 if(OU==WINTER||OU==SNOW){grp(KNIT,OU==SNOW?0xd8504a:0x4f7fc0);cap(B,v(0,.008f,-.13f),v(0,.035f,.12f),.168f,.176f,0);pln(B,v(0,0,-1),.19f,INT,.02f);gs[ng-1].pat=4;}
 if(OU==SLEEP){grp(CLOTH,0xa9c8f2);gs[ng-1].pat=2;cap(B,v(0,.008f,-.13f),v(0,.035f,.12f),.166f,.174f,0);pln(B,v(0,0,-1),.19f,INT,.02f);}
 F N=fr(B,v(0,.13f,.19f),rot(38,0,0));unsigned nk=OU==SUMMER||OU==HOT?0x3fa7dc:OU==AUTUMN?0xdd7a35:OU==XMAS?0x3f9a5b:OU==SPRING?0xf58aa8:0xe04848;
 if(OU==WINTER||OU==SNOW){grp(FUR,0xffd36b);tor(N,v(0,.0f,0),rot(0,0,0),.14f,.05f,0);gs[ng-1].pat=3;cap(N,v(.08f,-.02f,.13f),v(.11f,-.17f,.13f),.04f,.045f,.02f);}
 else{grp(CLOTH,nk);tor(N,v(0,0,0),rot(0,0,0),.152f,.026f,0);if(OU==SUMMER||OU==HOT||OU==AUTUMN||OU==SPRING){cap(N,v(0,-.02f,.14f),v(0,-.13f,.17f),.06f,.012f,.04f);cap(N,v(-.05f,-.01f,.13f),v(.05f,-.01f,.13f),.04f,.04f,.04f);gs[ng-1].pat=2;}else{grp(METAL,0xffcf4a);ell(N,v(0,-.045f,.175f),v(.034f,.034f,.016f),0);}}
 // 頭
 grp(FUR,W);ell(HF,v(0,0,0),v(.185f,.165f,.16f),0);for(int s=-1;s<=1;s+=2)ell(HF,v(s*.11f,-.055f,.05f),v(.095f,.10f,.09f),.05f);ell(HF,v(0,-.06f,.135f),v(.092f,.07f,.085f),.05f);ell(HF,v(0,.12f,.06f),v(.10f,.06f,.08f),.05f);
 for(int s=-1;s<=1;s+=2){cap(HF,v(s*.105f,.10f,-.01f),v(s*.15f,.245f,-.005f),.055f,.014f,.04f);}
 if(OU!=TYPHOON){grp(PLAIN,0xffb3b8);for(int s=-1;s<=1;s+=2)cap(HF,v(s*.112f,.13f,.043f),v(s*.143f,.205f,.018f),.026f,.008f,0);}
 grp(GLOSS,0x2a2528);ell(HF,v(0,-.032f,.222f),v(.034f,.026f,.022f),0);if(!rest&&OU!=HOT)for(int s=-1;s<=1;s+=2){if(happy)tor(HF,v(s*.075f,.012f,.158f),rot(90,s*20,0),.02f,.007f,0);else ell(HF,v(s*.077f,.022f,.160f),v(.024f,.028f,.016f),0);}
 if(happy){pln(HF,v(0,-1,0),-.006f,INT,0);grp(GLOSS,0x2a2528);ell(HF,v(0,-.032f,.222f),v(.034f,.026f,.022f),0);}
 if(rest){for(int s=-1;s<=1;s+=2)cap(HF,v(s*.055f,.008f,.170f),v(s*.10f,.012f,.150f),.007f,.007f,0);}
 else{if(OU!=HOT&&!happy){grp(PLAIN,0xffffff);for(int s=-1;s<=1;s+=2)ell(HF,v(s*.077f+.008f,.034f,.175f),v(.0075f,.0075f,.005f),0);}
  if(OU!=STORM&&OU!=TYPHOON){grp(GLOSS,0xff8d98);ell(HF,v(0,-.118f,.196f),v(.028f,.042f,.016f),0);}}
 grp(PLAIN,0xffb0b4);for(int s=-1;s<=1;s+=2)ell(HF,v(s*.128f,-.035f,.137f),v(.026f,.017f,.016f),0);
 if(OU==HOT){grp(LENS,0x20242e);for(int s=-1;s<=1;s+=2)ellr(HF,v(s*.072f,.022f,.172f),v(.062f,.046f,.018f),rot(0,s*20,0),0);cap(HF,v(-.03f,.035f,.19f),v(.03f,.035f,.19f),.01f,.01f,0);}
 F f=fr(HF,v(0,.10f,-.005f),rot(-6,0,0));
 if(OU==SPRING||OU==SUMMER){if(OU==SUMMER){grp(STRAW,0xf0cf8a);F g=fr(HF,v(0,.145f,.0f),rot(-6,0,-6));ell(g,v(0,0,0),v(.23f,.014f,.21f),0);ell(g,v(0,.02f,0),v(.13f,.10f,.125f),.02f);grp(CLOTH,0x3fa7dc);tor(g,v(0,.022f,0),rot(0,0,0),.122f,.016f,0);}
  else{F h=fr(HF,v(.10f,.135f,.085f),rot(-25,20,0));for(int i=0;i<5;i++){if(!i)grp(PLAIN,0xffa9c4);float a=i*1.2566f+.3f;ell(h,v(cosf(a)*.036f,sinf(a)*.036f,0),v(.027f,.027f,.013f),.004f);}grp(PLAIN,0xffd84d);ell(h,v(0,0,.012f),v(.016f,.016f,.012f),0);}}
 if(OU==AUTUMN){F h=fr(HF,v(.02f,.185f,.05f),rot(-30,0,25));grp(PLAIN,0xd9552e);for(int i=0;i<5;i++){float a=i*.62f+.33f;cap(h,v(0,-.01f,0),v(cosf(a)*.075f,sinf(a)*.075f,0),.02f,.008f,.006f);}cap(h,v(0,0,0),v(0,-.05f,0),.007f,.005f,0);}
 if(OU==SNOW){grp(KNIT,0xd8504a);ell(f,v(0,.02f,0),v(.165f,.15f,.155f),0);pln(f,v(0,-1,0),.0f,INT,.01f);grp(KNIT,0xfff4e2);tor(f,v(0,.012f,0),rot(0,0,0),.15f,.028f,0);grp(FUR,W);ell(f,v(0,.185f,0),v(.045f,.045f,.045f),0);}
 if(OU==RAIN||OU==STORM){grp(GLOSS,0xf6c33f);ell(f,v(0,.02f,0),v(.165f,.125f,.155f),0);pln(f,v(0,-1,0),.0f,INT,.01f);grp(GLOSS,0xf6c33f);ell(f,v(0,.0f,.01f),v(.215f,.018f,.21f),0);}
 if(OU==TYPHOON){grp(GLOSS,0xffc62e);ell(f,v(0,.0f,0),v(.175f,.145f,.165f),0);cap(f,v(0,.135f,.06f),v(0,.138f,-.06f),.018f,.018f,.02f);pln(f,v(0,-1,0),.0f,INT,.01f);grp(GLOSS,0xffc62e);ell(f,v(0,.0f,.025f),v(.19f,.014f,.195f),0);}
 if(OU==SLEEP)santa(HF,0x6f9be0,0xffffff,.56f);if(OU==XMAS)santa(HF,0xe0413f,0xffffff,.56f);}

// ───── 天氣與數據圖示 ─────
static void cloud(F f,float s,unsigned c){grp(PLAIN,c);static const float q[][5]={{-.34f,-.04f,0,.22f,.19f},{.0f,.10f,.02f,.31f,.29f},{.32f,-.02f,0,.24f,.21f},{-.17f,.02f,.13f,.21f,.19f},{.17f,-.04f,.15f,.22f,.19f},{-.02f,-.08f,.10f,.34f,.16f}};
 for(int i=0;i<6;i++)ell(f,v(q[i][0]*s,q[i][1]*s,q[i][2]*s),v(q[i][3]*s,q[i][4]*s,q[i][3]*s*.9f),i?.06f*s:0);pln(f,v(0,-1,0),.19f*s,INT,.10f*s);}
static void sun(F f,float s){grp(GLOSS,0xffc21f);ell(f,v(0,0,0),v(.33f*s,.33f*s,.33f*s),0);for(int i=0;i<12;i++){if(!(i&1))grp(GLOSS,0xff9d14);else grp(GLOSS,0xffb41c);float a=i*.5236f,c=cosf(a),d=sinf(a),e=i&1?.56f:.66f;cap(f,v(c*.46f*s,d*.46f*s,0),v(c*e*s,d*e*s,0),.052f*s,.034f*s,0);}}
static void moon(F f,float s){grp(PLAIN,0xffe08a);ell(f,v(0,0,0),v(.46f*s,.46f*s,.30f*s),0);P*p=ell(f,v(.23f*s,.15f*s,.02f*s),v(.40f*s,.40f*s,.60f*s),.05f*s);p->op=SUB;}
static void star(F f,float s){grp(GLOSS,0xffe9a8);ell(f,v(0,0,0),v(.05f*s,.05f*s,.04f*s),0);for(int i=0;i<5;i++){float a=i*1.2566f+1.5708f;cap(f,v(0,0,0),v(cosf(a)*.11f*s,sinf(a)*.11f*s,0),.05f*s,.012f*s,.03f*s);}}
static void drop(F f,V c,float s,unsigned k){F g=fr(f,c,rot(0,0,-14));grp(GLASS,k);ell(g,v(0,0,0),v(.085f*s,.09f*s,.085f*s),0);cap(g,v(0,.02f*s,0),v(0,.19f*s,0),.072f*s,.008f*s,.05f*s);}
static void flake(F f,V c,float s){F g=fr(f,c,rot(0,14,10));grp(GLOSS,0xd8f0ff);for(int i=0;i<3;i++){float a=i*1.0472f+.5236f,x=cosf(a)*.13f*s,y=sinf(a)*.13f*s;cap(g,v(-x,-y,0),v(x,y,0),.021f*s,.021f*s,.01f);for(int k=-1;k<=1;k+=2){float mx_=x*.62f*k,my_=y*.62f*k;for(int j=-1;j<=1;j+=2){float b=a+(k<0?3.1416f:0)+j*.9f;cap(g,v(mx_,my_,0),v(mx_+cosf(b)*.055f*s,my_+sinf(b)*.055f*s,0),.016f*s,.016f*s,.008f);}}}}
static void wline(F f,float x0,float x1,float y,float R,int up,unsigned c){grp(GLOSS,c);V p=v(x0,y,0);cap(f,p,v(x1,y,0),.022f,.046f,0);p=v(x1,y,0);for(int i=1;i<=9;i++){float a=i*.50f;V q=v(x1+sinf(a)*R*(1-i*.035f),y+(up?1:-1)*(R-cosf(a)*R*(1-i*.02f)),0);cap(f,p,q,.046f,i==9?.03f:.046f,.0f);p=q;}}
static void icon(int k){F R={rot(0,-10,0),v(0,.8f,0)};TF=HF=R;
 if(k==0)sun(fr(R,v(0,0,0),rot(0,0,8)),1.12f);
 if(k==1){sun(fr(R,v(.15f,.17f,-.34f),rot(0,0,8)),.86f);cloud(fr(R,v(-.10f,-.28f,.15f),rot(0,0,0)),1.08f,0xffffff);}
 if(k==2){cloud(fr(R,v(.22f,.17f,-.30f),rot(0,0,0)),.78f,0xa9bdd6);cloud(fr(R,v(-.08f,-.14f,.12f),rot(0,0,0)),1.1f,0xffffff);}
 if(k==3||k==4||k==5){cloud(fr(R,v(.0f,.20f,.0f),rot(0,0,0)),1.14f,k==3?0xc3d3e8:k==4?0x7385a3:0xf4f8ff);}
 if(k==3){drop(R,v(-.34f,-.26f,.05f),1.1f,0x3d9df2);drop(R,v(-.03f,-.40f,.05f),1.25f,0x2f8cea);drop(R,v(.29f,-.25f,.05f),1.1f,0x3d9df2);}
 if(k==4){drop(R,v(-.38f,-.26f,.05f),1.05f,0x3d9df2);drop(R,v(.37f,-.26f,.05f),1.05f,0x3d9df2);grp(GLOSS,0xffc81e);F f=fr(R,v(.0f,-.24f,.16f),rot(0,-8,0));P*p=box(f,v(.045f,.13f,0),v(.075f,.17f,.05f),.02f,0);p->f=fr(f,v(.05f,.13f,0),rot(0,0,-20));p=box(f,v(0,0,0),v(.13f,.045f,.05f),.02f,.02f);p->f=fr(f,v(.0f,-.01f,0),rot(0,0,14));cap(f,v(.06f,-.03f,0),v(-.07f,-.34f,0),.062f,.008f,.03f);}
 if(k==5){flake(R,v(-.34f,-.24f,.08f),1.05f);flake(R,v(-.0f,-.42f,.08f),1.25f);flake(R,v(.34f,-.24f,.08f),1.05f);}
 if(k==6){cloud(fr(R,v(-.12f,.30f,-.25f),rot(0,0,0)),.98f,0xffffff);wline(R,-.60f,.46f,-.02f,.16f,1,0x5fd0cf);wline(R,-.44f,.30f,-.22f,.13f,0,0xb4f0f2);wline(R,-.66f,-.04f,-.40f,.11f,0,0x45b9c6);}
 if(k==7){moon(fr(R,v(-.06f,-.02f,0),rot(0,8,-8)),1.28f);star(fr(R,v(.32f,.36f,0),rot(0,0,10)),1.5f);star(fr(R,v(.48f,-.02f,0),rot(0,0,-10)),.95f);star(fr(R,v(.14f,.05f,0),rot(0,0,0)),.8f);}
 if(k==8){moon(fr(R,v(.22f,.22f,-.3f),rot(0,8,-8)),.92f);star(fr(R,v(.56f,.50f,-.2f),rot(0,0,10)),1.0f);cloud(fr(R,v(-.10f,-.24f,.15f),rot(0,0,0)),1.0f,0xe4ecfb);}
 if(k==9){static const float w[5]={0,-.40f,-.14f,.10f,9};WY=w[LV];grp(GLASS,0x2f95f0);gs[ng-1].pat=24;F g=fr(R,v(-.06f,-.17f,0),rot(0,0,0));ell(g,v(0,0,0),v(.36f,.37f,.34f),0);for(int i=1;i<=14;i++){float u=i/14.f,w=.012f+.348f*powf(.5f+.5f*cosf(3.1416f*u),.85f);ell(g,v(0,u*.76f,0),v(w,w*(1-.25f*u)+.03f,w*.95f),.05f);}
  if(LV>=3)drop(R,v(.50f,-.36f,.1f),1.4f,0x6cc0fa);if(LV>=4){drop(R,v(.48f,.18f,.0f),1.25f,0x58b4f8);drop(R,v(-.55f,.10f,.0f),1.25f,0x6cc0fa);drop(R,v(-.56f,-.46f,.1f),1.0f,0x9ad7ff);}}
 if(k==10){static const unsigned c[4]={0xff6f7d,0xffc53d,0x3fb7e8,0x5cc98a};F g={rot(0,0,0),v(0,.8f,0)};for(int i=0;i<4;i++){F b=fr(g,v(0,0,0),rot(0,0,i*90));grp(GLOSS,c[i]);ellr(b,v(.16f,.30f,.02f),v(.19f,.33f,.05f),rot(0,24,-28),0);P*p=pln(b,v(1,0,0),.0f,INT,.03f);p->a=v(-1,0,0);p->r=.02f;grp(PLAIN,c[i]);ellr(b,v(.24f,.36f,.055f),v(.05f,.17f,.03f),rot(0,24,-28),0);gs[ng-1].col=mx(hx(c[i]),v(1,1,1),.45f);}grp(GLOSS,0xffffff);ell(g,v(0,0,.09f),v(.085f,.085f,.06f),0);}
 if(k==11){F g={rot(0,0,0),v(0,.8f,0)};grp(GLOSS,0xf3e3c8);cap(g,v(0,.1f,-.08f),v(0,-.74f,-.08f),.032f,.036f,0);}
 if(k==12){F p=fr(R,v(.0f,-.10f,0),rot(6,0,-14));grp(METAL,0xe2e6ee);cap(p,v(0,-.42f,0),v(0,.45f,0),.022f,.022f,0);grp(PLAIN,0xb0713f);cap(p,v(0,-.50f,0),v(0,-.28f,0),.042f,.038f,0);{V a=v(0,-.50f,0);for(int i=1;i<=6;i++){float t=i*.5236f;V b=v(.085f-cosf(t)*.085f,-.50f-sinf(t)*.085f,0);cap(p,a,b,.042f,.042f,0);a=b;}}
  grp(GLOSS,0xff6b81);gs[ng-1].pat=21;F q=fr(p,v(0,.06f,0),rot(0,12,0));ell(q,v(0,0,0),v(.66f,.52f,.66f),0);pln(q,v(0,-1,0),.0f,INT,.014f);for(int i=0;i<8;i++){float a=(i+.5f)*.7854f;P*u=ell(q,v(cosf(a)*.62f,-.05f,sinf(a)*.62f),v(.25f,.14f,.25f),.02f);u->op=SUB;}grp(METAL,0xe2e6ee);cap(p,v(0,.55f,0),v(0,.66f,0),.026f,.012f,0);}
 if(k==15){F p=fr(R,v(.0f,.02f,0),rot(6,0,-24));grp(METAL,0xe2e6ee);cap(p,v(0,-.42f,0),v(0,.45f,0),.022f,.022f,0);cap(p,v(0,.60f,0),v(0,.70f,0),.026f,.012f,0);grp(PLAIN,0xb0713f);cap(p,v(0,-.50f,0),v(0,-.30f,0),.042f,.038f,0);{V a=v(0,-.50f,0);for(int i=1;i<=6;i++){float t=i*.5236f;V b=v(.085f-cosf(t)*.085f,-.50f-sinf(t)*.085f,0);cap(p,a,b,.042f,.042f,0);a=b;}}
  grp(GLOSS,0xff6b81);gs[ng-1].pat=21;F q=fr(p,v(0,0,0),rot(0,12,0));cap(q,v(0,.62f,0),v(0,-.10f,0),.03f,.155f,0);for(int i=0;i<8;i++){float a=(i+.5f)*.7854f;cap(q,v(cosf(a)*.03f,.45f,sinf(a)*.03f),v(cosf(a)*.13f,-.14f,sinf(a)*.13f),.03f,.07f,.02f);}pln(q,v(0,-1,0),.17f,INT,.03f);grp(CLOTH,0xffffff);tor(p,v(0,.10f,0),rot(0,0,0),.142f,.03f,0);}
 if(k==13){F g=fr(R,v(-.04f,-.05f,0),rot(0,4,0));F h=fr(g,v(0,0,0),rot(90,0,0));grp(GLOSS,0x3f86d8);ell(g,v(0,0,-.02f),v(.52f,.52f,.15f),0);cap(g,v(0,.50f,0),v(0,.62f,0),.055f,.055f,0);grp(GLOSS,0xffc53d);P*p=cap(g,v(-.07f,.66f,0),v(.07f,.66f,0),.055f,.055f,0);(void)p;cap(g,v(.36f,.42f,0),v(.43f,.50f,0),.045f,.05f,0);grp(PLAIN,0xffffff);gs[ng-1].pat=23;ell(g,v(0,0,.075f),v(.42f,.42f,.075f),0);grp(METAL,0x5aa2ee);tor(h,v(0,.085f,0),rot(0,0,0),.425f,.045f,0);
  grp(GLOSS,0xff6b6b);cap(g,v(0,0,.16f),v(0,.25f,.15f),.022f,.018f,0);cap(g,v(0,0,.16f),v(.185f,.105f,.155f),.022f,.018f,0);ell(g,v(0,0,.165f),v(.042f,.042f,.03f),0);{static const float q[6][3]={{.47f,-.50f,1.7f},{.14f,-.60f,1.3f},{.64f,-.14f,1.35f},{-.20f,-.58f,1.4f},{.60f,.24f,1.2f},{-.50f,-.46f,1.35f}};int n=LV==0?0:LV==1?1:LV==2?3:6;for(int i=0;i<n;i++)drop(R,v(q[i][0],q[i][1],.30f),q[i][2],i%2?0x62b7f8:0x2f8cea);}}
 if(k==14){static const float w[6]={-9,-.335f,-.16f,.06f,.31f,.45f};float h=w[LV];F g=fr(R,v(0,-.06f,0),rot(0,0,0));
  if(LV>0){grp(GLASS,0x349bf2);gs[ng-1].pat=22;cap(g,v(0,-.70f,0),v(0,.30f,0),.255f,.255f,0);pln(g,v(0,1,0),h,INT,.02f);pln(g,v(0,-1,0),.50f,INT,.04f);}
  if(LV<5){grp(GLASS,0xe6f3ff);gs[ng-1].pat=22;cap(g,v(0,-.60f,0),v(0,.60f,0),.25f,.25f,0);pln(g,v(0,-1,0),LV?-(h+.0f):.50f,INT,.0f);pln(g,v(0,1,0),.46f,INT,.02f);}
  grp(GLOSS,0x6f8fb8);cap(g,v(0,-.52f,0),v(0,-.54f,0),.34f,.34f,0);pln(g,v(0,1,0),-.47f,INT,.02f);pln(g,v(0,-1,0),.58f,INT,.03f);grp(GLOSS,0xf4f9ff);tor(g,v(0,.47f,0),rot(0,0,0),.27f,.045f,0);
  if(LV==5){grp(GLASS,0x349bf2);ell(g,v(0,.49f,0),v(.30f,.10f,.30f),0);cap(g,v(-.27f,.50f,.12f),v(-.335f,.16f,.13f),.055f,.07f,.07f);cap(g,v(.20f,.50f,.24f),v(.245f,.02f,.27f),.055f,.075f,.07f);cap(g,v(.33f,.48f,0),v(.37f,.28f,0),.045f,.06f,.06f);drop(R,v(-.50f,-.22f,.1f),1.2f,0x3d9df2);drop(R,v(.52f,-.10f,.1f),1.3f,0x3d9df2);}
  else{if(LV>=1)drop(R,v(.06f,.60f,.0f),1.0f,0x3d9df2);if(LV>=2)drop(R,v(.48f,.36f,.0f),1.05f,0x7cc8fb);if(LV>=3)drop(R,v(-.48f,.30f,.0f),1.05f,0x7cc8fb);if(LV>=4){drop(R,v(.52f,-.06f,.0f),1.2f,0x3d9df2);drop(R,v(-.52f,-.12f,.0f),1.2f,0x3d9df2);}}}
}
// ───── 上色 ─────
static float el2(float x,float y,float cx,float cy,float a,float b){x=(x-cx)/a;y=(y-cy)/b;return(sqrtf(x*x+y*y)-1)*fminf(a,b);}
static float seg(float x,float y,float ax,float ay,float bx,float by){float px=x-ax,py=y-ay,dx=bx-ax,dy=by-ay,h=cl((px*dx+py*dy)/(dx*dx+dy*dy),0,1);return hypotf(px-dx*h,py-dy*h);}
#define PT(d,c,o) col=mx(col,hx(c),(1-ss(-.003f,.003f,d))*(o))
static V paint(int gi,int pi,V w,float*gl,float*spec){G*g=&gs[gi];V col=g->col;*spec=.12f;*gl=18;int pat=g->pat;V l=ti(ps[pi].f.m,sb(w,ps[pi].f.t));V t=ti(TF.m,sb(w,TF.t));
 switch(g->mat){case GLOSS:*spec=.55f;*gl=60;break;case METAL:*spec=.6f;*gl=40;break;case GLASS:case LENS:*spec=.9f;*gl=80;break;case HAIR:*spec=.28f;*gl=22;break;case KNIT:case FUR:*spec=.02f;break;case SKIN:case FACE:*spec=.10f;*gl=14;break;case CLOTH:case TORSO:*spec=.05f;break;}
 if(g->mat==FACE){V h=ti(HF.m,sb(w,HF.t));float x=h.x,y=h.y;const C*c=&cs[CH];if(h.z>0){int closed=PO==REST||OU==SLEEP,joy=PO==HAPPY&&!closed,scare=(OU==STORM||OU==TYPHOON)&&!closed&&!joy;
   float bl=hypotf((fabsf(x)-.168f)/1.35f,y+.082f);col=mx(col,hx(0xff8a8c),(1-ss(.012f,.045f,bl))*(OU==SNOW||OU==HOT?.75f:.5f));if(OU==SNOW)col=mx(col,hx(0xff7f7c),(1-ss(.01f,.045f,hypotf(x,y+.055f)))*.6f);
   for(int s=-1;s<=1;s+=2){float ex=s*.098f,ey=-.02f;if(closed)PT(fabsf(hypotf(x-ex,y-ey-.03f)-.04f)<.007f&&y<ey+.006f?-.004f:.004f,0x3a2a28,1);
     else if(joy)PT(fabsf(hypotf(x-ex,y-ey+.028f)-.038f)<.0085f&&y>ey-.012f?-.004f:.004f,0x3a2a28,1);
     else{float a=scare?.036f:.0335f,b=scare?.043f:.045f;PT(el2(x,y,ex,ey,a,b),0x2a2026,1);PT(el2(x,y,ex,ey-.017f,a*.72f,b*.5f),0x6b4538,.55f);PT(el2(x,y,ex+.011f,ey+.017f,.0125f,.0135f),0xffffff,1);PT(el2(x,y,ex-.011f,ey-.018f,.0065f,.0065f),0xffffff,.8f);
       if(c->f){PT(seg(x,y,ex+s*.027f,ey+.026f,ex+s*.047f,ey+.04f)-.005f,0x2a2026,1);PT(seg(x,y,ex+s*.032f,ey+.012f,ex+s*.052f,ey+.018f)-.0045f,0x2a2026,1);}}
     {float by=.062f+(joy?.014f:scare?.010f:0),in=scare?.016f:-.001f,ou=scare?-.012f:-.004f;PT(fminf(seg(x,y,ex-s*.032f,by+in,ex,by+.006f),seg(x,y,ex,by+.006f,ex+s*.032f,by+ou))-.0068f,cs[CH].hair==0x2b2a33||cs[CH].hair==0x2e2b36?0x3a3338:cs[CH].hair,.9f);}}
   float my=-.118f;if(joy){float d=fmaxf(el2(x,y,0,my+.012f,.046f,.05f),y-my-.012f);PT(d,0x9c3b41,1);PT(fmaxf(d,el2(x,y,0,my-.036f,.03f,.024f)),0xff8b90,1);}else if(scare)PT(el2(x,y,0,my-.004f,.02f,.025f),0x8c3a40,1);else if(closed)PT(el2(x,y,.0f,my,.013f,.011f),0xa9494c,1);
   else if(CH==CHART){float d=fmaxf(el2(x,y,0,my+.008f,.034f,.034f),y-my-.008f);PT(d,0xa8434a,1);PT(fmaxf(d,el2(x,y,0,my-.024f,.02f,.014f)),0xff8b90,1);}
   else PT(fabsf(hypotf(x,y-my-.04f)-.052f)<.0065f&&y<my+.003f?-.004f:.004f,0xa9494c,1);}
  col.x*=1;return col;}
 if(g->mat==TORSO||((g->mat==GLOSS||g->mat==KNIT)&&ps[pi].zs<1)){float x=t.x,y=t.y;if(t.z>0){float vee;
   if(torsoKind==0&&CH!=BOOK&&CH!=CHART){vee=fabsf(x)-(y-.565f)*.42f;PT(vee-.014f,0,0);V dk=ml(g->col,.62f);if(vee<.05f&&vee>0&&y>.62f)col=mx(col,ml(g->col,1.25f),1);if(fabsf(vee-.052f)<.005f&&y>.62f)col=dk;if(vee<0)col=shirtC;if(vee<0&&fabsf(x)<.021f+(.70f-y)*.05f)col=tieC;if(y<.565f&&fabsf(x)<.0035f)col=dk;PT(hypotf(x-.024f,y-.51f)-.011f,0xf3d9a0,1);PT(hypotf(x-.024f,y-.45f)-.011f,0xf3d9a0,1);PT(fmaxf(fabsf(fabsf(x)-.10f)-.035f,fabsf(y-.47f)-.004f),0x1f2740,.55f);}
   if(torsoKind==0&&CH==BOOK){float d=fabsf(x)-.034f-(y-.36f)*.05f;if(d<0)col=hx(0xfffaf2);if(fabsf(d)<.005f)col=ml(g->col,.72f);for(int i=0;i<3;i++)PT(hypotf(x-.062f,y-.44f-i*.075f)-.010f,0xffffff,1);}
   if(torsoKind==0&&CH==CHART||torsoKind==1&&!cs[CH].f){if(fabsf(x)<.003f&&y>.36f)col=ml(g->col,.75f);for(int i=0;i<4;i++)PT(hypotf(x,y-.46f-i*.075f)-.009f,torsoKind?0xe8b45c:0xffffff,1);}
   if(torsoKind==1&&cs[CH].f){PT(fabsf(y-.505f)-.016f,0xffffff,1);float a=x*22,b=y*22;float q=hypotf(a-roundf(a),b-roundf(b));if(q<.2f&&fabsf(y-.505f)>.022f)col=mx(col,v(1,1,1),.8f);}
   if(torsoKind==9){if(fabsf(x)<.009f)col=ml(g->col,.55f);if(fabsf(x)<.004f)col=hx(0xf2f2f2);}
   if(torsoKind==7){if(fabsf(y-.615f)<.036f)col=hx(0xffffff);if(fabsf(y-.615f)<.011f)col=hx(cs[CH].f?0xff8a5c:0x2c6fb0);}
   if(torsoKind==8){float d=fabsf(x)-.05f-(y-.36f)*.06f;if(d<0){col=hx(0xfffaf2);float a=y*17;if(a-floorf(a)<.28f)col=hx(0x7fa9d6);}if(fabsf(d)<.006f)col=ml(g->col,.6f);PT(fmaxf(fabsf(fabsf(x)-.118f)-.034f,fabsf(y-.47f)-.0045f),0x27456e,.6f);}
   if(torsoKind==3){if(fabsf(x)<.004f)col=ml(g->col,.6f);for(int i=0;i<3;i++)PT(hypotf(fabsf(x)-.045f,y-.40f-i*.105f)-.014f,0xf3dcae,1);PT(fmaxf(fabsf(fabsf(x)-.135f)-.035f,fabsf(y-.41f)-.0045f),0x1c2334,.5f);}
   if(torsoKind==4){if(fabsf(x)<.004f)col=ml(g->col,.6f);for(int i=0;i<4;i++)PT(hypotf(x-.022f,y-.33f-i*.1f)-.014f,0xffffff,1);PT(fmaxf(fabsf(fabsf(x)-.12f)-.045f,fabsf(y-.44f)-.0045f),0x7a5a20,.45f);}
   if(torsoKind==6){if(fabsf(x)<.004f)col=ml(g->col,.7f);for(int i=0;i<4;i++)PT(hypotf(x,y-.42f-i*.08f)-.012f,0xffffff,1);}}
   if(torsoKind==2){if(fabsf(y-.60f)<.028f)col=hx(0xfff0d8);if(fabsf(y-.60f)<.009f)col=ml(g->col,.7f);if(y<.385f)col=ml(g->col,.8f);}}
 if(pat==2){V q=t;float a=CH==DOG?q.z*15:q.x*15+q.z*4,b=CH==DOG?atan2f(q.x,q.y)*2.6f:q.y*15,r=roundf(b);a+=.5f*((int)fabsf(r)&1);float d=hypotf(a-roundf(a),b-r);if(d<.19f)col=mx(col,v(1,1,1),.85f);}
 if(pat==21){float a=atan2f(l.z,l.x)/.7854f;int k=(int)floorf(a+8);if(k&1)col=mx(col,v(1,1,1),.82f);float e=a-floorf(a+.5f);if(fabsf(e)<.022f)col=ml(col,.8f);}
 if(pat==22){for(int i=0;i<9;i++){float yy=-.36f+i*.095f;PT(fmaxf(fabsf(l.x+.11f-(i&1?.0f:.02f))-(i&1?.045f:.07f),fabsf(l.y-yy)-.009f),0x1d3b66,l.z>0);}}
 if(pat==24){float y=t.y+.012f*sinf(t.x*16);V e=hx(0xe3f1fd);col=mx(col,e,ss(-.006f,.006f,y-WY));PT(fabsf(y-WY)-.012f,0x9fd6ff,.9f);}
 if(pat==23&&l.z>0){float R=hypotf(l.x,l.y);for(int i=0;i<12;i++){float a=i*.5236f;float ca=cosf(a),sa=sinf(a);PT(seg(l.x,l.y,ca*.30f,sa*.30f,ca*(i%3?.325f:.29f),sa*(i%3?.325f:.29f))-(i%3?.009f:.014f),0x40608c,1);}
  /* 刻度之間用扇形表示「最近一小時」 */float an=atan2f(l.x,l.y);if(an<0)an+=6.2832f;if(R<.25f&&an<1.05f)col=mx(col,hx(0x59b7f5),.85f);}
 if(pat==3){float a=atan2f(t.x,t.z)*7+t.y*22;if(a-floorf(a)<.32f)col=mx(col,v(1,1,1),.75f);}
 if(pat==4){float a=t.z*13;a-=floorf(a);if(a<.3f)col=hx(0xfff4e2);}
 if(pat==11&&l.z>0){PT(fmaxf(fabsf(l.x)-.06f,fabsf(l.y-.05f)-.03f),0xfff4dc,1);PT(fabsf(l.x+.09f)-.006f,0x2a7d72,1);PT(fmaxf(fabsf(l.x)-.04f,fabsf(l.y-.055f)-.005f),0x3fae9f,1);}
 if(pat==12&&l.z>0){static const float b[4]={.05f,.09f,.065f,.12f};static const unsigned k[4]={0x5fb4ee,0xff8a9a,0xffc857,0x62c890};for(int i=0;i<4;i++)PT(fmaxf(fabsf(l.x+.066f-i*.044f)-.016f,fabsf(l.y+.075f-b[i]*.75f)-b[i]*.75f),k[i],1);PT(fmaxf(fabsf(l.x)-.09f,fabsf(l.y+.08f)-.004f),0x7a8594,1);}
 if(pat==13&&l.z>0){PT(fmaxf(fabsf(l.x)-.12f,fabsf(l.y-.06f)-.014f),0xb79be8,1);for(int i=0;i<3;i++)PT(fmaxf(fabsf(l.x+.03f)-.08f,fabsf(l.y-.022f+i*.03f)-.0045f),0xb9b2c4,1);PT(fabsf(hypotf(l.x-.085f,l.y+.045f)-.024f)-.005f,0xe8574f,1);}
 if(pat==14&&l.z>0){PT(fmaxf(fabsf(l.x)-.125f,fabsf(l.y)-.085f),0xeaf6ff,1);float a[5][2]={{-.1f,-.05f},{-.05f,-.01f},{-.01f,-.03f},{.04f,.02f},{.10f,.06f}};for(int i=0;i<4;i++)PT(seg(l.x,l.y,a[i][0],a[i][1],a[i+1][0],a[i+1][1])-.008f,0xf0524f,1);PT(seg(l.x,l.y,.10f,.06f,.065f,.06f)-.008f,0xf0524f,1);PT(seg(l.x,l.y,.10f,.06f,.098f,.025f)-.008f,0xf0524f,1);if(l.x*l.x<.0157f&&l.y*l.y<.0073f)*spec=.35f;}
 if(g->mat==STRAW){float a=atan2f(l.x,l.z)*26,b=hypotf(l.x,l.z)*60;if((int)floorf(a)+(int)floorf(b)&1)col=ml(col,.86f);}
 return col;}
static float shadow(V p,V d){float r=1,t=.02f;for(int i=0;i<22&&t<.9f;i++){float h=mapx(ad(p,ml(d,t)));if(h<.0008f)return 0;r=fminf(r,7*h/t);t+=cl(h,.014f,.09f);}return cl(r,0,1);}
static float tone(float x){x*=1.0f;x=x<.75f?x:.75f+.25f*(1-expf(-(x-.75f)/.25f*.8f));return powf(cl(x,0,1),1/2.2f);}
int main(int n,char**a){CH=atoi(a[1]);OU=atoi(a[2]);PO=atoi(a[3]);if(CH==20)LV=PO;if(OU==13&&CH!=20){OU=SNOW;PF=1;}float S=atof(a[4]);
 int IC=CH==20;float cw=IC?1.6f:2.04f,ch=IC?1.6f:2.14f;int WD=lrintf(cw*S),HT=lrintf(ch*S);if(IC){CH=ME;icon(OU);OU=0;}else human();bounds();
 V fwd=nr(v(0,-.13f,-1)),up=nr(cr(cr(fwd,v(0,1,0)),fwd)),rt=v(1,0,0);V L1=nr(v(-.5f,.85f,.75f)),L2=nr(v(.8f,.25f,.35f));
 unsigned char*o=malloc(WD*HT*4);int A=3;
 for(int y=0;y<HT;y++)for(int x=0;x<WD;x++){V acc=v(0,0,0);float al=0;for(int s=0;s<A*A;s++){float u=(x+(s%A+.5f)/A)/S-cw/2,q=ch-(y+(s/A+.5f)/A)/S-(IC?0:.08f);
   V p=ad(ad(ml(rt,u),ml(up,q)),ml(fwd,-1.6f));float t=0;int hit=0,gi=0,pi=0;for(int i=0;i<110&&t<3.2f;i++){float d=map(ad(p,ml(fwd,t)),0,0);if(d<.0012f){hit=1;break;}t+=d*.85f;}
   if(!hit){if(s==4&&al==0&&0)break;continue;}p=ad(p,ml(fwd,t));map(p,&gi,&pi);float e=.0022f;const G*g=&gs[gi];
   float k1=map(ad(p,v(e,-e,-e)),0,0),k2=map(ad(p,v(-e,-e,e)),0,0),k3=map(ad(p,v(-e,e,-e)),0,0),k4=map(ad(p,v(e,e,e)),0,0);V N=nr(v(k1-k2-k3+k4,-k1-k2+k3+k4,-k1+k2-k3+k4));
   float gl,sp;V c=paint(gi,pi,p,&gl,&sp);float ao=0;for(int i=1;i<=4;i++){float h=.028f*i*i*.55f+.01f;ao+=(h-mapx(ad(p,ml(N,h))))*(1.5f/i);}ao=cl(1-ao*2.3f,.25f,1);
   float nl=dt(N,L1),sh=nl>-.2f?shadow(ad(p,ml(N,.012f)),L1):0,wr=(g->mat==SKIN||g->mat==FACE||g->mat==FUR)?.35f:.15f;float df=cl((nl+wr)/(1+wr),0,1)*(.25f+.75f*sh);
   float sky=.5f+.5f*N.y;V amb=mx(v(.40f,.31f,.27f),v(.52f,.54f,.60f),sky);V li=ad(ml(amb,ao),ml(v(.80f,.74f,.64f),df));li=ad(li,ml(v(.10f,.10f,.13f),cl(dt(N,L2),0,1)*ao));
   V r=mv(c,li);V H=nr(sb(L1,fwd));float hs=powf(cl(dt(N,H),0,1),gl)*sp*(.3f+.7f*sh);float fz=powf(1-cl(-dt(N,fwd),0,1),3)*ao;r=ad(r,ml(v(1,.97f,.92f),hs));r=ad(r,ml(mx(c,v(1,1,1),.35f),fz*.28f));
   if(g->mat==SKIN||g->mat==FACE)r=ad(r,ml(v(.10f,.03f,.02f),(1-df)*.5f));
   acc=ad(acc,v(tone(r.x),tone(r.y),tone(r.z)));al+=1;}
  unsigned char*q=o+(y*WD+x)*4;if(al>0){q[0]=acc.x/al*255;q[1]=acc.y/al*255;q[2]=acc.z/al*255;}else q[0]=q[1]=q[2]=0;q[3]=al/(A*A)*255+.5f;}
 fwrite(o,1,WD*HT*4,stdout);fprintf(stderr,"%d %d\n",WD,HT);return 0;}

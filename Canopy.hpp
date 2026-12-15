#pragma once
#include <array>
namespace glass {
// Distances are in the 1254-unit reference camera. Positive Z faces the lens.
// A branch consists of cross sections along a flexible midrib. Cross sections
// can be asymmetrical, with a folded blade rising between the two margins.
struct Canopy {
 static constexpr int S=180, U=10;
 struct Rib {float x,y,wx,wy;};
 enum Type {Tree, Palm, Fern, Blade, Twig, Vine};
 struct Vertex {V rest,pos; float along,across,albedo;};
 struct Branch {
  Type kind;float compliance,phase;
  int rows;
  vector<Vertex> verts;
  vector<Pixel> material;
  int x0,y0,width,height;
 };
 vector<Branch> branches;
 vector<Pixel> understory;
 vector<float> light,cast,blur;
 int n=0;
 float t=0,wind=1,shaft=0,opening=0;
 float px=1;
 static V project(V a){
  float k=2400/(2400-a.z);
  return {627+(a.x-627)*k,627+(a.y-627)*k,a.z};
 }
 static V unproject(V a){
  float k=1-a.z/2400;
  return {627+(a.x-627)*k,627+(a.y-627)*k,a.z};
 }
 static V rotate(V v,float a,float b,float c){
  float x=v.x*cosf(a)-v.y*sinf(a),y=v.x*sinf(a)+v.y*cosf(a);
  float z=v.z*cosf(b)+y*sinf(b);
  return {x*cosf(c)-z*sinf(c),y*cosf(b)-v.z*sinf(b),z*cosf(c)+x*sinf(c)};
 }
 // A gust travels across the valley. Higher frequency components are filtered
 // out on woody boughs. The delay grows along each stem towards the tip.
 float air(float x,float y,float seed,float tip,float flex)const{
  float a=t-x*.00129f-y*.00039f-.24f*tip-.18f*seed;
  float envelope=.82f+.18f*sinf(.68f*a+.35f)+.09f*cosf(.38f*a);
  return wind*envelope*(.71f*sinf(1.59f*a+.23f)+.33f*sinf(2.44f*a+1.23f+.31f*seed)
    +flex*(.19f*sinf(3.91f*a+seed)+.076f*sinf(6.7f*a+seed*3.23f)));
 }
 void add(Type kind,float z,float compliance,float phase,initializer_list<Rib> ribs){
  Branch b{};b.kind=kind;b.compliance=compliance;b.phase=phase;
  int count=int(ribs.size());b.rows=3*(count-1);
  int l=n,r=0,u=n,d=0;
  auto point=[&](int i,int s){
   Rib a=ribs.begin()[clamp(i,0,count-1)];
   return V{a.x+a.wx*s,a.y+a.wy*s,0};
  };
  for(int j=0;j<=b.rows;j++){
   int i=j/3;float f=j/3.f-i;
   auto spline=[&](int s){
    V a=point(i-1,s),b=point(i,s),c=point(i+1,s),d=point(i+2,s);
    return lerp(b,c,smooth(f))+((c-a)*(1-f)+(b-d)*f)*(.5f*f*(1-f));
   };
   float h=float(j)/b.rows;
   V mid=spline(0),edge=spline(1)-mid;
   for(int k=0;k<=U;k++){
    float q=k*2.f/U-1;
    V pos=mid+edge*q;
    pos.z=z+(kind==Tree?9:32)*sinf(h*2.7f)+sqrtf(sq(edge.x)+sq(edge.y))*(.21f*(1-q*q)+.17f*q);
    l=min(l,int(pos.x*px)-3);r=max(r,int(pos.x*px)+4);
    u=min(u,int(pos.y*px)-3);d=max(d,int(pos.y*px)+4);
    b.verts.push_back({unproject(pos),pos,h,q,1});
   }
  }
  b.x0=max(0,l);b.y0=max(0,u);b.width=min(n,r)-b.x0;b.height=min(n,d)-b.y0;
  b.material.resize(b.width*b.height);
  branches.push_back(std::move(b));
 }
 void build(){
  // Background trunks and crowns, followed by palms, pendulous twigs and
  // near-bank plants. A tree's roots are the first cross section.
  add(Tree,-420,.013f,1.3f,{{695,601,139,0},{719,479,176,3},{743,333,161,9},{798,193,140,11},{807,97,62,20}});
  add(Tree,-358,.012f,2.1f,{{910,575,106,0},{953,417,123,5},{969,299,110,7},{947,207,79,21},{934,163,36,19}});
  add(Tree,-244,.014f,3.8f,{{572,652,93,0},{565,560,86,0},{581,489,116,8},{568,416,109,-10},{546,361,55,0}});
  add(Tree,12,.006f,.8f,{{310,615,121,0},{329,465,129,0},{354,300,120,0},{420,172,93,-10},{467,91,76,-14},{479,66,34,-8}});
  add(Tree,40,.016f,1.15f,{{507,565,49,0},{507,394,43,0},{519,247,34,0},{532,119,41,-5},{540,54,24,-5}});
  add(Tree,51,.024f,2.9f,{{1098,608,64,0},{1080,524,72,-5},{1095,437,67,-7},{1069,376,59,-8},{1042,312,35,-7}});
  // The near hanging palm and sprays of young leaves in the light gap.
  add(Palm,93,.051f,.57f,{{561,50,5,11},{618,68,-7,42},{680,91,-12,56},{732,123,-13,49},{772,153,-15,38},{797,190,-6,16}});
  add(Twig,109,.075f,2.7f,{{543,56,19,-6},{560,111,41,-16},{589,145,49,-29},{598,188,28,2},{576,227,16,6}});
  add(Twig,122,.069f,1.7f,{{606,90,33,-7},{638,144,42,-25},{674,181,48,-28},{691,223,56,-17},{691,260,45,-8},{694,302,38,-9},{685,330,11,-4}});
  add(Twig,114,.105f,1.31f,{{553,223,7,0},{564,281,29,-5},{606,321,14,-23},{652,341,3,-23},{693,345,-1,-10},{733,365,3,-21},{778,376,1,-7}});
  add(Vine,142,.031f,2.47f,{{632,40,9,0},{627,121,8,1},{620,227,7,0},{607,319,7,2},{577,398,6,4},{532,447,4,7},{500,457,1,6},{474,444,-2,5}});
  add(Twig,99,.079f,1.96f,{{533,433,1,24},{588,445,-3,26},{644,456,-2,28},{686,470,-4,23},{717,485,-5,9}});
  add(Twig,126,.105f,.35f,{{447,269,-10,-15},{463,239,29,25},{478,233,27,34},{499,245,12,35},{508,265,8,17}});
  // Right bank.
  add(Blade,182,.080f,1.5f,{{1142,483,9,-4},{1100,460,9,-22},{1058,454,4,-25},{1011,456,-3,-14},{965,465,1,-2}});
  add(Blade,194,.123f,2.86f,{{1136,494,4,10},{1105,504,10,19},{1072,520,14,17},{1047,543,10,12},{1031,564,2,2}});
  add(Blade,216,.145f,3.09f,{{1149,512,3,-3},{1124,495,8,-17},{1098,483,6,-14},{1071,473,1,-2}});
  add(Blade,201,.137f,.82f,{{1121,604,3,-4},{1082,584,4,-10},{1032,572,2,-9},{996,578,-4,-9},{973,589,-1,-2}});
  add(Fern,208,.089f,1.85f,{{1135,632,0,-13},{1080,624,0,-22},{1031,640,8,-32},{997,667,18,-32},{947,697,12,-16},{920,709,3,-4}});
  add(Fern,237,.129f,1.1f,{{1064,645,5,8},{1030,636,3,22},{994,644,8,26},{959,661,14,18},{943,682,10,10},{938,699,3,3}});
  add(Fern,187,.102f,2.64f,{{553,644,0,9},{589,642,0,14},{622,643,-1,12},{651,655,-3,6}});
  // Left bank. Fronds trail their stems, independent of the bark behind them.
  add(Blade,224,.117f,2.7f,{{164,397,3,0},{175,424,35,-8},{184,460,47,-11},{192,505,32,-4},{193,546,3,1}});
  add(Blade,218,.143f,1.1f,{{191,392,1,3},{240,426,-4,5},{272,451,-9,12},{295,474,-6,9},{304,503,-1,1}});
  add(Blade,259,.146f,.52f,{{83,773,7,3},{119,754,6,14},{158,755,2,18},{192,773,-6,12},{213,788,-1,2}});
  add(Fern,247,.085f,1.78f,{{104,666,6,20},{164,639,7,26},{225,633,2,29},{275,643,-6,32},{318,670,-10,28},{344,701,-6,19},{355,726,-1,4}});
  add(Fern,287,.088f,2.52f,{{97,690,2,22},{151,675,4,33},{220,694,-10,49},{275,724,-22,46},{308,769,-24,36},{327,813,-14,21},{335,863,-2,2}});
  add(Fern,265,.136f,2.21f,{{466,763,0,10},{495,750,3,17},{534,745,2,19},{561,753,-6,17},{577,774,-4,7}});
 }
 // Map camera samples onto the rest geometry once, then use the same UVs
 // for the full animation. Alpha selects the gaps between pinnate leaflets.
 template<class F> void raster(const Branch& b,bool rest,F paint)const{
  auto triangle=[&](const Vertex& A,const Vertex& B,const Vertex& C){
   V a=A.pos*px,b=B.pos*px,c=C.pos*px;
   V e=b-a,f=c-a;
   float area=e.x*f.y-f.x*e.y;
   if(fabsf(area)<1.e-6f)return;
   float inv=1/area;
   int x0=max(0,(int)floorf(min({a.x,b.x,c.x}))),x1=min(n,(int)ceilf(max({a.x,b.x,c.x})));
   int y0=max(0,(int)floorf(min({a.y,b.y,c.y}))),y1=min(n,(int)ceilf(max({a.y,b.y,c.y})));
   V p=rest?V{A.along,A.across,1}:project(A.rest)*px;
   V q=rest?V{B.along,B.across,1}:project(B.rest)*px;
   V r=rest?V{C.along,C.across,1}:project(C.rest)*px;
   p.z=A.albedo;q.z=B.albedo;r.z=C.albedo;
   q=q-p;r=r-p;
   for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
    float dx=x+.5f-a.x,dy=y+.5f-a.y;
    float u=(f.y*dx-f.x*dy)*inv,v=(e.x*dy-e.y*dx)*inv;
    if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
    paint(x,y,p+q*u+r*v);
   }
  };
  for(int j=0;j<b.rows;j++)for(int i=0;i<U;i++){
   auto *p=&b.verts[j*(U+1)+i];
   triangle(*p,p[1],p[U+1]);triangle(p[U+1],p[1],p[U+2]);
  }
 }
 void prepare(const vector<Pixel>& source,int width){
  n=width;px=n/1254.f;build();
  light.resize(S*S);cast.resize(S*S);blur.resize(S*S);
  understory=source;
  vector<float> cover(n*n,0);
  for(auto& b:branches){
   raster(b,true,[&](int i,int j,V uv){
    V c=source[j*n+i].rgb();
    float edge=1-fabsf(uv.y);
    float bottom=min(uv.x,1-uv.x);
    float g=c.y-.49f*c.x-.51f*c.z;
    float alpha=smooth(edge*8)*smooth(bottom*22);
    if(b.kind==Tree)alpha=smooth(edge*2.15f)*smooth(bottom*4.8f);
    if(b.kind==Palm)alpha*=.26f+.74f*smooth((g+5)*.045f);
    if(b.kind==Twig)alpha*=smooth((g-4)*.068f);
    if(b.kind==Vine)alpha*=smooth((120-c.y)/56);
    if(b.kind==Blade)alpha*=.19f+.81f*smooth((g-2)*.072f);
    if(b.kind==Fern){
      float lamina=max(smooth((g-5)*.064f),smooth((c.y-80)*.024f));
      alpha=smooth(edge*11)*smooth(bottom*19)*(.12f+.88f*lamina);
    }
    float x=(i+.5f)/n,y=(j+.5f)/n;
    alpha*=smooth((.454f-sqrtf(sq(x-.5f)+sq(y-.476f)))*63);
    // Keep the bright rim fixed.
    if(c.z>190&&c.x>184&&y<.19f)alpha*=.04f;
    if(i<b.x0||j<b.y0||i>=b.x0+b.width||j>=b.y0+b.height)return;
    Pixel &d=b.material[(j-b.y0)*b.width+i-b.x0];d.set(c*alpha);
    d.a=byte(alpha*255);
    if(b.kind!=Tree) cover[j*n+i]=max(cover[j*n+i],alpha);
   });
  }
  // Estimate the obscured understory on the reverse side of each silhouette.
  // Nearby unoccluded samples supply the indirect colour at newly exposed edges.
  vector<int> active;
  for(int j=1;j<n-1;j++)for(int i=1;i<n-1;i++){
   int h=i+j*n;if(cover[h]>.14f)active.push_back(h);
  }
  vector<Pixel> backing=source;
  for(int step=1;step<=max(3,int(px*15));step++){
   for(int h:active){
    V c={0,0,0};float sum=0;
    for(int k:{-1,1,-n,n}){
     float f=1-cover[h+k]*.985f;
     c=c+understory[h+k].rgb()*f;sum+=f;
    }
    backing[h].set(c*(1/sum));
   }
   for(int h:active)understory[h]=backing[h];
  }
  for(int h:active){
   V back=understory[h].rgb();
   int x=h%n,y=h/n;
   if((x<.3f*n&&y>.485f*n)||(x>.725f*n&&y>.46f*n)){
    // On the dark forest floor the bright pinnae obscure roughly textured
    // moss. Sample the neighbouring bank for additional high frequencies.
    int refx=(x<.3f*n?.326f:.747f)*n+(x%max(n/38,1));
    int refy=.61f*n+(y%max(n/27,1));
    V rock=source[refy*n+refx].rgb();
    back=lerp(back,rock,.38f)*.77f;
   }
   understory[h].set(lerp(source[h].rgb(),back,smooth(cover[h]*1.56f)));
  }
  // Trunks are behind the blades. They must never carry a second copy of
  // a foreground fern as its tip sweeps across their silhouettes.
  for(auto &b:branches)if(b.kind==Tree){
   for(int y=0;y<b.height;y++)for(int x=0;x<b.width;x++){
    int h=(y+b.y0)*n+x+b.x0;
    Pixel &p=b.material[y*b.width+x];
    if(cover[h]>.14f)p.set(understory[h].rgb()*(p.a/255.f));
   }
  }
 }
 void bend(Branch& b){
  auto& v=b.verts;
  V root=v[U/2].rest,tip=v[v.size()-1-U/2].rest;
  float dir=tip.y>root.y?-1.f:1.f;
  if(fabsf(tip.x-root.x)>fabsf(tip.y-root.y))dir=tip.x>root.x?-1.f:1.f;
  V anchor=root,previous=root;
  float flex=b.kind==Tree?.12f:(b.kind==Vine?.35f:1.f);
  for(int row=0;row<=b.rows;row++){
   Vertex* p=&v[row*(U+1)];
   float s=p[0].along;
   V mid=p[U/2].rest;
   float a=air(root.x,root.y,b.phase,s,flex);
   float lift=air(root.x+114,root.y,b.phase+.42f,s,flex);
   float stiffness=b.compliance*dir;
   float yaw=stiffness*a*(.24f+1.31f*s);
   float roll=b.compliance*lift*s*.78f;
   float twist=b.compliance*lift*s*1.35f;
   anchor=anchor+rotate(mid-previous,yaw,roll,twist);
   previous=mid;
   for(int i=0;i<=U;i++){
    auto &q=p[i];
    float qv=q.across;
    float flutter=flex*b.compliance*qv*qv*s*.29f*sinf(t*4.1f-6*s+b.phase);
    if(b.kind==Fern || b.kind==Palm)
     flutter+=wind*.041f*qv*qv*sinf(t*4.74f-15*s+qv+b.phase)*(.6f+.35f*a);
    V local=rotate(q.rest-mid,yaw+flutter,roll+flutter,twist+flutter);
    V pos=anchor+local;
    // Liana tied to both ends, with the largest excursion in the loop.
    if(b.kind==Vine)pos=lerp(q.rest,pos,smooth((1-s)*4));
    q.pos=project(pos);
    q.albedo=1+.8f*roll-1.3f*twist*qv+.86f*flutter;
   }
  }
 }
 void draw(const Branch& b,Pixel* out){
  raster(b,false,[&](int i,int j,V uv){
   float u=uv.x-b.x0-.5f,v=uv.y-b.y0-.5f;
   int x=(int)u,y=(int)v;
   if(x<0||y<0||x>=b.width-1||y>=b.height-1)return;
   u-=x;v-=y;
   const Pixel *p=&b.material[y*b.width+x];
   float a=(1-u)*(1-v),d=u*(1-v),e=(1-u)*v,f=u*v;
   float opacity=(a*p->a+d*p[1].a+e*p[b.width].a+f*p[b.width+1].a)/255;
   if(opacity<.003f)return;
   V color=p->rgb()*a+p[1].rgb()*d+p[b.width].rgb()*e+p[b.width+1].rgb()*f;
   auto &dest=out[j*n+i];
   dest.set(color*uv.z+dest.rgb()*(1-opacity));
  });
 }
 // Soft shadow of an elliptical leaf on a receiver, in light-space.
 static void leafShadow(vector<float>& dst,float x,float y,float a,float b,float angle,float density){
  float sn=sinf(angle),cs=cosf(angle),r=max(a,b)+1;
  int L=max(0,int(x-r)),R=min(S,int(x+r+1)),T=max(0,int(y-r)),B=min(S,int(y+r+1));
  float ia=1/a,ib=1/b;
  for(int j=T;j<B;j++)for(int i=L;i<R;i++){
   float dx=i-x,dy=j-y;
   float h=1-sq((cs*dx+sn*dy)*ia)-sq((cs*dy-sn*dx)*ib);
   if(h>0)dst[i+j*S]*=1-density*smooth(h*1.52f);
  }
 }
 void shadows(){
  fill(cast.begin(),cast.end(),1);
  fill(light.begin(),light.end(),1);
  // Project each near-bank midrib and its leaflets down and to the left.
  for(const Branch& b:branches){
   if(b.kind==Tree)continue;
   for(int j=1;j<=b.rows;j+=2){
    auto p=&b.verts[j*(U+1)];
    auto P=p[U/2].pos;
    auto d=p[U].pos-P;
    float angle=atan2f(d.y,d.x);
    float radius=sqrtf(d.x*d.x+d.y*d.y);
    float offset=(b.kind==Vine?16.f:26.f)+.14f*(P.z-b.verts[U/2].pos.z);
    leafShadow(cast,(P.x-.48f*offset)*S/1254,(P.y+offset)*S/1254,
       1.1f+radius*S/1254,2.4f,angle,b.kind==Vine?.105f:.136f);
   }
  }
  // Upper story boughs outside the camera frustum screen the sunlight.
  // Project their leaf clusters rather than scrolling a noise texture.
  for(int k=0;k<85;k++){
   float x=rnd(k+103)*S,y=rnd(k+373)*.92f*S;
   float phi=rnd(k+87)*tau;
   float v=air(1254*x/S,1254*y/S-280,phi*.46f,.81f,.82f);
   float reach=5+9*rnd(99+k);
   for(int j=0;j<7;j++){
    float s=(j+1.f)/7,angle=phi+.43f*v*s;
    float along=s*reach,side=(j%2?1:-1)*3.f;
    float a=x+along*cosf(angle)-side*sinf(angle)+v*2.7f;
    float b=y+along*sinf(angle)+side*cosf(angle)+v;
    leafShadow(light,a,b,4+4*rnd(k*7+j),2.6f+1.6f*rnd(k+12*j),angle+.32f*side,.62f);
   }
  }
  const auto& tip=branches[6].verts[branches[6].verts.size()-U/2-1];
  const auto& twig=branches[8].verts[branches[8].verts.size()-U/2-1];
  V dp=tip.pos-project(tip.rest),dq=twig.pos-project(twig.rest);
  shaft=.818f+(.88f*dp.x+.17f*dq.x)/1254;
  opening=clamp(.69f-.021f*dp.y+.009f*dq.x,.25f,1.12f);
  for(int y=0;y<S;y++)for(int x=0;x<S;x++){
   int h=y*S+x;
   float f=(x+.47f*y)/S;
   float beam=1/(1+sq(15*(f-shaft)));
   float gain=.759f+.324f*light[h]+.144f*beam*opening;
   light[h]=gain*cast[h];
  }
  for(int step:{1,S}){
   blur=light;
   for(int j=1;j<S-1;j++)for(int i=1;i<S-1;i++){
    int h=j*S+i;light[h]=(blur[h-step]+2*blur[h]+blur[h+step])*.25f;
   }
  }
 }
 float shade(float x,float y)const{
  float u=clamp(x*S,0.f,S-1.01f),v=clamp(y*S,0.f,S-1.01f);
  int a=int(u),b=int(v);u-=a;v-=b;
  const float* p=light.data()+a+b*S;
  return (1-v)*(p[0]+u*(p[1]-p[0]))+v*(p[S]+u*(p[S+1]-p[S]));
 }
 float sun(float x,float y)const{return opening*sat(1-fabsf(x+.47f*y-shaft)*7.5f);}
 void illuminate(Pixel* out)const{
  vector<float> rays(n*2);
  float inv=1.f/n;
  for(int i=0;i<2*n;i++){
   float d=i*inv-shaft;
   rays[i]=opening*(.207f/(1+sq(39*d))+.149f/(1+sq(99*(d-.032f)))
         +.118f/(1+sq(59*(d+.064f)))+.106f/(1+sq(93*(d-.066f))));
  }
  for(int j=n*.025f;j<n*.928f;j++){
   float y=j*inv,v=y*S;
   int iy=int(v);v-=iy;
   float envelope=smooth((y-.06f)*11)*smooth((.655f-y)*5);
   float floorWeight=1-.52f*smooth((y-.638f)*10);
   float h=.454f*.454f-sq(y-.476f);
   if(h<=0)continue;
   int x0=max(0,int(n*(.5f-sqrtf(h))));
   for(int i=x0;i<n-x0;i++){
    float x=i*inv,u=x*S;
    float mask=smooth((h-sq(x-.5f))*43);
    int ix=int(u);u-=ix;
    auto l=&light[iy*S+ix];
    float q=(1-v)*(l[0]+u*(l[1]-l[0]))+v*(l[S]+u*(l[S+1]-l[S]));
    Pixel &p=out[j*n+i];V c=p.rgb();
    float f=smooth((x-.378f)*9)*smooth((.892f-x)*9)*envelope;
    float haze=f*rays[i+int(.47f*j)]*q;
    float gain=(q-1)*floorWeight;
    float sparkle=sat((c.y-79)*.012f)*sat(1.67f*gain);
    float response=sat(1.32f-c.y*.0038f);
    V sunlit=c*(1+gain*response)+V{246,216,148}*(haze*response)+V{32,24,7}*sparkle;
    p.set(lerp(c,sunlit,mask));
   }
  }
 }
 template<class Birds> void render(const vector<Pixel>& base,Pixel* out,int size,float now,float strength,Birds flight){
  if(!n)prepare(base,size);
  t=now;wind=strength;
  for(int i=0;i<n*int(.696f*n);i++){
   auto p=understory[i],q=base[i];
   if(p.r!=q.r||p.g!=q.g||p.b!=q.b)out[i]=p;
  }
  for(auto &b:branches)bend(b);
  shadows();
  for(size_t i=0;i<branches.size();i++){
   if(i==12)flight();
   draw(branches[i],out);
  }
  illuminate(out);
 }
};
}

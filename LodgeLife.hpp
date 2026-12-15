// Respiratory expansion of the upper rib cage and flank. Root the coat at the
// shoulder, hip and the curled tail. The muzzle and the front paws stay asleep.
inline void Lodge::retriever(){
 float a=t*tau/3.89f+.19f*sinf(.74f*t)+.21f*sinf(.173f*t);
 float breath=powf(.5f-.5f*cosf(a+.21f*(1-cosf(a))),1.36f)*(.88f+.12f*sinf(t*.85f));
 breath+=.23f*ga((fmodf(t,22)-11)*1.23f);
 struct Vertex{float x,y,u,v,shade;};
 auto vertex=[&](float x,float y){
    float angle=atan2f((y-763)/65,(x-715)/99);
    float l=(x-713)/87.f,h=(y-770)/76.f;
    float trunk=sqrtf(sat(1-.83f*l*l-.77f*h*h));
    float pivot=edge(x,635,691)*edge(x,809,751)*edge(y,781,741);
    float fur=1+.026f*sinf(angle*63)+.012f*sinf(x*3.1f);
    float radius=breath*pivot*fur*(.93f+.13f*trunk);
    float dy=radius*(4.7f-.024f*(y-708));
    float dx=radius*(.54f+1.9f*l);
    float shading=1+.043f*radius*(.55f-h-l);
    return Vertex{x+dx,y-dy,x,y,shading};
 };
 auto tri=[&](Vertex A,Vertex B,Vertex C){
    float dx=B.x-A.x,dy=B.y-A.y,ex=C.x-A.x,ey=C.y-A.y;
    float inv=1.f/(dx*ey-dy*ex);
    int i0=int(px*min({A.x,B.x,C.x})),i1=int(px*max({A.x,B.x,C.x}));
    int j0=int(px*min({A.y,B.y,C.y})),j1=int(px*max({A.y,B.y,C.y}));
    for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){
       float x=(i+.5f)/px-A.x,y=(j+.5f)/px-A.y;
       float u=(x*ey-y*ex)*inv,v=(y*dx-x*dy)*inv;
       if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
       float w=1-u-v;
       out[j*n+i].set(source(A.u*w+B.u*u+C.u*v,A.v*w+B.v*u+C.v*v)*(A.shade*w+B.shade*u+C.shade*v));
    }
 };
 // Follow the silhouette along the dog's back. The leading edge carries
 // a thin fringe of backlit guard hairs in front of the chair.
 constexpr float contour[]={733,725,721,717,713,710,707,705,703,701,700,700,701,703,705,708,713,719,727,735,747};
 Vertex row[2][81];
 for(int j=0;j<=27;j++){
   auto z=row[j&1];auto old=row[1-(j&1)];
   for(int i=0;i<=80;i++){
     int k=min(i/4,19);
     float top=mix(contour[k],contour[k+1],(i-k*4)*.25f)-2.5f;
     z[i]=vertex(625+2.25f*i,mix(top,782,j/27.f));
     if(j&&i){tri(old[i-1],z[i-1],z[i]);tri(old[i-1],z[i],old[i]);}
   }
 }
}
inline void Lodge::atmosphere(){
 // Project penumbras away from the centroid of the moving plume.
 auto shadow=[&](float x,float y,float a,float b,float length,float strength,float angle){
    float sweep=length*(shift*.66f+light);
    float h=b+fabsf(angle)*a+length;
    region(x-a-length,y-h,x+a+length,y+h,[&](float i,float j,Pixel& p){
       float dx=i-x,dy=j-y-angle*dx;
       float q=sq(dx/a)+sq(dy/b),e=sq((dx-sweep*.53f)/a)+sq((dy-sweep)/b);
       if(min(e,q)>1)return;
       float m=(sq(sat(1-e))-sq(sat(1-q)))*strength;
       p.set(p.rgb()*(1-m));
    });
 };
 shadow(393,488,24,44,7,.35f,.48f); shadow(438,489,23,48,8,.35f,.38f);
 shadow(460,666,25,48,8,.29f,-.2f);
 shadow(545,753,81,18,8,.34f,.084f);
 shadow(728,817,100,14,5,.23f,.078f);
 shadow(363,912,62,12,8,.35f,.128f);shadow(457,878,52,10,7,.31f,.08f);
 shadow(446,949,46,12,7,.31f,.08f);shadow(792,739,32,12,5,.19f,.11f);
 for(int j=0;j<7;j++)shadow(199+19*j,715-2.7f*j,13,20,7,.28f,-.2f);
 // Three layers of snowfall behind the glazing. The blue of the scene
 // distinguishes panes from the tree, frames, chair and timber beams.
 for(int i=0;i<1480;i++){
   float depth=rnd(i*31+1);depth*=depth;
   float speed=19+depth*61+13*rnd(i*31+2),wind=sin(.71f*t+3*depth);
   float y=74+552*frac(rnd(i*31+3)+t*(speed/552.f));
   float x=469+490*frac(rnd(i*31+4)+t*(5+depth*10)/490.f)+wind*14+sin(y*.018f+t*.77f+i)*8;
   if(x<503||x>915||y>600||y<110)continue;
   float size=max(1.13f/px,.92f+2.64f*depth+.58f*rnd(i*31+5));
   float alpha=(.26f+.62f*depth)*(.76f+.24f*sin(i+t*2.7f));
   region(x-size,y-size*1.25f,x+size,y+size*1.25f,[&](float X,float Y,Pixel& p){
     if(p.a!=255||p.b<=p.r+17||p.b<=p.g+5)return;
     float d=sq((X-x)/size)+sq((Y-y)/(size*1.25f));
     float m=sq(sat(1-d))*alpha*edge(p.b-p.r,17,50);
     if(m>0)p.set(lerp(p.rgb(),{228,242,255},m));
   });
 }
 // Existing bulbs have individual electrical and reflected light profiles.
 for(auto b:bulbs){
    float phase=b.phase+t*b.speed;
    float q=.51f+.32f*cosf(phase)+.17f*sinf(1.67f*phase);
    float pulse=sq(sat((q-.66f)*3));
    float r=13+4*sinf(b.phase);
    float k=(q-.48f)*.96f;
    region(b.x-r,b.y-r,b.x+r,b.y+r,[&](float x,float y,Pixel& p){
       float g=sat(1-(sq(x-b.x)+sq(y-b.y))/sq(r));
       if(g>0 && p.a==255){
         V c=p.rgb();
         p.set(c+(c*.63f+V{80,56,26})*(k*g*g));
       }
    });
    if(pulse>0){
      bloom(b.x,b.y,32,32,V{57,31,9}*pulse);
      bloom(b.x,b.y,4,5,V{81,121,160}*pulse);
      bloom(b.x,b.y,14,1.9f,V{92,71,45}*pulse);
      bloom(b.x,b.y,1.8f,16,V{100,77,50}*pulse);
    }
 }
 bloom(976,208,38,38,V{38,31,15}*(.45f+.55f*sinf(1.56f*t)));
 // Individual wicks glow inside the glass. Retain the lantern's iron upright.
 auto candle=[&](float x,float y,float h,int seed,bool clear){
    float pulse=noise(t*3.5f,seed*6.7f)*.64f+noise(t*6.9f,seed*3.1f)*.36f;
    float bend=noise(t*2.35f,seed*11.f)+.35f*noise(t*6.f,seed*3.8f);
    float height=h*(1+.19f*pulse);
    bloom(x,y,3.8f*h,3.5f*h,V{58,34,11}*pulse);
    bloom(x,y,1.63f*h,1.85f*h,V{43,24,12}*pulse);
    region(x-h*.62f,y-h*1.34f,x+h*.62f,y+2,[&](float i,float j,Pixel& p){
       if(seed==5 && (i>439&&i<446))return;
       float u=(y-j)/height,dx=(i-x)/h;
       float m=clear?edge(fabsf(dx),.48f,.23f)*edge(y-j,-.3f,1.5f)*edge((y-j)/h,1.25f,.9f):0;
       V c=lerp(p.rgb(),V{229,144,63}*(.89f+.11f*pulse),m);
       if(u>0&&u<1){
         float width=(.07f+.21f*sinf(3.14f*powf(u,.71f)))*(1-.48f*u);
         float v=(dx-.24f*bend*u*u-.038f*u*sinf(9*t+seed+u*5))/width;
         float mask=sat((1-fabsf(v))*width*h*px+.5f)*edge(u,1,.87f);
         c=lerp(c,V{255,249,193}+V{0,6,60}*ga(v*1.6f),mask);
       }
       p.set(c);
    });
    bloom(x+h*bend*.11f,y-.43f*h,.84f*h,1.19f*h,V{42,54,30}*(.73f+.23f*pulse));
 };
 candle(226.5f,310,16,1,true);candle(439,375,11,2,true);
 candle(293,364,11,3,false);candle(727,630,11,4,false);
 candle(438,657,12,5,false);candle(540,824,14,6,false);
 // Two continuously rising, entraining ribbons per mug.
 auto steam=[&](float x,float y,float size,float seed){
    for(int i=0;i<2;i++){
      float k=seed+i*3.3f;
      float length=size*(i?.86f:1.f);
      int rows=int(length*px);
      for(int j=0;j<rows;j++){
        float f=j/float(rows),a=j/px,travel=a-28*t;
        float width=3.1f+f*10.f+2.f*noise(t*.63f,k);
        float cx=x+(i?6.f:-6.f)+(.18f+f)*(12*noise(travel*.029f,k+t*.22f)+4*sinf(travel*.102f+k))+a*.049f;
        float m=edge(f,0,.11f)*edge(f,.98f,.29f)*(.142f+.092f*noise(travel*.035f,4*k));
        int row=int(y*px)-j;
        for(int p=int((cx-width*1.8f)*px);p<=(cx+width*1.8f)*px;p++){
          float dx=((p+.5f)/px-cx)/width;
          float density=ga(dx*1.34f)+.29f*ga((dx-.86f)*3.2f);
          Pixel& dest=out[row*n+p];
          dest.set(lerp(dest.rgb(),{255,243,216},m*density));
        }
      }
    }
 };
 steam(326,838,102,2.1f);steam(408,826,107,5.6f);steam(405,892,74,8.7f);
}

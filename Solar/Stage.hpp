inline void View::stage(){
 for(int j=0;j<n;j++)for(int i=0;i<n;i++){
   float x=(i+.5f-cx)/r,y=(j+.5f-cy)/r,d=sqrtf(x*x+y*y),h=(j+.5f)/n;
   P& p=pix[i+n*j];
   float grain=rand01(j*n+i)-.5f;
   float a=atan2f(y,x);
   float rim=(1-d);
   float edge=sat(.5f+rim*r);
   V c={};
   if(edge>0){
     float u=.507f+.218f*(x*.827f+y*.562f);
     float v=.499f+.405f*(-.562f*x+.827f*y+.14f);
     V mw=tex.star.sample(u,v);
     float l=(mw.x+mw.y+mw.z)*.333f;
     V gal=V{1.04f,1.08f,1.19f}*mw*(3.25f/(1+l*.014f));
     float nebula=ga((v-.5f)*8.2f);
     float mist=ga((v-.498f)*3.1f)*ga((u-.48f)*5.8f);
     c=V{3,5,12}+gal+V{3,8,17}*mist+V{8,5,6}*nebula+V{7,15,22}*(d*d*d*d);
     c=c+V{10,20,36}*ga((y+.62f)*2.1f)*ga((x-.3f)*1.6f)+V{2,2,3}*grain;
     // Low-iron glass: tint at grazing angles, internal reflections, and two softboxes.
     float e=1-sqrtf(sat(1-d*d)),e2=e*e;
     c=c*(1-.64f*sm((d-.93f)*19));
     float light=.6f-.23f*y-.13f*x+.24f*cosf(5*a+.75f)+.12f*sinf(12*a);
     float streak=ga((rim-.007f)*350)+.49f*ga((rim-.024f)*520)+.18f*ga((rim-.042f)*490);
     c=c+V{63,86,120}*(e2*light)+V{157,195,222}*(streak*light)
       +V{120,120,112}*(ga((rim-.016f)*141)*(.35f+.29f*cosf(6*a)));
     c=c+V{226,242,255}*(ga((rim-.0018f)*820)*.88f+ga((rim-.032f)*380)*.30f*light);
     auto reflect=[&](float dir,float length,float dist,float width){
        float s=remainderf(a-dir,tau)/length;
        float fall=sm((1-fabsf(s))*2.7f);
        float b=(rim-dist+.026f*s*s)/(width*(1-.72f*sat(s*s)));
        return fall*(.72f*ga(b)+.45f*ga(b*.46f)+.29f*ga((b-.53f)*6));
     };
     float glint=reflect(-2.31f,.37f,.062f,.014f)+.65f*reflect(-2.32f,.3f,.084f,.0028f)
       +.91f*reflect(-.69f,.27f,.046f,.008f)+.82f*reflect(2.38f,.31f,.031f,.005f)
       +.41f*reflect(.74f,.43f,.049f,.006f)+.48f*reflect(-1.56f,.39f,.014f,.004f);
     c=c+V{196,222,255}*glint+V{44,56,71}*(ga((a+2.31f)*3.9f)*ga((rim-.083f)*7))
        +V{219,146,69}*(ga((d-.949f)*110)*ga((y-.928f)*8));
     c=c+V{22,27,35}*ga((x+.48f)*5.3f)*ga((y+.67f)*6);
     c=c+V{39,53,70}*(ga((x-.818f)*11)*ga((y+.23f)*4.2f));
     float gloss=ga((y-.907f)*29)*ga(x*2.7f);
     c=c+V{67,35,13}*gloss;
   }
   p.a=byte(edge*255);p.set(V{min(255.f,c.x),min(255.f,c.y),min(255.f,c.z)}*edge);
   // Turned metal and lacquer base, with fine knurling and a brass inlay.
   if(h>.861f && fabsf(x)<.62f){
    float w=.502f+.024f*sm((h-.933f)*95)+.009f*ga((h-.917f)*252);
    float q=x/w,z=sqrtf(sat(1-q*q));
    float b=h-.902f-.019f*z;
    float start=.902f-.019f*z;
    if(h<start || abs(q)>1 || b>.057f)continue;
    if(b<0 && d<.993f)continue;
    float f=atan2f(q,z);
    float gl=.09f+.39f*ga((f+.71f)*3)+.57f*ga((f-.52f)*6)+.36f*ga((f-1.23f)*15)+.25f*ga((f+1.24f)*20)
         +.22f*ga((f+.45f)*26)+.10f*ga((f-.4f)*27)+.067f*cosf(8*f);
    float brushing=.058f*sinf(2098*b)+.036f*cosf(1780*b+f)+.084f*grain;
    V brass=V{199,131,55}*(.18f+gl+brushing)+V{68,79,80}*sq(gl);
    V dark=V{11,10,12}+V{32,32,36}*(gl+.42f*brushing)+V{17,8,3}*ga((b-.013f)*108);
    V metal=dark+V{56,38,21}*ga((b-.036f)*486);
    if(b<.0085f)metal=brass*(.64f+.37f*cosf(b*533)) + V{159,144,106}*ga((b-.0022f)*1100);
    if(b>.009f && b<.013f)metal=brass*.72f;
    if(b>.017f && b<.032f){
      float cuts=powf(sat(cosf(f*340)),3);
      metal=dark*(.71f+.33f*cuts)+brass*(.14f*cuts+.06f);
    }
    if(b>.036f && b<.047f)metal=brass*(.56f+.54f*ga((b-.039f)*311))+V{135,115,91}*ga((b-.037f)*1034);
    if(b>.047f)metal=dark*(1-.79f*sm((b-.047f)*135))+brass*(.35f*ga((b-.05f)*880));
    if(b<0)metal=brass*.58f;
    p.set(metal);p.a=255;
   }
 }
}
inline void View::stars(){
 for(int i=1;i<=7500;i++){
   V q={rand01(i*7)*2-1,rand01(i*7+1)*2-1,0};
   float d=dot(q,q); if(d>.903f)continue;
   float b=rand01(i*7+2);b=b*b*b*b;
   float size=(.0009f+.0022f*b)*r;
   V col=mix({115,169,255},{255,210,158},rand01(i*7+4));
   float l=(.16f+.84f*b)*(.36f+rand01(i*7+5)*.8f)*sm((.91f-d)*13);
   if(b>.91f){point(q,max(2.f,size*3.4f),col,l*.134f);l*=1.32f;}
   point(q,max(1.05f,size),col,l);
 }
}
inline void View::tracks(){
 for(int k=1;k<=8;k++){
   float inc=body[k].inc*rad,K=sinf(tilt+inc);
   for(int j=0;j<n;j++)for(int i=0;i<n;i++){
     V p={(i+.5f-cx)/r,(j+.5f-cy)/r,0};
     float x=dot(p,X),y=(-X.y*p.x+X.x*p.y)/K;
     float g=sqrtf(x*x+y*y);
     if(fabsf(g-body[k].orbit)>.012f)continue;
     float h=fabsf(g-body[k].orbit)*r*g/max(.001f,sqrtf(x*x+y*y/(K*K)));
     float l=ga(h/max(.49f,.00104f*r))*(.36f+.13f*y/body[k].orbit)+.032f*ga(h/2.5f);
     P& px=pix[j*n+i];px.set(px.rgb()+V{159,157,137}*l);
   }
 }
}

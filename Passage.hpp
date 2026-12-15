#pragma once
namespace glass {
// Distances along the spine run from the tip of the rostrum to the fluke hinge.
// Y points down, Z towards the glass. The flukes beat vertically in body space.
inline void World::cetacean(bool whale,float cx,float cy,float len,float dir,float pitch,float roll,float beat,float opacity,float yaw){
 if(opacity<.003f || cx+len*.64f<.093f || cx-len*.64f>.91f)return;
 int r=min(n/4,int(n*len*.615f)+3),left=int(n*cx)-r,top=int(n*cy)-r;
 stride=r*4;fill_n(z.data(),stride*stride,-10000.f);
 float cp=cosf(pitch),sp=sinf(pitch),ca=cosf(yaw),sa=sinf(yaw);
 const V back={2,32,63},gray={9,69,106},pearl={105,165,184};
 auto shape=[&](float a,float y,float h,V c){
    // Lateral view, seen from just below the swimming animal.
    float q=sat((a-.34f)/.66f);
    float swing=beat-q*1.93f;
    float bend=(whale?.098f:.132f);
    float slope=bend*(2*q*sinf(swing)-1.93f*q*q*cosf(swing))/.66f;
    float x=.492f-.919f*a+y*slope+.026f*q*q*q*sq(sinf(swing));
    y+=bend*q*q*sinf(swing)+.009f*(a-.6f)*sinf(beat+1.f);
    float bank=roll+.242f*smooth((a-.72f)*4.3f);
    float sr=sinf(bank),cr=cosf(bank);
    float b=cr*y+sr*h,w=cr*h-sr*y;
    float X=ca*x-sa*w;
    return Point{{2*(n*(cx+dir*len*(X*cp-b*sp))-left)-.5f,
                   2*(n*(cy+len*(X*sp+b*cp))-top)-.5f,
                   ca*w+sa*x},c};
 };
 // Radius and centreline of successive sections of the head, chest, tail stock.
 struct Section { float a,r,y; };
 static constexpr Section hump[]={{0,0,-.013},{.015,.022,-.01},{.055,.041,-.005},{.12,.062,-.002},{.2,.079,.001},{.31,.089,.002},{.42,.09,.003},{.53,.081,.002},{.67,.062,-.002},{.78,.043,.001},{.89,.027,.008},{.97,.018,.01},{1,.012,.008}};
 static constexpr Section nose[]={{0,0,.014},{.013,.011,.014},{.069,.014,.013},{.104,.022,.01},{.118,.038,-.001},{.153,.057,-.009},{.23,.074,-.005},{.36,.084,0},{.47,.081,.001},{.57,.069,.004},{.7,.052,.007},{.84,.032,.011},{.958,.014,.01},{1,.01,.01}};
 auto profile=[&](float u){
    const Section *k=whale?hump:nose;
    while(u>k[1].a)++k;
    float v=(u-k[0].a)/(k[1].a-k[0].a);
    return Section{u,k[0].r+(k[1].r-k[0].r)*v,k[0].y+(k[1].y-k[0].y)*v};
 };
 net(88,40,[&](float a,float v){
    auto s=profile(a);
    float y=sinf(v*tau),w=cosf(v*tau);
    float stripe=whale?.41f-.29f*smooth((.31f-a)*4):.46f+.22f*sinf(9*a);
    float light=sat(.56f-.52f*y+.09f*w);
    V c=lerp(back,gray,.6f*light);
    float side=whale?.18f:.39f;
    c=lerp(c,V{74,129,161},side*expf(-sq((y-.095f)*2.65f)));
    float throat=smooth(7*(y-stripe)+.44f)*smooth((.76f-a)*5);
    float grain=rnd(int(a*150)+int(v*153)*243);
    float pleat=whale?cosf(v*tau*19+3*a)*smooth((.49f-a)*6):0;
    c=lerp(c,pearl,throat*(whale?.65f+.08f*pleat+.19f*grain:.73f));
    c=c+V{32,66,79}*(sq(sat(-y))*(.44f+.35f*grain));
    float jaw=whale?.036f+.013f*cosf(13*a):.017f-.008f*smooth((a-.08f)*14);
    float yy=s.y+s.r*y;
    if(whale)jaw-=.041f;
    float line=sat(1-fabsf(jaw-yy)*126)*smooth(((whale?.267f:.16f)-a)*24);
    c=lerp(c,back,line);
    if(whale&&a<.203f&&y<-.22f) yy-=.0034f*grain;
    return shape(a,yy,s.r*w*(whale?.87f:.83f),c);
 });
 for(float sign:{-1.f,1.f}){
    // Two fluke lobes with a notch, swept leading edges and a flexible trailing lip.
    net(16,26,[&](float u,float v){
        float span=whale?.165f:.124f;
        float chord=(whale?.112f:.088f)*powf(1-v,.65f)*(.66f+.56f*smooth(v*5));
        float a=.938f+.112f*v*v+u*chord;
        float y=.008f-.013f*v+.014f*v*v+(a-.987f)*(.59f*sinf(beat-1.42f)+.21f*cosf(beat))+.011f*u*v;
        return shape(a,y,sign*v*span,lerp(back,gray,.21f+.46f*u+.27f*v));
    });
    // Paired pectorals, with the long scalloped leading edge of a humpback.
    net(15,35,[&](float u,float v){
        float reach=whale?.25f:.129f;
        float a=(whale?.274f:.267f)+reach*(.42f*v+.36f*v*v);
        float chord=(whale?.09f:.086f)*powf(1-v,.57f)*(.92f+.22f*sinf(4*v));
        if(whale)a+=.004f*sinf(56*v)*(1-v);
        float drop=(whale?.198f:.118f)+.026f*sinf(beat*.65f+sign);
        float y=.014f+v*(drop+.041f*cosf(3*v))+.018f*u;
        float h=sign*((whale?.058f:.045f)+v*reach*.68f);
        V c=lerp(back,gray,.13f+.45f*v+.2f*u);
        if(whale)c=lerp(c,pearl,.18f+.53f*smooth(1.1f-u*1.55f)+.14f*sin(16*v));
        return shape(a+chord*u,y,h,c);
    });
    net(10,4,[&](float u,float v){
        float a=whale?.237f:.172f;auto s=profile(a);
        float size=whale?.0056f:.008f;
        return shape(a+size*v*cosf(tau*u),.005f+v*size*sinf(tau*u),sign*(s.r*.89f),back);
    });
 }
 // Swept dorsal fin.
 net(14,24,[&](float u,float v){
    float a=(whale?.6f:.414f)+(whale?.128f:.162f)*powf(v,.76f);
    a+=u*(whale?.142f:.178f)*powf(1-v,.81f)*(1-.39f*sinf(3.14f*v));
    return shape(a,-.035f-(whale?.064f:.128f)*v-.008f*sinf(u*3.14f),.002f*sinf(u*3.14f),lerp(back,gray,.16f+.53f*v));
 });
 // Distant blue scatter: retain the moving shafts of sunlight in front of the
 // animal. Fade under the curved rails and behind the coral at either end.
 for(int j=0;j<2*r;j++)for(int i=0;i<2*r;i++){
    int x=left+i,y=top+j;
    if(x<0||x>=n||y<0||y>=n)continue;
    int o=2*(j*stride+i);
    V sum{};int count=0;
    for(int k:{0,1,stride,stride+1})if(z[o+k]>-9999){sum=sum+buffer[o+k].rgb();count++;}
    if(!count)continue;
    float X=(x+.5f)/n,Y=(y+.5f)/n;
    float mask=smooth(min(X-.098f,.902f-X)*16)*smooth((Y-.156f)*28)*smooth((.51f-Y)*19);
    auto &dst=out[y*n+x];V c=dst.rgb();
    float shaft=.46f+.29f*cosf(41*X+t*.91f)+.25f*cosf(77*X-.7f*t);
    V skin=sum*(1.f/count)+V{0,14,18}*shaft;
    dst.set(lerp(c,skin,mask*opacity*.25f*count));
 }
}
inline void World::passage(){
 schoolLift=0;
 // Cue times in the finished Ocean mix, after trimming its loop point.
 float s=fmodf(oceanTime<0?t:oceanTime,150.f);
 struct Crossing { float center,span,dir,y,size; };
 constexpr Crossing songs[]={{9.05,16,1,.281,.37},{53.2,9,-1,.307,.236},{85.8,16,-1,.298,.36},{128.2,9,1,.268,.24}};
 for(auto a:songs){
    float q=(s-a.center)/a.span;
    if(fabsf(q)>.5f)continue;
    float dist=cosf(q*4.86f);
    schoolLift=smooth((.5f-fabsf(q))*6)*.036f;
    float x=.5f+a.dir*q*1.07f;
    float y=a.y+.071f*(1-dist)-.035f*q;
    float beat=1.36f*s+.33f*sinf(.96f*s);
    float power=(a.span>10?.656f:.43f)*smooth((.5f-fabsf(q))*7);
    cetacean(true,x,y,a.size*(.87f+.13f*dist),a.dir,.242f*sinf(4.86f*q)-.048f,
             .34f+.108f*sinf(beat*.54f),beat,power,.36f*cosf(4.9f*q+1));
 }
 constexpr Crossing whistles[]={{21.39,7.9,-1,.341,.174},{67.22,8.5,1,.296,.166},{113.45,8.3,-1,.284,.174},{141.74,8.1,1,.36,.158}};
 for(auto a:whistles){
    for(int i:{1,2,0}){
       float q=(s-a.center+(i==0?.86f:i==1?-.04f:-.94f))/a.span;
       if(fabsf(q)>.5f)continue;
       float w=q*10.4f+i*1.84f+a.dir*.8f;
       float y=a.y+(i==0?0:i==1?-.054f:.046f)+.023f*sinf(w);
       float beat=s*(4.59f+i*.21f)+.53f*sinf(s*2.7f+i)+2*i;
       float size=a.size*(i==0?1:i==1?.84f:.76f);
       float x=.5f+a.dir*(q*.978f+.005f*sinf(beat));
       cetacean(false,x,y,size*(.96f+.06f*cosf(w*.6f)),a.dir,.231f*cosf(w)+.04f*sinf(beat),
                .28f+.14f*cosf(w),beat,(i==0?.754f:.603f)*smooth((.5f-fabsf(q))*8),.29f*sinf(w*.66f));
    }
 }
}
}

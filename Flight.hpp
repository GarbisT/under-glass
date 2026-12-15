#pragma once
namespace glass {
// Two macaws fly through the sunlit gap, between the far trees and the near
// branches. Each flight alternates short power strokes with a banked glide.
inline void World::bird(int k){
 const float period=11.4f;
 const int pass=int(t/period);
 const float dt=fmodf(t,period)-.18f-k*.64f;
 float f=dt/(4.86f+.24f*k+.35f*sinf(pass*2.7f));
 if(f<0||f>1)return;
 float sign=pass%2?-1:1;
 float x=.602f+sign*.526f*(f-.5f);
 float phase=pass*1.89f;
 float y=.364f-.092f*f+.046f*k+.031f*cosf(f*5.48f+phase+.64f*k)
       +.012f*sinf(9*f+phase*.6f)+.024f*sinf(phase);
 float flapTime=dt*(k?24.8f:22.3f)+k*1.94f+.65f*sinf(dt*3.4f);
 float glide=smooth((sinf(dt*2.84f+phase+1.26f*k)-.23f)*2.1f);
 float power=1-.96f*glide;
 float roll=.37f+.24f*sinf(f*7+phase+.43f*k);
 float yaw=.51f+.23f*cosf(f*6+phase*.36f);
 float pitch=-.115f-.19f*sinf(f*5.48f+phase+.64f*k)+.1f*cosf(9*f+phase*.6f);
 float len=(k?.065f:.077f)*(.85f+.18f*sinf(f*3.14f+phase));
 y+=.0031f*power*sinf(flapTime-.85f);
 float alpha=smooth(f*6.8f)*smooth((1-f)*7.4f)*(.91f-.07f*k);
 const int r=int(n*len*.99f)+2,left=int(n*x)-r,top=int(n*y)-r;
 stride=r*4;fill_n(z.data(),stride*stride,-10000.f);
 const float cy=cosf(yaw),sy=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);
 const float ca=cosf(roll),sa=sinf(roll);
 const V blue={18,67,103},navy={14,32,49},scarlet={192,46,22},gold={233,162,28};
 const V body=k?gold:scarlet, back=k?V{16,99,124}:V{149,39,24};
 float mist=.115f+.096f*k+.092f*plants.sun(x,y);
 auto model=[&](float a,float b,float c,V color){
  float up=b*ca-c*sa,side=b*sa+c*ca;
  float along=a*cp-up*sp,vertical=a*sp+up*cp;
  V p={2*(n*(x+sign*len*(along*cy-side*sy))-left)-.5f,
       2*(n*(y+len*vertical)-top)-.5f,along*sy+side*cy};
  return Point{p,lerp(color,V{176,181,160},mist)};
 };
 // Body, head, pale cheek and a curved dark-tipped bill.
 auto oval=[&](float a,float b,float c,float l,float h,float w,V upper,V lower){
  net(12,10,[&](float u,float v){
   float m=cosf(3.14159f*u),r=sinf(3.14159f*u),y=sinf(v*tau)*r;
   return model(a+m*l,b+h*y,c+w*r*cosf(v*tau),lerp(upper,lower,sat(.5f+2*y))*(.92f-.32f*y));
  });
 };
 oval(.03f,0,0,.225f,.086f,.083f,back,body);
 oval(.202f,-.044f,0,.095f,.079f,.074f,back,body);
 oval(.23f,-.049f,.052f,.05f,.046f,.023f,{229,211,172},{176,149,118});
 oval(.239f,-.059f,.075f,.013f,.013f,.009f,navy,navy);
 net(8,8,[&](float u,float v){
  float radius=.046f*sqrtf(1-u);
  return model(.268f+.089f*sinf(2*u),-.053f+.061f*u*u+radius*sinf(v*tau),radius*cosf(v*tau),u>.53f?navy:V{212,177,122});
 });
 for(int side:{-1,1}){
  // Graduated tail feathers flex slightly behind the body.
  net(10,6,[&](float u,float v){
   float end=.534f-.15f*v;
   return model(-.089f-u*end,.012f+.03f*v+u*(.058f+.04f*sinf(dt*2.72f)+.021f*power*sinf(flapTime-1.6f)),
    side*v*(.05f+.019f*u),lerp(back,blue,smooth((u-.35f)*2)));
  });
  // Shoulder, wrist and primary feathers have separate phases. Flexing the
  // wrist on recovery narrows the wing and opens the tips on the downstroke.
  net(32,14,[&](float u,float v){
   float arm=.19f+.97f*power*sinf(flapTime);
   float hand=.12f+1.12f*power*sinf(flapTime-.72f)-.48f*power*sat(cosf(flapTime));
   float inner=min(.46f,u)*.61f,outer=max(0.f,u-.46f)*.65f;
   float tips=smooth((u-.67f)*3.2f)*.019f*cosf(v*37);
   float span=inner*cosf(arm)+(outer+tips)*cosf(hand);
   float lift=inner*sinf(arm)+(outer+tips)*sinf(hand);
   float chord=(.214f+.068f*sinf(3.14f*u))*sqrtf(sat((1-u)*2));
   float sweep=.066f+.041f*sinf(4*u)-.212f*u*u;
   V color=lerp(back,k?blue:gold,smooth((u-.29f+.12f*v)*11));
   color=lerp(color,navy,smooth((u-.58f+.14f*v)*9));
   color=lerp(color,blue,.56f*smooth((u-.66f)*5));
   return model(sweep+chord*(.5f-v),-.028f-lift+.033f*v*v,side*span,
                color*(.85f+.18f*cosf(arm)+.085f*cosf(v*42)));
  });
 }
 resolve(left,top,r,alpha);
}
}

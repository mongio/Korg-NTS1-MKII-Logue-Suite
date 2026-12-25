#pragma once
// PA934. 48 kHz mono. The relative LFO depths and filter tuning are estimates.
struct Ensemble{
 float line[256],delay[3],delta[3];unsigned head,time;
 struct LP2{
  float s1,s2;
  float run(float x,float b,float c,float d){
   float bx=b*x,y=bx+s1;s1=s2+2*bx+c*y;s2=bx-d*y;return y;
  }
 } r1,r2;
 float ic1,ic2;
 static float wave(float p){
  if(p>=1)p-=1;
  float u=p<.5f?p:.5f-p,y=16*u*(.5f-(u<0?-u:u));
  return y*(.775f+.225f*(y<0?-y:y));
 }
 void modulate(bool init){
  float slow=float(time)*.0000125f,fast=float(time%8000)*.000125f;
  for(unsigned j=0;j<3;j++){
   float p=float(j)*(1.f/3),m=.75f*wave(slow+p)+.25f*wave(fast+p);
   float target=12288.f/(62.f+m*(12.5f+.5f*m)); // 256 clock periods
   if(init)delay[j]=target;
   delta[j]=(target-delay[j])*.0625f;
  }
  time+=16;if(time>=80000)time=0;
 }
 void reset(){
  for(float &v:line)v=0;
  r1.s1=r1.s2=r2.s1=r2.s2=ic1=ic2=0;head=time=0;modulate(true);
 }
 float read(int j){
  float t=delay[j];delay[j]+=delta[j];
  unsigned n=unsigned(t),i=head-n;float f=t-float(n);
  float a=line[(i+1)&255],b=line[i&255],c=line[(i-1)&255],d=line[(i-2)&255];
  float h=c-b,u=.5f*(c-a),v=.5f*(d-b);
  return b+f*(u+f*((3*h-2*u-v)+f*(u+v-2*h)));
 }
 float tick(float x,float brit){
  if(!(head&15))modulate(false);
  line[head]=x;float y=(read(0)+read(1)+read(2))*(1.f/3);
  head=(head+1)&255;
  // Matched reconstruction filters commute with summation. LP24 at 8 kHz.
  y=r1.run(y,.138880931f,.555523722f,.111047445f);
  y=r2.run(y,.187770355f,.751081421f,.502162842f);
  float g=.198912367f,k=2.08333333f-1.69871795f*brit;
  float bp=(ic1+g*(y-ic2))/(1+g*(g+k)),lp=ic2+g*bp;
  ic1=2*bp-ic1;ic2=2*lp-ic2;return lp;
 }
};

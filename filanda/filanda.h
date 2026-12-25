#pragma once
#include <stdint.h>
#include "ensemble.h"
struct Filanda{
 int p[5],bend;
 struct Key{uint32_t age,phase,inc;int note,bus;bool held;float level,dt,inv,top,prev;} voice[6];
 uint32_t age,counter[12];
 Ensemble ens;
 float attack,swell,tails[3],lp[3],gain8,gain4,bright,volume;
 static float clamp(float x){return x<0?0:x>1?1:x;}
 float reg8()const{return p[0]<341?1.f:p[0]<683?.72f:0.f;}
 float reg4()const{return p[0]<341?0.f:p[0]<683?.54f:1.f;}
 void panic(){
  for(auto &k:voice){k.held=false;k.level=k.prev=0;k.note=-1;k.age=0;}
  for(int j=0;j<3;j++)lp[j]=tails[j]=0;
  attack=swell=0;age=0;ens.reset();
 }
 void reset(){
  panic();bend=8192;
  for(unsigned i=0;i<12;i++)counter[i]=i*0x9e3779b9u;
  gain8=reg8();gain4=reg4();bright=p[1]/1023.f;volume=p[4]*.01f;
 }
 void key(int n,int velocity){
  if(n<0||n>127||velocity<0||velocity>127)return;
  bool any=false;Key *same=nullptr,*q=voice;
  for(auto &k:voice){
   any|=k.held;if(k.note==n)same=&k;
   if((!k.held&&(q->held||k.level<q->level))||
      (k.held&&q->held&&age-k.age>age-q->age))q=&k;
  }
  if(!velocity){if(same)same->held=false;return;}
  if(!any)attack=p[2]?0.f:1.f;
  if(same)q=same;
  else{
   if(q->level>0)tails[q->bus]+=q->prev;
   q->level=q->prev=0;
  }
  q->held=true;q->age=++age;q->note=n;q->bus=n<55?0:n<74?1:2;
 }
 static float saw(float t,float dt,float inv){
  float y=2*t-1;
  if(t<dt){float z=1-t*inv;return y+z*z;}
  if(t>1-dt){float z=1+(t-1)*inv;return y-z*z;}
  return y;
 }
 void render(float *out,unsigned frames){
  // Free-running chromatic counters at MIDI 0..11. Left shifts select octave taps.
  static const float hz[12]={8.175799f,8.661957f,9.177024f,9.722718f,10.300861f,10.913382f,
   11.562326f,12.249857f,12.978272f,13.75f,14.567618f,15.433853f};
  float x=(bend-8192)*.000014102115f;
  float scale=89478.48533f*(1+x*(1+x*(.5f+x*(.16666667f+x*.04166667f))));
  uint32_t step[12];
  for(int i=0;i<12;i++)step[i]=uint32_t(hz[i]*scale+.5f);
  bool held=false;
  for(auto &k:voice)if(k.held||k.level>0){
   held|=k.held;int pc=k.note%12,o=k.note/12;
   k.phase=counter[pc]<<o;k.inc=step[pc]<<o;
   k.dt=k.inc*2.32830643654e-10f;k.inv=1/k.dt;
   k.top=clamp((.46f-2*k.dt)*10);
  }
  for(int i=0;i<12;i++)counter[i]+=step[i]*frames;
  const float a=1.f/(48.f+3.36f*p[2]*p[2]), s=p[3]*.01f;
  const float slow=1.f/(3014.f+3.45f*p[3]*p[3]);
  const float knee=.84f*s,g8=reg8(),g4=reg4(),b=p[1]/1023.f,v=p[4]*.01f;
  while(frames--){
   if(held)attack+=a*(1-attack); // hold C56 while individual keys decay
   swell+=.015f*(attack-swell);
   gain8+=.00638f*(g8-gain8);gain4+=.00638f*(g4-gain4);
   bright+=.003f*(b-bright);volume+=.003f*(v-volume);
   float bus[3];
   for(int i=0;i<3;i++){bus[i]=tails[i];tails[i]*=.98f;}
   for(auto &k:voice)if(k.held||k.level>0){
    if(k.held)k.level+=.003059f*(1-k.level);
    else{
     const float high=k.level>knee?k.level-knee:0.f;
     k.level-=high*.0003317f+(k.level-high)*slow;
     if(k.level<.00002f){k.level=k.prev=0;continue;}
    }
    const float t=float(k.phase>>8)*(1.f/16777216.f);
    float t4=t+t;if(t4>=1)t4-=1;
    k.phase+=k.inc;
    k.prev=k.level*(gain8*saw(t,k.dt,k.inv)+gain4*k.top*saw(t4,k.dt*2,k.inv*.5f));
    bus[k.bus]+=k.prev;
   }
   // Estimated passive voicing of S1/S2/S3.
   lp[0]+=.392f*(bus[0]-lp[0]);lp[1]+=.48f*(bus[1]-lp[1]);lp[2]+=.58f*(bus[2]-lp[2]);
   float y=ens.tick((lp[0]+lp[1]+lp[2])*swell,bright)*volume*.155f;
   if(y>.88f)y=.88f+(y-.88f)/(1+9*(y-.88f));
   if(y<-.88f)y=-.88f+(y+.88f)/(1-9*(y+.88f));
   *out++=y;
  }
 }
};

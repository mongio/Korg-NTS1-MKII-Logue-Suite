#include "filanda.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <vector>

// Standalone render, no external FX. All events aligned to 48 kHz samples.
constexpr unsigned sr=48000;
static Filanda synth{};
static std::vector<float> audio;
static void setup(int reg,int brilliance,int attack,int sustain){
    synth.p[0]=reg; synth.p[1]=brilliance;
    synth.p[2]=attack; synth.p[3]=sustain; synth.p[4]=85;
    synth.reset();
}
static void on(std::initializer_list<int> notes){for(int n:notes)synth.key(n,96);}
static void off(std::initializer_list<int> notes){for(int n:notes)synth.key(n,0);}
static void play(unsigned ms,int endBrit=-1){
    const int start=synth.p[1];
    if(endBrit<0)endBrit=start;
    for(unsigned i=0;i<ms;++i){
        synth.p[1]=start+(endBrit-start)*int(i+1)/int(ms);
        float buf[48]; synth.render(buf,48);
        audio.insert(audio.end(),buf,buf+48);
    }
}
static void playRegister(int reg){
    setup(reg,550,20,20);
    on({50,57}); play(500);
    on({64}); play(500);
    off({64}); on({65}); play(500);
    off({65}); on({62}); play(500);
    on({60,65}); play(900);
    off({50,57,60,62,65}); play(1100);
}
static uint32_t seed=1;
static double noise(){seed=1664525u*seed+1013904223u;return seed/4294967296.;}
static void le(FILE *f,unsigned v,int count){while(count--){std::fputc(v&255,f);v>>=8;}}
int main(){
    for(int r:{0,512,1023})playRegister(r);
    // 12 s. Dm9, Bbmaj9, Fmaj9/A, C6/9, Gm9, A7(b9), Dm6/9.
    // Preserve common notes so the master attack is not retriggered.
    setup(512,315,47,50);
    on({50,57,60,64,65}); play(3000,710);
    off({50,64,65}); on({46,53,62}); play(3000,540);
    off({46,62}); on({45,64,67}); play(3000,800);
    off({45,53}); on({48,62}); play(3000,585);
    off({48,57,60,64,67}); on({43,53,58,65,69}); play(3000,705);
    off({43,53,58,62,65,69}); on({45,57,61,64,70}); play(3000,930);
    off({45,61,70}); on({38,53,59,62}); play(3500,350);
    off({38,53,57,59,62,64}); play(2500);
    if(audio.size()!=sr*36)return 2;
    float peak=0;
    for(float x:audio){if(!std::isfinite(x))return 3;peak=std::max(peak,std::abs(x));}
    if(peak<.0001f)return 4;
    FILE *f=std::fopen("Filanda.wav","wb");if(!f)return 5;
    std::fwrite("RIFF",1,4,f);le(f,36+audio.size()*2,4);std::fwrite("WAVEfmt ",1,8,f);
    le(f,16,4);le(f,1,2);le(f,1,2);le(f,sr,4);le(f,2*sr,4);le(f,2,2);le(f,16,2);
    std::fwrite("data",1,4,f);le(f,audio.size()*2,4);
    // Single gain for the whole demo, TPDF dither before quantization.
    for(float x:audio){double a=noise();le(f,(int)std::lround(28500.*x/peak+a-noise()),2);}
    const bool fail=std::ferror(f);
    std::printf("36 s, %zu samples, pre-gain peak %.6f\n",audio.size(),peak);
    return std::fclose(f)||fail;
}

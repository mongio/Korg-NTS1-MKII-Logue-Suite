// FILANDA native DSP checks. Compile: g++ -std=c++11 -O2 qa.cpp -o qa
// Inject events at the synth interface. These tests do not exercise USB, MIDI
// parsing, pedal/channel routing, NTS firmware or real-time scheduling.
#include "filanda.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

using Samples = std::vector<float>;
static bool finiteAudio = true;
static double peak = 0;
static int failures = 0;
static void check(bool result, const char* label) {
    std::printf("%s  %s\n", result ? "PASS" : "FAIL", label);
    if (!result) ++failures;
}
static void init(Filanda& s, int reg=512, int att=20, int sus=40) {
    s.p[0]=reg; s.p[1]=550; s.p[2]=att; s.p[3]=sus; s.p[4]=85;
    s.reset();
}
static Samples audio(Filanda& s, unsigned n, unsigned block=16) {
    Samples buf(n);
    for(unsigned i=0; i<n; i+=block)
        s.render(buf.data()+i, std::min(n-i,block));
    for(float x : buf) {
        finiteAudio &= std::isfinite(x);
        peak = std::max(peak, std::fabs(double(x)));
    }
    return buf;
}
static double rms(const Samples& v) {
    double sum=0;
    for(double x : v) sum+=x*x;
    return std::sqrt(sum/v.size());
}
static double hz(double note) { return 440*std::exp2((note-69)/12); }
// Hann-windowed projection. The ensemble adds sidebands so use a long
// window and compare stable fundamentals rather than individual samples.
static double tone(const Samples& v, double freq) {
    const double cycle = 6.283185307179586;
    double real=0, imag=0;
    for(size_t i=0;i<v.size();++i) {
        const double a=cycle*i*freq/48000;
        const double x=v[i]*(1-std::cos(cycle*i/v.size()));
        real+=x*std::cos(a); imag+=x*std::sin(a);
    }
    return 2*std::hypot(real,imag)/v.size();
}
int main() {
    Filanda s{};
    init(s);
    check(rms(audio(s,2400))<1e-7,"silent on reset");
    for(int r : {0,340,341,512,682,683,1023}) {
        init(s,r);
        s.key(57,100);
        audio(s,24000);
        Samples a=audio(s,80000);
        double lo=tone(a,220), hi=tone(a,440);
        std::printf("rEG %4d   220 Hz %.7f   440 Hz %.7f\n", r,lo,hi);
        if(r<=340) check(lo>.005 && lo>2*hi,"8 foot fundamental");
        else if(r<=682) check(lo>.005 && hi>.35*lo,"combined footages");
        else check(hi>.005 && lo<hi*.01,"4 foot octave only");
    }
    init(s,0,0,0);
    const int chord[]={48,51,53,55,57,59};
    for(int n:chord) s.key(n,100);
    audio(s,24000);
    Samples before=audio(s,80000);
    s.key(55,0);
    audio(s,48000);
    Samples after=audio(s,80000);
    for(int n:chord) {
        double a=tone(before,hz(n)), b=tone(after,hz(n));
        std::printf("key %d   before %.7f   after %.7f\n",n,a,b);
        check(a>.003,"held voice audible");
        if(n==55) check(b<a*.05,"inner voice released by velocity zero");
        else check(b>a*.7,"other voices sustained");
    }
    for(int n:chord) s.key(n,0);
    audio(s,48000);
    check(rms(audio(s,24000))<1e-5,"all gates released, minimum sustain");

    init(s,512,100,40);
    s.key(48,100);
    double onset=rms(audio(s,4800));
    audio(s,192000);
    double steady=rms(audio(s,24000));
    s.key(55,100);
    double legato=rms(audio(s,4800));
    std::printf("slow attack onset %.6f   sustained %.6f   legato %.6f\n",onset,steady,legato);
    check(steady>.0001 && onset<steady*.75 && legato>steady*.25,"no common attack retrigger on legato");
    double tail[2];
    for(int i=0;i<2;++i){
        init(s,512,0,100*i);
        s.key(50,127);audio(s,48000);s.key(50,0);
        audio(s,14400);tail[i]=rms(audio(s,14400));
    }
    std::printf("tail 300-600 ms   SUSt 0 %.7f   SUSt 100 %.7f\n",tail[0],tail[1]);
    check(tail[1]>2*tail[0]+1e-5,"sustain extends release");

    // Each repeated key uses one voice, even if all six are held.
    init(s,0,0,0);
    for(int n:chord) s.key(n,90);
    for(int i=0;i<8;i++) { s.key(55,70+i); audio(s,2400); }
    s.key(55,0);
    audio(s,48000);
    Samples repeated=audio(s,80000);
    bool ok=true;
    for(int n:chord) {
        double ratio=tone(repeated,hz(n))/std::max(1e-9,tone(before,hz(n)));
        ok &= n==55 ? ratio<.05 : ratio>.6;
    }
    check(ok,"repeated key, one release, no displaced neighbours");
    init(s,0,0,0);
    s.key(45,127);
    for(int bend : {8192,0,16383,8192}) {
        s.bend=bend;
        int offset=bend==8192?0:(bend?2:-2);
        audio(s,12000);
        Samples a=audio(s,80000);
        double correct=tone(a,hz(45+offset));
        double adjacent=std::max(tone(a,hz(44+offset)),tone(a,hz(46+offset)));
        std::printf("bend %5d   target %.3f Hz   amplitude %.7f   adjacent %.7f\n",bend,hz(45+offset),correct,adjacent);
        check(correct>.005 && correct>5*adjacent,"pitch bend target and return");
    }
    init(s,512,0,100);s.p[4]=100;s.p[1]=1023;
    for(int n=24;n<96;n+=12) s.key(n,127);
    audio(s,96000);
    uint32_t seed=44;
    for(int i=0;i<12000;++i){
        seed=1664525u*seed+1013904223u;
        int n=(seed>>16)&127;
        if(i%5==0) s.key(n,127);
        if(i%7==0) s.key(n,0);
        if(i%59==0) s.p[0]=(seed>>6)&1023;
        if(i%97==0) s.p[1]=(seed>>4)&1023;
        if(i%31==0) s.bend=(seed>>2)&16383;
        audio(s,1+unsigned(seed%93),37);
    }
    s.panic();
    check(rms(audio(s,48000))<1e-6,"panic clears voices and tails immediately");
    check(finiteAudio,"finite output including irregular blocks");
    std::printf("absolute peak %.7f\n",peak);
    check(peak<=1.00001,"peak within full scale");
    std::printf("%d failure(s)\n",failures);
    return failures?1:0;
}

// Compile with the actual OSC wrapper and SDK. See QA.md.
#define main native_qa_main
#include "qa.cpp"
#undef main
#include "unit.cc"

int main(){
    unit_runtime_desc_t d{};
    d.target=unit_header.target; d.api=unit_header.api;
    d.frames_per_buffer=16; d.input_channels=2; d.output_channels=1;
    d.samplerate=44100;
    check(unit_init(nullptr)!=0 && unit_init(&d)!=0,"invalid descriptors rejected");
    d.samplerate=48000;
    check(unit_init(&d)==0,"48 kHz mono OSC init");
    unit_note_on(128,127); unit_note_on(255,1); unit_note_on(64,128);
    unit_note_off(255); unit_pitch_bend(65535); unit_set_param_value(255,1234);
    check(synth.bend==8192 && unit_get_param_value(255)==0 &&
          rms(audio(synth,24000))<1e-8,"out-of-range events ignored");
    bool bounded=true;
    for(int i=0;i<5;++i){
        unit_set_param_value(i,INT32_MIN);
        bounded &= unit_get_param_value(i)==0;
        unit_set_param_value(i,INT32_MAX);
        bounded &= unit_get_param_value(i)==(i<2?1023:100);
    }
    check(bounded,"extreme parameter writes clamped");
    init(synth,0,0,0);
    unit_note_off(63); unit_note_on(60,1); audio(synth,12000);
    unit_note_on(60,0); Samples a=audio(synth,48000);
    init(synth,0,0,0);
    unit_note_on(60,127); audio(synth,12000);
    unit_note_off(60); Samples b=audio(synth,48000);
    check(a==b && rms(a)>.0001,"zero-velocity Note On equals Note Off, uniform dynamics");
    init(synth,0,0,0);
    for(int n : {48,51,53,55,57,59})unit_note_on(n,127);
    audio(synth,24000); unit_note_on(62,127);
    unit_note_off(48); unit_note_off(48); unit_note_off(99);
    audio(synth,48000);
    Samples stolen=audio(synth,80000);
    bool replacement=tone(stolen,hz(48))<.002;
    for(int n:{51,53,55,57,59,62}) replacement &= tone(stolen,hz(n))>.003;
    check(replacement,"seventh note steals oldest, late or stray releases do not silence neighbours");
    for(int n:{59,55,57,51,62,53,48}) unit_note_off(n);
    audio(synth,48000);
    check(rms(audio(synth,48000))<1e-6,"out-of-order releases reach silence");
    init(synth,0,0,100);
    for(int n:{48,51,53,55,57,59}) unit_note_on(n,127);
    audio(synth,24000);unit_note_off(57);audio(synth,512);unit_note_on(62,1);
    audio(synth,32000);
    Samples reused=audio(synth,80000);
    check(tone(reused,hz(48))>.003 && tone(reused,hz(57))<.002 && tone(reused,hz(62))>.003,
          "tail reused before stealing held key");
    // All values below are within the MIDI domain. Change every control on
    // every block, with note events before and after the buffer boundary.
    float buf[67]={}, last=0;
    double jump=0;
    for(unsigned i=0;i<32768;++i){
        int n=(i*17u)%128u;
        unsigned frames=i%65u;
        for(int p=0;p<5;++p) unit_set_param_value(p,((i>>(p%3))&1)?(p<2?1023:100):0);
        unit_pitch_bend((i&1)?0:16383);
        unit_note_on(n,(i&1)?1:127);
        if(i%3==0)unit_note_off((n+17)%128);
        buf[0]=buf[frames+1]=123.45f;
        unit_render(nullptr,buf+1,frames);
        bounded &= buf[0]==123.45f && buf[frames+1]==123.45f;
        for(unsigned j=1;j<=frames;++j){
            finiteAudio &= std::isfinite(buf[j]);
            peak=std::max(peak,std::fabs(double(buf[j])));
            jump=std::max(jump,std::fabs(double(buf[j])-last));
            last=buf[j];
        }
    }
    std::printf("extreme automation peak %.7f  largest sample step %.7f\n",peak,jump);
    check(bounded && finiteAudio && peak<=1.00001,"extreme modulation, 0..64 frames, guard samples intact");
    unit_all_note_off();
    check(rms(audio(synth,24000))<1e-7,"panic silences extreme automation");
    init(synth,0,0,0); unit_note_on(57,127); audio(synth,8000);
    unit_suspend(); unit_resume();
    check(rms(audio(synth,24000))<1e-7,"suspend and resume clear old notes");
    unit_note_on(57,127);
    check(rms(audio(synth,24000))>.002,"playing resumes after reset");
    unit_teardown();
    std::printf("%d failure(s)\n",failures);
    return failures?1:0;
}

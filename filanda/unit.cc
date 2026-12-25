#include "unit_osc.h"
#undef fast
#include "filanda.h"

static Filanda synth;
__unit_callback int8_t unit_init(const unit_runtime_desc_t *d){
 if(!d)return k_unit_err_undef;
 if(d->target!=unit_header.target)return k_unit_err_target;
 if(!UNIT_API_IS_COMPAT(d->api))return k_unit_err_api_version;
 if(d->samplerate!=48000)return k_unit_err_samplerate;
 if(d->input_channels!=2||d->output_channels!=1)return k_unit_err_geometry;
 for(int i=0;i<5;i++)synth.p[i]=unit_header.params[i].init;
 synth.reset();return k_unit_err_none;
}
__unit_callback void unit_reset(){synth.reset();}
__unit_callback void unit_resume(){synth.reset();}
__unit_callback void unit_suspend(){synth.reset();}
__unit_callback void unit_teardown(){synth.panic();}
__unit_callback void unit_render(const float*,float *o,uint32_t n){synth.render(o,n);}
__unit_callback void unit_set_param_value(uint8_t i,int32_t x){
 if(i<5){int m=i<2?1023:100;synth.p[i]=x<0?0:x>m?m:x;}
}
__unit_callback int32_t unit_get_param_value(uint8_t i){return i<5?synth.p[i]:0;}
__unit_callback const char *unit_get_param_str_value(uint8_t i,int32_t x){
 return i==0?(x<341?"8":x<683?"8-4":"4"):nullptr;
}
__unit_callback void unit_note_on(uint8_t n,uint8_t v){
 if(n<128 && v<128)synth.key(n,v); // zero velocity releases the key
}
__unit_callback void unit_note_off(uint8_t n){if(n<128)synth.key(n,0);}
__unit_callback void unit_all_note_off(){synth.panic();}
__unit_callback void unit_pitch_bend(uint16_t b){if(b<16384)synth.bend=b;}
__unit_callback void unit_channel_pressure(uint8_t){}
__unit_callback void unit_aftertouch(uint8_t,uint8_t){}
__unit_callback void unit_set_tempo(uint32_t){}
__unit_callback void unit_tempo_4ppqn_tick(uint32_t){}

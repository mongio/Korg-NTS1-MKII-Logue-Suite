#include "unit_osc.h"
#define P(n,m,d,t) {0,m,0,d,k_unit_param_type_##t,0,0,0,{n}}
const __unit_header unit_header_t unit_header={
 .header_size=sizeof(unit_header_t),
 .target=UNIT_TARGET_PLATFORM|k_unit_module_osc, .api=UNIT_API_VERSION,
 .dev_id=0x4D545854U,.unit_id=0x46494C41U,.version=0x00000100U,
 .name="FILANDA",.num_params=5,
 .params={P("rEG",1023,512,strings),P("brit",1023,550,none),
 P("AttA",100,20,none),P("SUSt",100,40,none),P("VoL",100,85,none)}
};

#include "edge-task/edge-task.h"
#include "systime/systime.h"
typedef enum {IDLE,DISCHARGE,RISE,FALL} edge_state_t;
static edge_state_t state;
static platform_line_mode_t mode;
static edge_task_callback_t callback;
static uint64_t started;
static uint32_t rise,fall;
static void enter(edge_state_t s,bool high){platform_line_set(mode,high);started=systime_us();state=s;}
static void finish(bool ok){state=IDLE;callback(mode,ok,rise,fall);}
bool edge_task_start(platform_line_mode_t m,edge_task_callback_t cb){if(state!=IDLE)return false;mode=m;callback=cb;rise=fall=0;enter(DISCHARGE,false);return true;}
void edge_task_handle(void){if(state==IDLE)return;uint64_t elapsed=systime_us()-started;if(elapsed>2000000){finish(false);return;}float v=platform_voltage_read();switch(state){case DISCHARGE:if(elapsed>=50000&&v<0.1f)enter(RISE,true);break;case RISE:if(v>=2.0f){rise=(uint32_t)elapsed;enter(FALL,false);}break;case FALL:if(v<=1.3f){fall=(uint32_t)elapsed;finish(true);}break;default:break;}}

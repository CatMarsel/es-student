#include "pi-task/pi-task.h"
#include "systime/systime.h"
// 585 cycles at 125 MHz = 4.68 us per term; 100 terms take about 468 us.
#define PI_TERMS_PER_CALL 100
static pi_state_t state;
static uint32_t pi_k,pi_terms;
static double sum,sign;
static uint64_t started,elapsed;
void pi_task_init(void){state=PI_NOT_STARTED;}
bool pi_task_start(uint32_t terms){if(state==PI_RUNNING||!terms)return false;pi_k=0;pi_terms=terms;sum=0;sign=1;started=systime_ms();state=PI_RUNNING;return true;}
void pi_task_handle(void){
    if(state!=PI_RUNNING)return;
    uint32_t end=pi_k+PI_TERMS_PER_CALL;
    if(end<pi_k||end>pi_terms)end=pi_terms;
    while(pi_k<end){sum+=sign/(2.0*pi_k+1.0);sign=-sign;pi_k++;}
    if(pi_k==pi_terms){elapsed=systime_ms()-started;state=PI_READY;}
}
pi_state_t pi_task_get_state(void){return state;}
bool pi_task_get_result(double *value,uint64_t *elapsed_ms){if(state!=PI_READY)return false;*value=4*sum;*elapsed_ms=elapsed;return true;}

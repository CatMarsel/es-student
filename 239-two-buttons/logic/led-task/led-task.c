#include "led-task/led-task.h"
#include "platform/platform.h"
#include "systime/systime.h"
static led_state_t led_state;
static bool level;
static uint32_t period_ms=1000;
static uint64_t last_us;
static void set_level(bool on){level=on;platform_led_set(on);}
void led_task_init(void){period_ms=1000;led_task_set_state(LED_STATE_BLINK);}
void led_task_set_state(led_state_t state){
    led_state=state;
    switch(state){
    case LED_STATE_OFF:set_level(false);break;
    case LED_STATE_ON:set_level(true);break;
    case LED_STATE_BLINK:set_level(true);last_us=systime_us();break;
    }
}
void led_task_handle(void){
    switch(led_state){
    case LED_STATE_OFF:case LED_STATE_ON:break;
    case LED_STATE_BLINK:if(systime_period_elapsed(&last_us,(uint64_t)period_ms*500))set_level(!level);break;
    }
}
led_state_t led_task_get_state(void){return led_state;}
bool led_task_set_period_ms(uint32_t period){if(!period)return false;period_ms=period;last_us=systime_us();return true;}
uint32_t led_task_get_period_ms(void){return period_ms;}
void led_task_next_state(void){led_task_set_state((led_state_t)((led_state+1)%3));}

void led_task_next_period(void){uint32_t p=led_task_get_period_ms();led_task_set_period_ms(p==250?500:p==500?1000:250);}

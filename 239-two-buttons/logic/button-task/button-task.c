#include "button-task/button-task.h"
#include "systime/systime.h"
#include <stddef.h>
#define DEBOUNCE_MS 20
typedef enum {RELEASED,PRESS_WAIT,PRESSED,RELEASE_WAIT} button_state_t;
typedef struct {button_state_t state;uint64_t changed_ms;uint32_t presses;button_task_callback_t callback;} button_t;
static button_t buttons[PLATFORM_BUTTON_COUNT];
void button_task_init(platform_button_t button,button_task_callback_t on_press){buttons[button]=(button_t){.state=RELEASED,.callback=on_press};}
void button_task_handle(void){
    uint64_t now=systime_ms();
    for(unsigned i=0;i<PLATFORM_BUTTON_COUNT;i++){
        button_t *b=&buttons[i];bool pressed=platform_button_read((platform_button_t)i);
        switch(b->state){
        case RELEASED:if(pressed){b->changed_ms=now;b->state=PRESS_WAIT;}break;
        case PRESS_WAIT:if(!pressed)b->state=RELEASED;else if(now-b->changed_ms>=DEBOUNCE_MS){b->state=PRESSED;b->presses++;if(b->callback!=NULL)b->callback();}break;
        case PRESSED:if(!pressed){b->changed_ms=now;b->state=RELEASE_WAIT;}break;
        case RELEASE_WAIT:if(pressed)b->state=PRESSED;else if(now-b->changed_ms>=DEBOUNCE_MS)b->state=RELEASED;break;
        }
    }
}
bool button_task_is_pressed(platform_button_t button){return buttons[button].state==PRESSED||buttons[button].state==RELEASE_WAIT;}
uint32_t button_task_get_press_count(platform_button_t button){return buttons[button].presses;}

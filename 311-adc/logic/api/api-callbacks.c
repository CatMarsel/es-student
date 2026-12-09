#include "api/api-commands.h"
#include "firmware.h"
#include "device/device.h"
#include "systime/systime.h"
#include "profiling/profiling.h"
#include "led-task/led-task.h"
#include "button-task/button-task.h"
#include "pi-task/pi-task.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
static bool parse_u32(const char *s,uint32_t *value){
    if(!s||!*s)return false;
    for(const char *p=s;*p;p++)if(*p<'0'||*p>'9')return false;
    errno=0;char *end;unsigned long n=strtoul(s,&end,10);
    if(errno==ERANGE||*end||n>UINT32_MAX)return false;
    *value=(uint32_t)n;return true;
}
static void cmd_info(const command_t *c){
    (void)c;device_info_t info;device_get_info(&info);
    printf("name: %s\nversion: %s\nproject: %s\nrepo: %s\n",FIRMWARE_NAME,FIRMWARE_VERSION,FIRMWARE_PROJECT,FIRMWARE_REPO);
    printf("board: %s\nserial: %s\nchip: manufacturer 0x%03x, part 0x%04x, revision %u\npico-sdk: %s\n",info.board,info.serial,(unsigned)info.manufacturer,(unsigned)info.part,(unsigned)info.revision,info.sdk_version);
}
static void cmd_uptime(const command_t *c){(void)c;printf("uptime: %llu ms\n",(unsigned long long)systime_ms());}
static void led_reply(void){const char *names[]={"off","on","blink"};printf("led: %s, period %u ms\n",names[led_task_get_state()],(unsigned)led_task_get_period_ms());}
static void cmd_led_enable(const command_t *c){(void)c;led_task_set_state(LED_STATE_ON);led_reply();}
static void cmd_led_disable(const command_t *c){(void)c;led_task_set_state(LED_STATE_OFF);led_reply();}
static void cmd_led_blink(const command_t *c){(void)c;led_task_set_state(LED_STATE_BLINK);led_reply();}
static void cmd_led_period(const command_t *c){uint32_t n;if(c->argc!=1||!parse_u32(c->argv[0],&n)){printf("error: usage led_period <period_ms>\n");return;}if(!led_task_set_period_ms(n)){printf("error: period_ms must be greater than 0\n");return;}led_reply();}
static void cmd_button(const command_t *c){(void)c;printf("button: %s, presses %u\n",button_task_is_pressed()?"pressed":"released",(unsigned)button_task_get_press_count());}
static void cmd_pi_start(const command_t *c){uint32_t n=1000000;if(c->argc>1||(c->argc==1&&!parse_u32(c->argv[0],&n))){printf("error: usage pi_start [<terms>]\n");return;}if(!n){printf("error: terms must be greater than 0\n");return;}if(!pi_task_start(n)){printf("error: pi is busy\n");return;}printf("pi: started, %u terms\n",(unsigned)n);}
static void cmd_pi(const command_t *c){(void)c;double value;uint64_t elapsed;if(pi_task_get_result(&value,&elapsed))printf("pi: %.9f in %llu ms\n",value,(unsigned long long)elapsed);else printf("pi: %s\n",pi_task_get_state()==PI_RUNNING?"running":"not started");}
static void cmd_profiling(const command_t *c){(void)c;
#if PROFILING_ENABLED
    for(uint32_t i=0;i<PROFILING_STOPWATCH_COUNT;i++){profiling_result_t r;if(profiling_get(i,&r))printf("%-10s count %llu    mean %.2f us  max %u us\n",r.name,(unsigned long long)r.count,r.mean_us,(unsigned)r.max_us);}
#else
    printf("profiling is disabled in this build\n");
#endif
}
static void cmd_profiling_reset(const command_t *c){(void)c;profiling_reset();printf("profiling reset\n");}
#include "platform/platform.h"
#define TELEMETRY_DEFAULT_PERIOD_MS 100
void api_print_telemetry(const telemetry_record_t *r){printf("tm: %llu %.3f %.1f\n",(unsigned long long)r->time_us,r->voltage_v,r->temp_c);}
static void cmd_get_voltage(const command_t *c){(void)c;printf("voltage: %.3f V\n",platform_voltage_read());}
static void cmd_get_temp(const command_t *c){(void)c;printf("temp: %.1f C\n",platform_temp_read());}
static void cmd_tm_start(const command_t *c){uint32_t n=TELEMETRY_DEFAULT_PERIOD_MS;if(c->argc>1||(c->argc==1&&!parse_u32(c->argv[0],&n))){printf("error: usage tm_start [<period_ms>]\n");return;}if(!telemetry_task_start(n)){printf("error: period_ms must be at least 10\n");return;}printf("telemetry: started, period %u ms\n",(unsigned)n);}
static void cmd_tm_stop(const command_t *c){(void)c;telemetry_task_stop();printf("telemetry: stopped\n");}
static void cmd_charge_on(const command_t *c){(void)c;platform_charge_set(true);printf("charge: on\n");}
static void cmd_charge_off(const command_t *c){(void)c;platform_charge_set(false);printf("charge: off\n");}
const api_command_t api_commands[]={
    {"get_voltage","read voltage",cmd_get_voltage},{"get_temp","read temperature",cmd_get_temp},
    {"tm_start","start telemetry: tm_start [<period_ms>]",cmd_tm_start},{"tm_stop","stop telemetry",cmd_tm_stop},
    {"charge_on","charge RC",cmd_charge_on},{"charge_off","discharge RC",cmd_charge_off},
    {"info","device passport",cmd_info},{"uptime","time since reset",cmd_uptime},
    {"led_enable","turn LED on",cmd_led_enable},{"led_disable","turn LED off",cmd_led_disable},
    {"led_blink","blink LED",cmd_led_blink},{"led_period","set period: led_period <period_ms>",cmd_led_period},
    {"button","button state and press count",cmd_button},{"pi_start","start pi: pi_start [<terms>]",cmd_pi_start},
    {"pi","pi result or status",cmd_pi},{"profiling","stopwatch results",cmd_profiling},{"profiling_reset","reset stopwatches",cmd_profiling_reset}
};
const uint32_t api_command_count=sizeof(api_commands)/sizeof(api_commands[0]);

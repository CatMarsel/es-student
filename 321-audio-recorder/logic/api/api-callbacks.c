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
static void cmd_get_voltage(const command_t *c){(void)c;if(platform_adc_busy()){printf("error: adc busy\n");return;}printf("voltage: %.3f V\n",platform_voltage_read());}
static void cmd_get_temp(const command_t *c){(void)c;if(platform_adc_busy()){printf("error: adc busy\n");return;}printf("temp: %.1f C\n",platform_temp_read());}
static void cmd_tm_start(const command_t *c){uint32_t n=TELEMETRY_DEFAULT_PERIOD_MS;if(c->argc>1||(c->argc==1&&!parse_u32(c->argv[0],&n))){printf("error: usage tm_start [<period_ms>]\n");return;}if(platform_adc_busy()){printf("error: adc busy\n");return;}if(!telemetry_task_start(n)){printf("error: period_ms must be at least 10\n");return;}printf("telemetry: started, period %u ms\n",(unsigned)n);}
static void cmd_tm_stop(const command_t *c){(void)c;telemetry_task_stop();printf("telemetry: stopped\n");}
static void cmd_charge_on(const command_t *c){(void)c;platform_charge_set(true);printf("charge: on\n");}
static void cmd_charge_off(const command_t *c){(void)c;platform_charge_set(false);printf("charge: off\n");}
#include "block-task/block-task.h"
#include <math.h>
static bool capture_available(void){return telemetry_task_get_state()==TELEMETRY_STATE_IDLE&&!platform_adc_busy();}
static void cmd_timer_blink_start(const command_t *c){uint32_t n;if(c->argc!=1||!parse_u32(c->argv[0],&n)){printf("error: usage timer_blink_start <period_ms>\n");return;}if(!platform_blink_start(n)){printf("error: period_ms must be 10..60000\n");return;}printf("timer_blink: started, period %u ms\n",(unsigned)n);}
static void cmd_timer_blink_stop(const command_t *c){(void)c;printf("timer_blink: stopped, %u toggles\n",(unsigned)platform_blink_stop());}
static void cmd_cap_start(const command_t *c){uint32_t n,p;if(c->argc!=2||!parse_u32(c->argv[0],&n)||!parse_u32(c->argv[1],&p)){printf("error: usage cap_start <N> <period_us>\n");return;}if(!n||n>PLATFORM_CAPTURE_MAX||p<10){printf("error: N must be 1..2000, period_us at least 10\n");return;}if(!capture_available()||!platform_capture_start(n,p)){printf("error: adc busy\n");return;}printf("capture: started, %u samples, period %u us\n",(unsigned)n,(unsigned)p);}
static void cmd_cap_dump(const command_t *c){(void)c;if(!platform_capture_done()){printf("error: no capture\n");return;}platform_capture_t r;platform_capture_get(&r);printf("capture: %u samples, period %u us, interval %u..%u us, handler %.2f %%\n",(unsigned)r.count,(unsigned)r.period_us,(unsigned)r.min_interval_us,(unsigned)r.max_interval_us,r.handler_percent);for(uint32_t i=0;i<r.count;i++){if(i%16==0)printf("cap:");printf(" %u",r.samples[i]);if(i%16==15||i+1==r.count)printf("\n");}}
static void print_dma_cap(const uint16_t *s,uint32_t n,uint32_t t){uint32_t sum=0,lo=4095,hi=0;for(uint32_t i=0;i<n;i++){sum+=s[i];if(s[i]<lo)lo=s[i];if(s[i]>hi)hi=s[i];}printf("dma_cap: %u samples in %u us, expected %u us, min %u max %u mean %.1f\n",(unsigned)n,(unsigned)t,(unsigned)((uint64_t)n*1000000/PLATFORM_SAMPLE_RATE_HZ),(unsigned)lo,(unsigned)hi,(double)sum/n);}
static bool start_block(uint32_t n,block_task_callback_t cb){if(!capture_available()||!block_task_start(n,cb)){printf("error: adc busy\n");return false;}return true;}
static void cmd_dma_cap(const command_t *c){uint32_t n;if(c->argc!=1||!parse_u32(c->argv[0],&n)){printf("error: usage dma_cap <N>\n");return;}if(!n||n>PLATFORM_BLOCK_MAX){printf("error: N must be 1..8192\n");return;}start_block(n,print_dma_cap);}
void api_send_frame(const stream_header_t *header,const uint8_t *data,uint32_t bytes){platform_write(header,sizeof(*header));platform_write(data,bytes);}
static void cmd_stream_start(const command_t *c){uint32_t n=16;if(c->argc>1||(c->argc==1&&!parse_u32(c->argv[0],&n))||(n!=8&&n!=16)){printf("error: usage stream_start [8|16]\n");return;}if(!capture_available()||!stream_task_start((uint8_t)n)){printf("error: adc busy\n");return;}led_task_set_state(LED_STATE_OFF);platform_blink_start(250);printf("stream: started, 44100 Hz, %u bit\n",(unsigned)n);}
static void cmd_stream_stop(const command_t *c){(void)c;stream_task_stop();platform_blink_stop();printf("stream: stopped, %u frames, %u samples, %u overruns\n",(unsigned)stream_task_get_frames(),(unsigned)stream_task_get_samples(),(unsigned)stream_task_get_overruns());}
static void cmd_generate_tone(const command_t *c){uint32_t n;if(c->argc!=1||!parse_u32(c->argv[0],&n)){printf("error: usage generate_tone <Hz>\n");return;}if(!platform_tone_set(n)){printf("error: Hz must be 0 or 20..20000\n");return;}if(n)printf("tone: %u Hz\n",(unsigned)n);else printf("tone: off\n");}
static void cmd_wdt_enable(const command_t *c){uint32_t n;if(c->argc!=1||!parse_u32(c->argv[0],&n)){printf("error: usage wdt_enable <timeout_ms>\n");return;}if(!platform_watchdog_enable(n)){printf("error: timeout_ms must be 1..8388\n");return;}printf("wdt: enabled, timeout %u ms\n",(unsigned)n);}
static void cmd_hang(const command_t *c){(void)c;printf("hang: superloop stopped\n");while(1){}}
static void cmd_reset_reason(const command_t *c){(void)c;uint32_t n;bool w=platform_watchdog_caused_reset(&n);printf("reset: %s, restarts %u\n",w?"watchdog":"other",(unsigned)n);}
static void block_stats(const uint16_t *s,uint32_t n,float *mean,float *rms,float *peak){uint32_t sum=0;for(uint32_t i=0;i<n;i++)sum+=s[i];int32_t center=sum/n;uint64_t squares=0;uint32_t largest=0;for(uint32_t i=0;i<n;i++){int32_t d=(int32_t)s[i]-center;uint32_t a=d<0?-d:d;squares+=(uint64_t)(d*d);if(a>largest)largest=a;}*mean=(float)sum/n;*rms=sqrtf((float)squares/n);*peak=largest;}
static void print_mic_bias(const uint16_t *s,uint32_t n,uint32_t t){(void)t;float m,r,p;block_stats(s,n,&m,&r,&p);printf("mic: bias %.3f V\n",platform_adc_volts(m));}
static void print_mic_level(const uint16_t *s,uint32_t n,uint32_t t){(void)t;float m,r,p;block_stats(s,n,&m,&r,&p);printf("mic: level %.1f mV rms, peak %.1f mV, %u ms\n",1000*platform_adc_volts(r),1000*platform_adc_volts(p),(unsigned)(n*1000/44100));}
static void cmd_mic_bias(const command_t *c){(void)c;start_block(4410,print_mic_bias);}
static void cmd_mic_level(const command_t *c){uint32_t n=100;if(c->argc>1||(c->argc==1&&!parse_u32(c->argv[0],&n))){printf("error: usage mic_level [<ms>]\n");return;}if(n<1||n>185){printf("error: ms must be 1..185\n");return;}start_block(n*44100/1000,print_mic_level);}
const api_command_t api_commands[]={
{"timer_blink_start","timer blink",cmd_timer_blink_start},{"timer_blink_stop","stop timer",cmd_timer_blink_stop},{"cap_start","capture",cmd_cap_start},{"cap_dump","dump samples",cmd_cap_dump},{"dma_cap","DMA capture",cmd_dma_cap},{"stream_start","start stream",cmd_stream_start},{"stream_stop","stop stream",cmd_stream_stop},{"generate_tone","tone",cmd_generate_tone},{"wdt_enable","watchdog",cmd_wdt_enable},{"hang","hang",cmd_hang},{"reset_reason","reset reason",cmd_reset_reason},{"mic_bias","microphone bias",cmd_mic_bias},{"mic_level","microphone level",cmd_mic_level},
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


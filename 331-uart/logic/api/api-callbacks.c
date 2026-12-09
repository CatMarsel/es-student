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
#include "edge-task/edge-task.h"
#include "uart-task/uart-task.h"
#include "block-task/block-task.h"
#include <string.h>
#include <ctype.h>
static void print_edge(platform_line_mode_t m,bool ok,uint32_t rise,uint32_t fall){const char *name=m==PLATFORM_LINE_PUSH_PULL?"pp":"od";if(ok)printf("edge %s: rise %.1f ms, fall %.1f ms\n",name,rise/1000.0,fall/1000.0);else printf("edge %s: timeout\n",name);}
static void cmd_edge(const command_t *c){if(c->argc!=1||(strcmp(c->argv[0],"pp")&&strcmp(c->argv[0],"od"))){printf("error: usage edge pp|od\n");return;}if(!edge_task_start(!strcmp(c->argv[0],"pp")?PLATFORM_LINE_PUSH_PULL:PLATFORM_LINE_OPEN_DRAIN,print_edge))printf("error: edge is busy\n");}
static void print_bytes(const uint8_t *d,size_t n){for(size_t i=0;i<n;i++)putchar(isprint(d[i])?d[i]:'.');}
static void print_errors(uint32_t e){printf("err:");if(!e)printf(" none");if(e&PLATFORM_UART_FE)printf(" FE");if(e&PLATFORM_UART_PE)printf(" PE");if(e&PLATFORM_UART_BE)printf(" BE");if(e&PLATFORM_UART_OE)printf(" OE");putchar('\n');}
static void print_echo(const uint8_t *d,size_t n,uint32_t e){printf("rx: ");print_bytes(d,n);putchar(' ');print_errors(e);}
static void cmd_loop(const command_t *c){if(c->argc!=1||(strcmp(c->argv[0],"internal")&&strcmp(c->argv[0],"pins"))){printf("error: usage loop internal|pins\n");return;}platform_uart_loop_set(!strcmp(c->argv[0],"internal"));printf("loop: %s\n",c->argv[0]);}
static void send_text(const command_t *c,platform_uart_t tx,platform_uart_t rx,uart_task_callback_t cb,const char *usage){if(c->argc!=1){printf("error: usage %s\n",usage);return;}size_t n=strlen(c->argv[0]);if(n>32){printf("error: text longer than 32\n");return;}if(!uart_task_start(tx,rx,(const uint8_t*)c->argv[0],n,cb))printf("error: uart is busy\n");}
static void cmd_echo(const command_t *c){send_text(c,PLATFORM_UART0,PLATFORM_UART0,print_echo,"echo <text>");}
static void print_link_back(const uint8_t*d,size_t n,uint32_t e){printf("1->0: ");print_bytes(d,n);putchar(' ');print_errors(e);}
static void print_link_forth(const uint8_t*d,size_t n,uint32_t e){printf("0->1: ");print_bytes(d,n);putchar(' ');print_errors(e);uart_task_start(PLATFORM_UART1,PLATFORM_UART0,d,n,print_link_back);}
static void cmd_link(const command_t*c){send_text(c,PLATFORM_UART0,PLATFORM_UART1,print_link_forth,"link <text>");}
static const uint8_t text_line[]="0123456789ABCDEFGHIJKLMNOPQRSTUV";
static void print_text(const uint8_t*d,size_t n,uint32_t e){printf("text: %u chars ",(unsigned)n);print_bytes(d,n);putchar(' ');print_errors(e);}
static void cmd_text(const command_t*c){(void)c;if(!uart_task_start(PLATFORM_UART1,PLATFORM_UART0,text_line,sizeof(text_line)-1,print_text))printf("error: uart is busy\n");}
static void cmd_baud_shift(const command_t*c){if(c->argc!=1){printf("error: usage baud_shift <percent>\n");return;}char *end;long n=strtol(c->argv[0],&end,10);if(*end||end==c->argv[0]){printf("error: usage baud_shift <percent>\n");return;}if(n<-50||n>50){printf("error: percent must be -50..50\n");return;}printf("baud_shift: uart1 %u baud\n",(unsigned)platform_uart_baud_set(PLATFORM_UART1,115200*(100+n)/100));}
static int parity(const char*s){if(!strcmp(s,"none"))return PLATFORM_PARITY_NONE;if(!strcmp(s,"even"))return PLATFORM_PARITY_EVEN;if(!strcmp(s,"odd"))return PLATFORM_PARITY_ODD;return -1;}
static void cmd_parity(const command_t*c){int a,b;if(c->argc!=2||(a=parity(c->argv[0]))<0||(b=parity(c->argv[1]))<0){printf("error: usage parity none|even|odd none|even|odd\n");return;}platform_uart_parity_set(PLATFORM_UART0,a);platform_uart_parity_set(PLATFORM_UART1,b);printf("parity: uart0 %s, uart1 %s\n",c->argv[0],c->argv[1]);}
static uint8_t block[64];static bool block_irq;
static void print_block(const uint8_t*d,size_t n,uint32_t e){platform_uart_rx_irq_set(false);size_t matches=0;for(size_t i=0;i<n;i++)if(d[i]==block[i])matches++;printf("block %s: %u/64 match, ",block_irq?"irq":"poll",(unsigned)matches);print_errors(e);}
static void cmd_block(const command_t*c){if(c->argc!=1||(strcmp(c->argv[0],"irq")&&strcmp(c->argv[0],"poll"))){printf("error: usage block irq|poll\n");return;}block_irq=!strcmp(c->argv[0],"irq");for(int i=0;i<64;i++)block[i]=(uint8_t)('A'+i%26);platform_uart_rx_irq_set(block_irq);if(!uart_task_start(PLATFORM_UART1,PLATFORM_UART0,block,64,print_block)){platform_uart_rx_irq_set(false);printf("error: uart is busy\n");}}
static uint32_t scope_baud,scope_errors;static uint8_t scope_rx[64];static size_t scope_size;
static void print_scope_rx(const uint8_t*d,size_t n,uint32_t e){memcpy(scope_rx,d,n);scope_size=n;scope_errors=e;}
static void print_scope(const uint16_t*s,uint32_t n,uint32_t t){(void)t;platform_uart_baud_set(PLATFORM_UART0,115200);platform_uart_baud_set(PLATFORM_UART1,115200);printf("scope: %u samples, %u Hz, %u baud, uart1 ",(unsigned)n,PLATFORM_SAMPLE_RATE_HZ,(unsigned)scope_baud);print_bytes(scope_rx,scope_size);putchar(' ');print_errors(scope_errors);for(uint32_t i=0;i<n;i++){printf("%u%c",s[i],i%16==15||i+1==n?'\n':' ');}printf("scope: end\n");}
static void cmd_scope(const command_t*c){uint32_t n;if(c->argc!=2||!parse_u32(c->argv[0],&n)||n<9600||n>115200||strlen(c->argv[1])>4){printf("error: usage scope <baud> <text>\n");return;}scope_baud=n;scope_size=scope_errors=0;platform_uart_baud_set(PLATFORM_UART0,n);platform_uart_baud_set(PLATFORM_UART1,n);if(!block_task_start(PLATFORM_BLOCK_MAX,print_scope)){platform_uart_baud_set(PLATFORM_UART0,115200);platform_uart_baud_set(PLATFORM_UART1,115200);printf("error: adc busy\n");return;}uart_task_start(PLATFORM_UART0,PLATFORM_UART1,(const uint8_t*)c->argv[1],strlen(c->argv[1]),print_scope_rx);}
const api_command_t api_commands[]={
{"edge","edge pp|od",cmd_edge},{"loop","loop internal|pins",cmd_loop},{"echo","echo <text>",cmd_echo},{"link","link <text>",cmd_link},{"baud_shift","baud_shift <percent>",cmd_baud_shift},{"text","test text",cmd_text},{"parity","parity modes",cmd_parity},{"block","block irq|poll",cmd_block},{"scope","scope <baud> <text>",cmd_scope},
    {"info","device passport",cmd_info},{"uptime","time since reset",cmd_uptime},
    {"led_enable","turn LED on",cmd_led_enable},{"led_disable","turn LED off",cmd_led_disable},
    {"led_blink","blink LED",cmd_led_blink},{"led_period","set period: led_period <period_ms>",cmd_led_period},
    {"button","button state and press count",cmd_button},{"pi_start","start pi: pi_start [<terms>]",cmd_pi_start},
    {"pi","pi result or status",cmd_pi},{"profiling","stopwatch results",cmd_profiling},{"profiling_reset","reset stopwatches",cmd_profiling_reset}
};
const uint32_t api_command_count=sizeof(api_commands)/sizeof(api_commands[0]);

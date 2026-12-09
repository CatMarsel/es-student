#include "platform/platform.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#define ADC_PIN 26
#define ADC_CHANNEL 0
#define ADC_VREF_V 3.3f
#define ADC_LEVELS 4096
#define CHARGE_PIN 22
static const uint LED_PIN=25, BUTTON_PIN=15;
void platform_init(void){stdio_init_all();adc_init();adc_gpio_init(ADC_PIN);adc_set_temp_sensor_enabled(true);gpio_init(CHARGE_PIN);gpio_set_dir(CHARGE_PIN,GPIO_OUT);gpio_put(CHARGE_PIN,0);gpio_init(LED_PIN);gpio_set_dir(LED_PIN,GPIO_OUT);gpio_init(BUTTON_PIN);gpio_set_dir(BUTTON_PIN,GPIO_IN);gpio_pull_up(BUTTON_PIN);}
void platform_led_set(bool on){gpio_put(LED_PIN,on);}
bool platform_button_read(void){return !gpio_get(BUTTON_PIN);}
float platform_adc_volts(float code){return code*ADC_VREF_V/ADC_LEVELS;}
float platform_voltage_read(void){adc_select_input(ADC_CHANNEL);return platform_adc_volts(adc_read());}
float platform_temp_read(void){adc_select_input(4);float u=platform_adc_volts(adc_read());adc_select_input(ADC_CHANNEL);return 27.0f-(u-0.706f)/0.001721f;}
void platform_charge_set(bool on){gpio_put(CHARGE_PIN,on);}

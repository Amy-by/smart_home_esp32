#include "window.h"
#include "driver/mcpwm.h"
#include "driver/gpio.h"
#define SG90_pin  5
#define SG90_duty  205     //((2^13)-1)*2.5//13位的分辨率的值  // 0 --2.5%
                            // 45 --5%
                            
// 红-------------------------VCC
// 棕色----------------------GND
// 橙色----------------------信号线

void M_init()
{
    mcpwm_pin_config_t pin_config = {
        .mcpwm0a_out_num = SG90_pin,
    };
    //设置这些gpio为PWM管脚
    mcpwm_set_pin(MCPWM_UNIT_0, &pin_config); //绑定操纵者
}

 void pwm_init(void)
{
    M_init();
    ESP_ERROR_CHECK(mcpwm_group_set_resolution(MCPWM_UNIT_0, 10000000));               // MCPWM号(0/1)、分辨率(默认：10,000,000)
    ESP_ERROR_CHECK(mcpwm_timer_set_resolution(MCPWM_UNIT_0, MCPWM_TIMER_0, 1000000)); //定时器号(0/1/2)、分辨率(默认：1,000,000)
    mcpwm_config_t pwm_config;
    pwm_config.frequency = 50; //frequency = 1000Hz
    pwm_config.cmpr_a = 2.5;    //duty cycle of PWMxA = 60.0%
    pwm_config.cmpr_b = 0;    //duty cycle of PWMxb = 50.0%
    pwm_config.counter_mode = MCPWM_UP_COUNTER;
    pwm_config.duty_mode = MCPWM_DUTY_MODE_0;
    mcpwm_init(MCPWM_UNIT_0, MCPWM_TIMER_0, &pwm_config); //Configure PWM0A & PWM0B with above settings
    mcpwm_set_duty(MCPWM_UNIT_0,MCPWM_TIMER_0, MCPWM_GEN_A, 6);
}


void SG90_change(int angle)
{   
    mcpwm_set_duty(MCPWM_UNIT_0,MCPWM_TIMER_0, MCPWM_GEN_A, 2.5 + angle*0.05);
    // mcpwm_set_signal_high(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_GEN_A);
    // mcpwm_set_duty_type(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_GEN_A, MCPWM_DUTY_MODE_0);
   
}


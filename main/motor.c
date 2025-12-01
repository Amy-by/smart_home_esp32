#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "motor.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define Motorcnt    500  //这里表示脉冲次数 ，也是说是开关窗帘的所需的脉冲次数
void Motor_Init(void)
{
  gpio_config_t motorioConfig = {
		.pin_bit_mask = (1ull << LA_GPIO_PIN)|(1ull << LB_GPIO_PIN)|(1ull << LC_GPIO_PIN)|(1ull << LD_GPIO_PIN),
		.mode = GPIO_MODE_OUTPUT,
	};
	//传入gpio_config_t指针
	gpio_config(&motorioConfig);
    gpio_set_level(LA_GPIO_PIN, RESET);
    gpio_set_level(LB_GPIO_PIN, RESET);
    gpio_set_level(LC_GPIO_PIN, RESET);
    gpio_set_level(LD_GPIO_PIN, RESET);//都为低
}
/**
 * @name: Step_Motor_Stop
 * @description: 电机停止
 * @param {*}
 * @return {*}
 */
void Step_Motor_Stop(void)
{
    LA = 0;
    LB = 0;
    LC = 0;
    LD = 0;
    gpio_set_level(LA_GPIO_PIN, LA);
    gpio_set_level(LB_GPIO_PIN, LB);
    gpio_set_level(LC_GPIO_PIN, LC);
    gpio_set_level(LD_GPIO_PIN, LD);//都为低
}
/**
 * @name: Step_Motor_CW
 * @description: 电机正转函数
 * @param {uint32_t} nms
 * @return {*}
 */
void Step_Motor_CW(uint32_t nus)
{
    volatile uint8_t i;
    uint8_t temp = 0;
    for(i = 0; i < 8; i++)
    {
        temp = steps[i];
        LA = (uint8_t)((temp&PLA) >> 0);
        LB = (uint8_t)((temp&PLB) >> 1);
        LC = (uint8_t)((temp&PLC) >> 2);
        LD = (uint8_t)((temp&PLD) >> 3);
    gpio_set_level(LA_GPIO_PIN, LA);
    gpio_set_level(LB_GPIO_PIN, LB);
    gpio_set_level(LC_GPIO_PIN, LC);
    gpio_set_level(LD_GPIO_PIN, LD);
    ets_delay_us(nus);
    }
    Step_Motor_Stop();
}

/**
 * @name: Step_Motor_CCW
 * @description: 电机反转函数
 * @param {uint32_t} nms
 * @return {*}
 */
void Step_Motor_CCW(uint32_t nus)
{
    int i;
    for(i = 8; i > 0; i--)
    {
        LA = (uint8_t)((steps[i-1]&PLA) >> 0);
        LB = (uint8_t)((steps[i-1]&PLB) >> 1);
        LC = (uint8_t)((steps[i-1]&PLC) >> 2);
        LD = (uint8_t)((steps[i-1]&PLD) >> 3);
        gpio_set_level(LA_GPIO_PIN, LA);
        gpio_set_level(LB_GPIO_PIN, LB);
        gpio_set_level(LC_GPIO_PIN, LC);
        gpio_set_level(LD_GPIO_PIN, LD);
          ets_delay_us(nus);
    }
    Step_Motor_Stop();
}

void curtain_close(void)
{
    int i;
   for(i=0;i<=Motorcnt;i++)
    {
      Step_Motor_CW(1000);
    } 
}
void curtain_open(void)
{
    int i;
    for(i=0;i<=Motorcnt;i++)
    {
       Step_Motor_CCW(1000);
    } 

}





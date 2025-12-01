#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "driver/gpio.h"
#include "dht11.h"

#define gpio_pin_INT 15
#define GPIO_INPUT_PIN_SEL (1ULL<<gpio_pin_INT)

void fire_Init(void)
{
 gpio_config_t gpioINT = {
        .pin_bit_mask = GPIO_INPUT_PIN_SEL,
        .mode = GPIO_MODE_INPUT,
        .intr_type = GPIO_INTR_POSEDGE,
        .pull_down_en = 1,//引脚低电平
        .pull_up_en = 1, //禁止高电平
    }; //检测到火焰则输出高,则使用上升沿来进行中断
    gpio_config(&gpioINT);  //初始化火焰GPIO 输入 
}

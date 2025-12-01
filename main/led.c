#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "driver/gpio.h"
#include "dht11.h"

gpio_num_t gpio_led_num = GPIO_NUM_2; // 连接LED的GPIO
void switch_led(int level)
{
    gpio_set_level(GPIO_NUM_2, level);
}
void led_Init(void)
{
  gpio_set_direction(gpio_led_num, GPIO_MODE_OUTPUT);
  switch_led(1); 
}

void brisk_led(void)
{
   int times = 10; 
   int level = 0;
   while(--times)
    {
        switch_led(level);
         Delay_ms(500); 
         switch_led(~level);
    }

}


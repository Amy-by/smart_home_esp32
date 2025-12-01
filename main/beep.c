#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "driver/gpio.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#define beep_gpio  4
void Beep_init(void)
{
    gpio_set_direction(beep_gpio, GPIO_MODE_OUTPUT);
    gpio_set_level(beep_gpio, 0);
}
void Beep_en(void)
{
   gpio_set_direction(beep_gpio, GPIO_MODE_OUTPUT);
   gpio_set_level(beep_gpio, 1);
}
void Beep_off(void)
{
   gpio_set_direction(beep_gpio, GPIO_MODE_INPUT);
  gpio_set_level(beep_gpio, 0);
}

void Beep_normal(void)
{
    int a = 5;
    int i = 0;
    while (a--)
    {
      Beep_en();
      ets_delay_us(10000);
      Beep_off();
    }
}
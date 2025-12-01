#include "esp_system.h"
#include "esp_spi_flash.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_err.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "stdio.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "string.h"
#include "driver/adc.h"
#include "esp_adc_cal.h"
#include "dht11.h"

#define MQ135_PIN   35//定义MQ135的引脚   ADC1_CHANNEL_7
#define Light_PIN   34  //  雨滴adc
#define ADC_times   10  //重复采集次数    //3.3 v
static esp_adc_cal_characteristics_t *adcChar;    //用来获得ADC-Voltage 特征曲线  ，这一步是校准，及
static uint32_t readRaw ;
uint32_t voltage; 
static uint32_t readRaw1;
uint32_t voltage1;
 
                                             //获得准确的电压值
 static const char *TAG_CH[2][10] = {{"ADC1_CH7"}, {"ADC1_CH6"}};

void check_efuse(void)
{
    //检查TP是否烧入eFuse
    if (esp_adc_cal_check_efuse(ESP_ADC_CAL_VAL_EFUSE_TP) == ESP_OK) {
        printf("eFuse Two Point: Supported\n");
    } else {
        printf("eFuse Two Point: NOT supported\n");
    }
    //检查Vref是否烧入eFuse
    if (esp_adc_cal_check_efuse(ESP_ADC_CAL_VAL_EFUSE_VREF) == ESP_OK) {
        printf("eFuse Vref: Supported\n");
    } else {
        printf("eFuse Vref: NOT supported\n");
    }
}
void ADC1_MQ135_Init(void)
{
    check_efuse();
    adcChar = calloc(1, sizeof(esp_adc_cal_characteristics_t));	// 为斜率曲线分配内存
    esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12, 0, adcChar);
    adc1_config_width(ADC_WIDTH_BIT_12);  ///ADC的宽度 为12位
	adc1_config_channel_atten(ADC1_CHANNEL_7, ADC_ATTEN_DB_11);//衰减开到最大，测量的精准量程为 150∼2450mv
    adc1_config_channel_atten(ADC1_CHANNEL_6, ADC_ATTEN_DB_11);

    }
int MQ135(void)
   {    
         //记得要·预热20s
    int t = 0;
	for(t=0;t<ADC_times;t++)
	{
		readRaw += adc1_get_raw(ADC1_CHANNEL_7);
        Delay_ms(5);
	}
		 readRaw /= 12 ;
        //ESP_LOGI(TAG_CH[0][0], "raw  data: %d",readRaw);
        voltage = esp_adc_cal_raw_to_voltage(readRaw, adcChar);
        ESP_LOGI(TAG_CH[0][0], "cali data: %d mV", voltage);
        vTaskDelay(pdMS_TO_TICKS(1000)); 
	    return voltage ;
    }
int Lightpower(void)
{
    int t = 0;
    for(t=0;t<ADC_times;t++)
	{
		readRaw1 += adc1_get_raw(ADC1_CHANNEL_6);
        Delay_ms(5);
	}
		 readRaw1 /= 12 ;
        //ESP_LOGI(TAG_CH[0][0], "raw  data: %d",readRaw1);
        voltage1 = esp_adc_cal_raw_to_voltage(readRaw1, adcChar);
        ESP_LOGI(TAG_CH[1][0], "cali data: %d mV", voltage1);
        vTaskDelay(pdMS_TO_TICKS(1000)); 
	    return voltage1 ;


}




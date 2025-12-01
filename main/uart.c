#include "uart.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "string.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include "esp_system.h"
#include "esp_log.h"
#include "led.h"
#define TXD_PIN (GPIO_NUM_1)
#define RXD_PIN (GPIO_NUM_3)
const int RX_BUF_SIZE = 1024;
const int uart_num = UART_NUM_0;
extern xQueueHandle UARTEventQueue;
 
//static xQueueHandle UARTEventQueue = NULL;

void uart_init(void)
{
   //1，处理uart控制器
	const uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };
    uart_driver_install(UART_NUM_0, RX_BUF_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(UART_NUM_0, &uart_config);
    uart_set_pin(UART_NUM_0, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    
}

int sendData(const char* logName, const char* data)
{
    
    const int len = strlen(data);                               //获取数据长度  字符数据       
    const int txBytes = uart_write_bytes(UART_NUM_0, data, len);//发送数据
    ESP_LOGI(logName, "Wrote %d bytes", txBytes);               //log打印
    return txBytes;
}

void Serial_SendArray(uint8_t *Array, uint16_t Length)
{
	uint16_t i;
	for (i = 0; i < Length; i ++)
	{
		 uart_write_bytes(UART_NUM_0, Array[i], sizeof(Array[i]));
	}
}
void Serial_SendPacket(void)
{  
    uint8_t data[] = {0xFF, 0x01, 0xFE};
    uart_write_bytes(UART_NUM_0, (const char*)data, sizeof(data));
}
void tx_task(void *arg)
{
    static const char *TX_TASK_TAG = "TX_TASK";
    esp_log_level_set(TX_TASK_TAG, ESP_LOG_INFO);
    while (1) {
      Serial_SendPacket();
       // sendData(TX_TASK_TAG, "Hello world");
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
}

void rx_task(void *arg)
{
    const char *RX_TASK_TAG = "RX_TASK";
    esp_log_level_set(RX_TASK_TAG, ESP_LOG_INFO);
    char* data = (char*) malloc(RX_BUF_SIZE+1);
    uint8_t rx_buffer[4];
    while (1) {
      int rxBytes = uart_read_bytes(UART_NUM_0, rx_buffer, sizeof(rx_buffer), portMAX_DELAY);
        if (rxBytes > 0) {
           if((rx_buffer[0] == 0xFF) && (rx_buffer[3] == 0xFE))
           {
              if(rx_buffer[1] == 0x01)
              {
                 uint8_t turedata = rx_buffer[2];
                xQueueSend(UARTEventQueue,&turedata,0); //发送到队列
              }
              else
              {
                 sendData(RX_TASK_TAG,"error");
              }
           }
           
        }
    }
    free(data);
}



void uarttask(void)
{
    xTaskCreate(rx_task, "uart_rx_task", 1024*2, NULL, configMAX_PRIORITIES, NULL);
    //xTaskCreate(tx_task, "uart_tx_task", 1024*2, NULL, configMAX_PRIORITIES-1, NULL); 
}




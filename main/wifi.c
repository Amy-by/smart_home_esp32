#include <nvs_flash.h>
#include <esp_event.h>
#include <esp_wifi.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_netif_ip_addr.h>
#include <lwip/sockets.h>
#include "lwip/err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "lwip/err.h"
#include "lwip/sys.h"


#define WIFI_SSID    "esp32"
#define WIFI_PASSWORD   "00000000"
#define WIFI_MAX_RETRY  100 
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
#define WIFI_INIT_BIT       BIT0    // wifi初始化完成


extern EventGroupHandle_t app_event_group;
TaskHandle_t wifi_scan_handle;
static EventGroupHandle_t s_wifi_event_group;
static const char *TAG = "issac-wan wifi sta";
static int s_retry_num = 0;
void init_nvs() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}
static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {         // WiFi启动成功之后开始连接
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {   //WiFi断开连接/连接失败 尝试重连
        if (s_retry_num < WIFI_MAX_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);      // 向事件组中设置相应标志位, 不能在中断上下文中调用
        }
        ESP_LOGI(TAG,"connect to the AP fail");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {    // WiFi连接成功 获取ip
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}
void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();                // 创建wifi事件标志组
    ESP_ERROR_CHECK(esp_netif_init());                       // 初始化tcpip协议栈
    ESP_ERROR_CHECK(esp_event_loop_create_default());        // 创建一个默认系统事件调度循环，之后可以注册回调函数来处理系统的一些事件   
    esp_netif_create_default_wifi_sta();                     // 创建wifi sta   
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();     // 获取wifi的默认配置    
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));                    // 初始化wifi   

    // 向上面的esp_event_loop_create_default()注册回调函数，在回调函数里面可以处理各种系统事件，比如wfi连接，断开等
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));
    wifi_config_t wifi_config = {
        .sta = {
             .ssid = WIFI_SSID,
             .password = WIFI_PASSWORD,
	        .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));    // 设置wifi的模式为无线终端模式station
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config) );   // 设置wifi参数
    ESP_ERROR_CHECK(esp_wifi_start() );         // 启动wifi
    ESP_LOGI(TAG, "wifi_init_sta finished.");      
    ESP_LOGI(TAG, "connected to ap SSID:%s password:%s",
                 esp_wifi_ssid, esp_wifi_pwd);
    ESP_LOGI(TAG, "connected to ap SSID:%s password:%s",
                 wifi_config.sta.ssid, wifi_config.sta.password);
    // 等待wifi连接成功 或 wifi在尝试连接最大次数后失败 (放main线程中, main阻塞等待)
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "connected to ap SSID:%s password:%s",
                 esp_wifi_ssid, esp_wifi_pwd);
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGI(TAG, "Failed to connect to SSID:%s, password:%s",
                 esp_wifi_ssid, esp_wifi_pwd);
    } else {
        ESP_LOGE(TAG, "UNEXPECTED EVENT");
    }

    /* 该事件在取消注册后将不再处理 */
    ESP_ERROR_CHECK(esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, instance_got_ip));
    ESP_ERROR_CHECK(esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, instance_any_id));
    vEventGroupDelete(s_wifi_event_group);  // 删除事件组

}
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "esp_wifi.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
//#include "protocol_examples_common.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include "lwip/sockets.h"
#include "lwip/dns.h"
#include "lwip/netdb.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "driver/uart.h"
#include  "dht11.h"
#include "cJSON.h"
#include "wifi.h"
#include "led.h"
#include "MQ135.h"
#include "driver/gpio.h"
#include "fire.h"
#include "beep.h"
#include "BH1750.h"
#include "motor.h"
#include "window.h"
#include "uart.h"
#include "esp_bt.h"
#include "esp_blufi_api.h"
#include "blufi_example.h"
#include "esp_blufi.h"
#include "nvs.h"
char ssd[20];
char pwd[50];
float Humi,Temp;
float lightlux = 0.0;
int air_potency; 
int try = 10;
static const char *TAG = "ESP32";
static xQueueHandle gpioEventQueue = NULL;
static xQueueHandle motorEventQueue = NULL;
xQueueHandle UARTEventQueue = NULL;
static int lightnum = 1;
static int beepnum = 0;
static int curtainnum = 0;
char * arry;
char * mqtt_window_data;
char * mqtt_curtain_data;
char * mqtt_publish_data ;
char * mqtt_alarm_data;
int MV;
int LightLux;
bool Curtainstatus = 0;//窗帘的状态  
bool CurtainControlstatus = 1;// 手动或者自动 ，自动为1 ，手动为0;
bool Windowstatus  = 0;//窗户的状态
bool WindowControlstatus  = 1 ;   //手动或者自动 ，自动为1 ，手动为0; 
int uartinterpupt = 1;    //这里是为了防止在语音控制的时候刚刚正常上报;防止GPIO混乱
bool firealarm = 0;

esp_mqtt_client_handle_t client;
TaskHandle_t FireRece_task_handle;
TaskHandle_t publish_task_handle;
TaskHandle_t windowRece_task_handle;
TaskHandle_t window_task_handle;
TaskHandle_t uart_queue_handle;
TaskHandle_t blufi_key_handle;
static int fireintnum;
#define   Aliyun_host       "hk2wcX51geb.iot-as-mqtt.cn-shanghai.aliyuncs.com"
#define   Aliyun_port       1883
#define   Aliyun_client_id          "123456|securemode=3,signmethod=hmacsha1,timestamp=123|"                                   
#define   Aliyun_username          "esp32testtopic&hk2wcX51geb"    
#define   Aliyun_password          "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"  //自己根据情况改     

#define   modeltopicpost  "/sys/hk2wcX51geb/xxxx/thing/event/property/post"
#define   modeltopicpost_reply  "/sys/hk2wcX51geb/xxxxxx/thing/event/property/post_reply"
#define   modeltopicupdate "/sys/xxxxxxxxxxxx/xxxxxx/user/update"
#define   modeltopicset   "/sys/xxxxxxxxxx/xxxxxxxx/thing/service/property/set"     //发送的主题也自己根据自己的阿里云账号 填写  
char mqtt_publish_data1[] = "mqtt subscrible ok ";
char blufi_nvs[] = "ESP32-BLUFI";
#define gpio_pin_INT 15
#define GPIO_INPUT_PIN_SEL (1ULL<<gpio_pin_INT)  ///火焰
#define Firetestchange 20 //防止火焰报警出现误差
#define Light_Change_MAX   300.00
#define blufi_key_gpio   18
int  cur_close =  1;
int cur_open = 0;
static int raincount;

typedef enum
{
  wifi_disconnected = 0,
  wifi_connected,
}wifi_connected_status;

 //--------------------------------------------//

#define EXAMPLE_WIFI_CONNECTION_MAXIMUM_RETRY 2
#define EXAMPLE_INVALID_REASON                255
#define EXAMPLE_INVALID_RSSI                  -128

#define WIFI_LIST_NUM   10

static wifi_config_t sta_config;
static wifi_config_t ap_config;




 //-------------------------------------------------//
char *  generation_json(void)
{
    cJSON *root =cJSON_CreateObject();//建立母体
    cJSON *id  =cJSON_CreateNumber(1660715910337);
    cJSON *params= cJSON_CreateObject();//母节点
    cJSON *temp = cJSON_CreateNumber(Temp);//temp: 30
    cJSON *humiduty = cJSON_CreateNumber(Humi);//humi
    cJSON *CurtainControl =cJSON_CreateNumber(CurtainControlstatus);
    cJSON *WindowControl =cJSON_CreateNumber(WindowControlstatus);
    cJSON *Curtain =cJSON_CreateNumber(Curtainstatus);
    cJSON *ledstatus =cJSON_CreateNumber(lightnum);
    cJSON *beepstatus =cJSON_CreateNumber(beepnum);
    cJSON *Window =cJSON_CreateNumber(Windowstatus);
    cJSON *Air_potency =cJSON_CreateNumber(air_potency);
    cJSON *Lightlux =cJSON_CreateNumber(LightLux);
    cJSON *version  = cJSON_CreateString("1.0");
    cJSON *method = cJSON_CreateString("thing.event.property.post");
    
    cJSON_AddItemToObject(root, "id", id);
    cJSON_AddItemToObject(root, "params", params);
    cJSON_AddItemToObject(root, "version", version);
    cJSON_AddItemToObject(root, "method", method);
    cJSON_AddItemToObject(params,"temp",temp);
    cJSON_AddItemToObject(params,"humiduty",humiduty);
    cJSON_AddItemToObject(params,"lightstatus",ledstatus);
    cJSON_AddItemToObject(params,"AlarmStatus",beepstatus);
    cJSON_AddItemToObject(params,"Authstatus",CurtainControl);
    cJSON_AddItemToObject(params,"Authwindow",WindowControl);
    cJSON_AddItemToObject(params,"Curtain_status",Curtain);
    cJSON_AddItemToObject(params,"Window_status",Window);
    cJSON_AddItemToObject(params,"AQI",Air_potency);
    cJSON_AddItemToObject(params,"LightLux",Lightlux);
    mqtt_publish_data=cJSON_Print(root);
    printf("%s\n",mqtt_publish_data);
    cJSON_Delete(root);
    return mqtt_publish_data;
}
char *  alarm_json(void)/*SA */
{
    cJSON *root =cJSON_CreateObject();//建立母体
    cJSON *id  =cJSON_CreateNumber(1660715910337);
    cJSON *params= cJSON_CreateObject();//母节点
    cJSON *alarm = cJSON_CreateNumber(beepnum);//
   
    cJSON *version  = cJSON_CreateString("1.0");
    cJSON *method = cJSON_CreateString("thing.event.property.post");
    
    cJSON_AddItemToObject(root, "id", id);
    cJSON_AddItemToObject(root, "params", params);
    cJSON_AddItemToObject(root, "version", version);
    cJSON_AddItemToObject(root, "method", method);
    cJSON_AddItemToObject(params,"AlarmStatus",alarm);
   
    mqtt_alarm_data=cJSON_Print(root);
    printf("%s\n",mqtt_alarm_data);
    cJSON_Delete(root);
    return mqtt_alarm_data;
}
char *  curtain_json(void)
{
    cJSON *root =cJSON_CreateObject();//建立母体
    cJSON *id  =cJSON_CreateNumber(1660715910337);
    cJSON *params= cJSON_CreateObject();//母节点
    cJSON *cur_status = cJSON_CreateNumber(Curtainstatus);//
    cJSON *version  = cJSON_CreateString("1.0");
    cJSON *method = cJSON_CreateString("thing.event.property.post");
    
    cJSON_AddItemToObject(root, "id", id);
    cJSON_AddItemToObject(root, "params", params);
    cJSON_AddItemToObject(root, "version", version);
    cJSON_AddItemToObject(root, "method", method);
    cJSON_AddItemToObject(params,"Curtain_status",cur_status);
   
    mqtt_curtain_data=cJSON_Print(root);
    printf("%s\n",mqtt_curtain_data);
    cJSON_Delete(root);
    return mqtt_curtain_data;
}
char *  window_json(void)
{
    cJSON *root =cJSON_CreateObject();//建立母体
    cJSON *id  =cJSON_CreateNumber(1660715910337);
    cJSON *params= cJSON_CreateObject();//母节点
    cJSON *win_status = cJSON_CreateNumber(Windowstatus);//
    cJSON *version  = cJSON_CreateString("1.0");
    cJSON *method = cJSON_CreateString("thing.event.property.post");
    
    cJSON_AddItemToObject(root, "id", id);
    cJSON_AddItemToObject(root, "params", params);
    cJSON_AddItemToObject(root, "version", version);
    cJSON_AddItemToObject(root, "method", method);
    cJSON_AddItemToObject(params,"Window_status",win_status);
   
    mqtt_window_data=cJSON_Print(root);
    printf("%s\n",mqtt_window_data);
    cJSON_Delete(root);
    return mqtt_window_data;
}
static void MQTT_receive(char * mainbuffer)
{
     cJSON *root;
     root = cJSON_Parse((char *)mainbuffer);//应该是去掉{}
    if (!root)
    {
        ESP_LOGE(TAG, "Error before: [%s]", cJSON_GetErrorPtr());//解析错误分析
        return ESP_ERR_INVALID_ARG;
    }  

 char * buffer = cJSON_GetObjectItem(root,"message")->valuestring;
 if (0 == strncmp(buffer, "success", sizeof("success")))
 {
    printf("上报成功\n");
 }
 else
   printf("上报失败\n");
     cJSON_Delete(root);
}
static void MQTT_action(char * mainbuffer) //aliyun  / 小程序调试
{
     cJSON *root;
     cJSON *params = NULL;
     cJSON *items = NULL;
     cJSON *lightstatus = NULL;
     cJSON *alarmstatus = NULL;
     cJSON *windowstatus = NULL;
     cJSON *curtainstatus = NULL;
     cJSON *authcurstatus = NULL;
     cJSON *authwindstatus = NULL;
     int testnum;
     root = cJSON_Parse((char *)mainbuffer);//应该是去掉{}
    if (!root)
    {
        ESP_LOGE(TAG, "Error before: [%s]", cJSON_GetErrorPtr());//解析错误分析
        return ESP_ERR_INVALID_ARG;
    }  

    params = cJSON_GetObjectItem(root,"params");
    items = cJSON_GetObjectItem(root,"items");
    if(params != NULL)
    {
    printf("由阿里云进行调试\r\n");
    lightstatus= cJSON_GetObjectItem(params,"lightstatus");
    alarmstatus= cJSON_GetObjectItem(params,"AlarmStatus");
    windowstatus= cJSON_GetObjectItem(params,"Window_status");
    authcurstatus= cJSON_GetObjectItem(params,"Authstatus");
    
    // if(lightstatus != NULL ) //表明改变灯的状态
    // {
    //    lightnum = lightstatus->valueint;
    //    switch_led(lightnum);
    //    printf("已开灯\r\n");
    // }
    // if(alarmstatus != NULL ) //表明改变beep的状态
    // {
    //    beepnum = alarmstatus->valueint;
    //    if(1 == beepnum)
    //    {
    //     Beep_en();
    //     printf("已开蜂鸣器");
    //    }
    //    else
    //    {Beep_off();
    //     printf("已关蜂鸣器");
    //    }
    // }
    // if(windowstatus != NULL ) //表明改变window的状态
    // {
    //    testnum = windowstatus->valueint;
    //    if(Windowstatus == testnum)
    //     { 
    //       printf("无需开关窗帘\r\n");
    //     }
    //     else
    //     {   
    //         Windowstatus = testnum;
    //         if(curtain == 1)
    //         {
    //             curtain_close();
    //         }
    //         else
    //         {
    //             curtain_open();
    //         }
    //     }

    // }
    // if(authcurstatus != NULL ) //表明改变灯的状态
    // {
    //    WindowControlstatus = authstatus->valueint;
    // }
    }
   else
  {
    printf("由小程序进行调试\r\n");
    lightstatus= cJSON_GetObjectItem(items,"lightstatus");
    alarmstatus= cJSON_GetObjectItem(items,"AlarmStatus");
    curtainstatus= cJSON_GetObjectItem(items,"Curtain_status");
    windowstatus= cJSON_GetObjectItem(items,"Window_status");
    authcurstatus= cJSON_GetObjectItem(items,"Authstatus");
    authwindstatus =  cJSON_GetObjectItem(items,"Authwindow");
    if(lightstatus != NULL ) //表明改变灯的状态
    {  
       lightnum = cJSON_GetObjectItem(lightstatus,"value")->valueint;
       switch_led(lightnum);
       if(1 == lightnum)
       {printf("已开灯\r\n");}
       else
       {printf("已关灯\r\n");}
       
    }
    if(alarmstatus != NULL ) //表明改变beep的状态
    {
       beepnum = cJSON_GetObjectItem(alarmstatus,"value")->valueint;
       if(1 == beepnum)
       {
        Beep_en();
        printf("已开蜂鸣器");
       }
       else
       {
        Beep_off();
        firealarm= 0;
        printf("已关蜂鸣器");
       }
    }
    if(curtainstatus != NULL ) //表明改变curtain的状态
    {
       curtainnum = cJSON_GetObjectItem(curtainstatus,"value")->valueint;
       if(Curtainstatus == curtainnum)
        { 
          printf("无需开关窗帘\r\n");
        }
        else
        {   
            Curtainstatus = curtainnum;
            if(curtainnum == 1)
            {   
                printf("拉窗帘\r\n");
                curtain_close();
            }
            else
            {   
                printf("关窗帘\r\n");
                curtain_open();
            }
        }
    }
    if(windowstatus != NULL ) //表明改变window的状态
    {
       testnum = cJSON_GetObjectItem(windowstatus,"value")->valueint;
       if(Windowstatus == testnum)
        { 
          printf("无需开关窗户\r\n");
        }
        else
        {   
            Windowstatus = testnum;
            if(Windowstatus == 1)
            {   
                printf("开窗\r\n");
               SG90_change(0);
            }
            else
            {   
                printf("关窗\r\n");
                SG90_change(80);
            }
        }
     
    }
    if(authcurstatus != NULL ) //表明改变窗帘系统手\自动的状态
    {
        CurtainControlstatus = cJSON_GetObjectItem(authcurstatus,"value")->valueint;
        if(CurtainControlstatus == 1)
        {
            printf("窗帘系统为自动模式\r\n");
        }
        else
        {
            printf("窗帘系统为手动模式\r\n");
        }
    }
    if(authwindstatus != NULL ) //表明改变窗户系统手\自动的状态
    {
        WindowControlstatus = cJSON_GetObjectItem(authwindstatus,"value")->valueint;
        if(WindowControlstatus == 1)
        {
            printf("窗户系统为自动模式\r\n");
        }
        else
        {
            printf("窗户系统为手动模式\r\n");
        }
    }
  }
      cJSON_Delete(root);
      arry=generation_json();
      esp_mqtt_client_publish(client, modeltopicpost, arry, strlen(arry), 1, 0);
      free(arry);
       
}

static esp_err_t topic_router_handler(esp_mqtt_event_handle_t event)
{
    char topic[1024] = "";
    memcpy(topic, event->topic, event->topic_len);

    //ESP_LOGI(TAG, "deal with topic :%s", event->topic);
    char dest[1024] = ""; // event事件未初始化，使用ESP_LOGI()打印的内容部分会出现乱码
    memcpy(dest, event->data, event->data_len);
    ESP_LOGI(TAG, "DATA=%s", dest);  
      if (0 == strncmp(event->topic, modeltopicpost_reply, event->topic_len))//比较topic网址是否相同
    {
        MQTT_receive(dest);  //正常发送数据后的处理
    }
     else if (0 == strncmp(event->topic, modeltopicset, event->topic_len))
     {
       MQTT_action(dest);
     }
    
    return ESP_OK;
}

static esp_err_t mqtt_event_handler_cb(esp_mqtt_event_handle_t event)
{
    esp_mqtt_client_handle_t client = event->client;
    int  msg_id;
    switch (event->event_id)
    {
    case MQTT_EVENT_CONNECTED: // MQTT 客户端连接上服务器事件
        msg_id = esp_mqtt_client_subscribe(client, modeltopicupdate, 1);
        ESP_LOGI(TAG, "sent subscribe successful, msg_id=%d", msg_id);
        break;
    case MQTT_EVENT_DISCONNECTED: // MQTT 客户端断开连接事件
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        break;
    case MQTT_EVENT_SUBSCRIBED: // MQTT 订阅事件
        esp_mqtt_client_publish(client, modeltopicupdate, mqtt_publish_data1, strlen(mqtt_publish_data1), 1, 0);
        ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_UNSUBSCRIBED: // MQTT 取消订阅事件
        ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_PUBLISHED: // MQTT 发布消息到指定主题事件         
        ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);  
        break;
    case MQTT_EVENT_DATA: // MQTT 客户端接收到数据事件
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
         topic_router_handler(event);
        break;
    case MQTT_EVENT_ERROR: // 错误事件
        ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event->event_id);
        break;
    }

    return ESP_OK;
}
 
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) 
{
    ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%d", base, event_id);
    mqtt_event_handler_cb(event_data); 
}
static void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
		.host = Aliyun_host,
		.port = Aliyun_port,
		.client_id = Aliyun_client_id,
		.username = Aliyun_username,
		.password = Aliyun_password,
    };
 
#if CONFIG_BROKER_URL_FROM_STDIN
    char line[128];

    if (strcmp(mqtt_cfg.uri, "FROM_STDIN") == 0) {
        int count = 0;
        printf("Please enter url of mqtt broker\n");
        while (count < 128) {
            int c = fgetc(stdin);
            if (c == '\n') {
                line[count] = '\0';
                break;
            } else if (c > 0 && c < 127) {
                line[count] = c;
                ++count;
            }
            vTaskDelay(10 / portTICK_PERIOD_MS);
        }
        mqtt_cfg.uri = line;
        printf("Broker url: %s\n", line);
    } else {
        ESP_LOGE(TAG, "Configuration mismatch: wrong broker url");
        abort();
    }
#endif /* CONFIG_BROKER_URL_FROM_STDIN */

    client = esp_mqtt_client_init(&mqtt_cfg);
    /* The last argument may be used to pass data to the event handler, in this example mqtt_event_handler */
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);

}

static void IRAM_ATTR gpio_fire_handler (void *arg){
    uint32_t gpio_num = (uint32_t)arg;
    xQueueSendFromISR(gpioEventQueue, &gpio_num, NULL);
}

static void fireINT(void)
{
    gpio_install_isr_service(ESP_INTR_FLAG_LEVEL3); //注册中断服务  中断服务等级3 
    //移除相应引脚的中断处理程序
    gpio_isr_handler_remove(gpio_pin_INT);
    /**
     * 为相应的引脚添加中断处理程序
     *     参数1：GPIO引脚
     *     参数2：中断处理程序（中断回调函数）
     *     参数3：用于中断处理程序的参数。
     */    
    gpio_isr_handler_add(gpio_pin_INT, gpio_fire_handler, (void*) gpio_pin_INT);
    gpioEventQueue = xQueueCreate(1000, sizeof(uint32_t));
    motorEventQueue = xQueueCreate(10, sizeof(uint32_t));//光照强度大发送的接收队列
    UARTEventQueue = xQueueCreate(20, sizeof(uint32_t));  //串口数据转运
}

void publish_task()
{   
     while(1)
    { 
      if( 1 == uartinterpupt)
     { 
      LightLux= BH1750_Read();  //光照强度
      if(CurtainControlstatus)
      {
        if (LightLux > Light_Change_MAX)
        {
            xQueueSend(motorEventQueue,&cur_close,0);
        }
        else 
        {
            xQueueSend(motorEventQueue,&cur_open,0);
        }
      }
      Delay_ms(10);
      DHT11(); //读取温湿
      Delay_ms(1000); //等待队列处理结束
      printf("Temp=%.2f--Humi=%.2f%%RH \r\n", Temp,Humi);
      MV =  MQ135();
      air_potency = (MV-100) * 2; ///正常没空气状态的情况是 1V,每增加0.1v,增加20ppm 空气浓度 
      printf("air_potency = %dppm\r\n",air_potency);

      if( (Temp != 0 ) &&(air_potency != 0) && (LightLux != 0.00))
      {
        arry=generation_json();
        esp_mqtt_client_publish(client, modeltopicpost, arry, strlen(arry), 1, 0);
        free(arry);
        printf("free_heap_size = %d\n", esp_get_free_heap_size());
        vTaskDelay(50000 / portTICK_RATE_MS); //2500ms
      }
      else
      {     
            printf("数据错误\r\n");
            vTaskDelay(2500 / portTICK_RATE_MS);
      }
     }
      else
     {
        printf("处于语音控制阶段\r\n");
        vTaskDelay(2000 / portTICK_RATE_MS);
     }
    }
}
void FireRece_task(void *arg)
{   
    uint32_t ioNum = (uint32_t) arg;
    while (1)
    {
        if (xQueueReceive(gpioEventQueue, &ioNum, portMAX_DELAY)){
        fireintnum++;
        printf("GPIO[%d] intrrupted, level: %d, fiernum: %d\n", ioNum, gpio_get_level(ioNum),fireintnum);
        
         if(firealarm == 0) 
     { 
          if(fireintnum > Firetestchange )
        { 
            arry=alarm_json();
            esp_mqtt_client_publish(client, modeltopicpost, arry, strlen(arry), 1, 0);
            free(arry);
            fireintnum = 0;
            printf("已发送报警\r\n");
            firealarm = 1;
       }
         else
       {
        Beep_normal();
       }
            
     }
        else
     {
       Beep_en();//开蜂鸣器
     }
       
     }
    }

}
void curtain_motor_task(void *arg)
 {
    BaseType_t xReturn = pdTRUE;	/* 定义一个创建信息返回值，默认为 pdTRUE */ 
	uint32_t r_queue; 				/* 定义一个接收消息的变量 */ 
	while (1) 
	{ 
		xReturn = xQueueReceive( motorEventQueue, 		/* 消息队列的句柄 */ 
								 &r_queue,			/* 发送的消息内容 */ 
								 portMAX_DELAY); 	/* 等待时间 一直等 */ 
        if (pdTRUE == xReturn) 
        { 
            if (r_queue != Curtainstatus)   //判断是否要转   ,这里的逻辑是大于 400光照，发送 1 ，然后关窗帘为1                   
            { 
                if(1 == r_queue)
                {   
                curtain_close();
                Curtainstatus = 1;//这里表示窗帘已经拉上
                printf("窗帘已拉上\r\n"); 
                }
                else
                {
                    curtain_open();
                    Curtainstatus = 0;//这里表示窗帘已经关上
                    printf("窗帘已打开\r\n"); 
                }

              }
        }
        else 
        {
            printf("数据接收出错\n");
        }
        
    }
 }
void window_task()   //由于是要及时检测，所以这里不加延时，或者加几秒也行，但是不能太久
{
    int Rainmv;
    while (1)
    {   
    if(WindowControlstatus)
    {
        Rainmv = Lightpower();
     if (Rainmv < 1800)
       {   
        raincount++;
        printf("雨滴误差检测：%d\r\n",raincount);
        if(raincount == 5)
         {   
             printf("下雨了\r\n");
             raincount = 0;
             if (Windowstatus == 1)
           { 
             SG90_change(80);
             Windowstatus = 0 ;//表明已经关起来
             printf("已将窗户关起来\r\n");
             arry = generation_json();
             esp_mqtt_client_publish(client, modeltopicpost, arry, strlen(arry), 1, 0);
             free(arry);
             printf("已上报窗户状态\r\n");
           }
           else
           {
            printf("无需关窗户\r\n");
           }
        }
        else 
        {  vTaskDelay(2000 / portTICK_RATE_MS); } //防止有误差  
       }
     else
     {  
         vTaskDelay(10000 / portTICK_RATE_MS);   ///假设没有雨滴，正常就长时间不检测，如果有雨了，检测时间变短
     }
    }   
    else
    {
         vTaskDelay(10000 / portTICK_RATE_MS); //手动系统进来时间变久
    }
    }
}

void urat_queue_task(void *arg)
{
    BaseType_t xReturn = pdTRUE;	/* 定义一个创建信息返回值，默认为 pdTRUE */ 
	uint8_t r_queue; 				/* 定义一个接收消息的变量 */ 
	while (1) 
	{   
		xReturn = xQueueReceive( UARTEventQueue, 		/* 消息队列的句柄 */ 
								 &r_queue,			/* 发送的消息内容 */ 
								 portMAX_DELAY); 	/* 等待时间 一直等 */ 
        if (pdTRUE == xReturn) 
        {   
            uartinterpupt = 0; //不进去上报
            switch (r_queue)
            {
            case 0x01:
                switch_led(1);
                printf("开灯\r\n");
                break;
            case 0x02:
                switch_led(0);
                printf("关灯\r\n");
                break;
             case 0x03:
                if(0 ==Curtainstatus) //关窗户 ，但是的话要判断是否已经关起来了
                {
                curtain_close();
                Curtainstatus = 1;//这里表示窗帘已经拉上
                printf("窗帘已拉上\r\n"); 
                }
                break;
            case 0x04:
                if(1 ==Curtainstatus) //开窗户 ，但是的话要判断是否已经开起来了
                {
                curtain_open();
                Curtainstatus = 0;//这里表示窗帘已经关上
                printf("窗帘已打开\r\n"); 
                }
                break;
             case 0x05:
                if (Windowstatus == 0)  //这里表示窗户已经关了，
                { 
                SG90_change(0);
                Windowstatus = 1 ;//表明已经开了
                printf("已将窗户开起来\r\n");
                }
                break;
            case 0x06:
                if (Windowstatus == 1)  //这里表示窗户已经开了，
                { 
                SG90_change(80);
                Windowstatus = 0 ;//表明已经开了
                printf("已将窗户关起来\r\n");
                }
                break;
            case 0x07:
                CurtainControlstatus = 0; //窗帘手动
                printf("开启窗帘手动\r\n");
                break;
            case 0x08:
                CurtainControlstatus = 1; //窗帘自动
                printf("开启窗帘自动\r\n");
                break;
            case 0x09:     
                WindowControlstatus = 0; //窗户手动
                printf("开启窗户手动\r\n");
                break;
            case 0x10:
                WindowControlstatus = 1; //窗户自动
                printf("开启窗户自动\r\n");
                break;
            default:
                break;
            }
        arry=generation_json();
        esp_mqtt_client_publish(client, modeltopicpost, arry, strlen(arry), 1, 0);
        free(arry);
         uartinterpupt = 1; //进上报
        }
        else 
        {
            printf("数据接收出错\n");
        }
        
    }
 }


void app_main()
{   
    ESP_LOGI(TAG, "[APP] Startup..");
    ESP_LOGI(TAG, "[APP] Free memory: %d bytes", esp_get_free_heap_size());
    esp_log_level_set("*", ESP_LOG_INFO);
    esp_log_level_set("MQTT_CLIENT", ESP_LOG_VERBOSE);
    esp_log_level_set("MQTT_EXAMPLE", ESP_LOG_VERBOSE);
    esp_log_level_set("TRANSPORT_BASE", ESP_LOG_VERBOSE);
    esp_log_level_set("esp-tls", ESP_LOG_VERBOSE);
    esp_log_level_set("TRANSPORT", ESP_LOG_VERBOSE);
    esp_log_level_set("OUTBOX", ESP_LOG_VERBOSE);
    init_nvs();    
    wifi_init_sta();
    uart_init();//串口初始化
    pwm_init();//初始化pwm
    Motor_Init(); //初始化 电机
    BH1750_Init();//初始化 光照强度传感器
    led_Init(); //LED初始化
    fire_Init();
    Beep_init();
    fireINT();  //中断初始化
    Delay_ms(100);
    ADC1_MQ135_Init(); //ADC初始化
    xTaskCreate(urat_queue_task, "urat_queue_task", 1024*2, NULL, 32, uart_queue_handle);
    uarttask(); //语音连接到这里结束
    mqtt_app_start();//从这里进入MQTT事件
    xTaskCreate(publish_task, "publish_task", 1024*2, NULL, 32, &publish_task_handle);
    xTaskCreate(FireRece_task, "FireRece_task", 1024*2, NULL, 32, &FireRece_task_handle);
    xTaskCreate(window_task, "window_task", 1024*2, NULL, 32, &window_task_handle);
    xTaskCreate(curtain_motor_task, "curtain_motor_task", 1024*2, NULL, 32, &windowRece_task_handle);
}

   

#include "onenet_mqtt.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "esp_log.h"
#include "mqtt_client.h"
#include "cJSON.h"

// 声明 main.c 中的外部控制函数
extern void set_system_led(int state);

static const char *TAG = "ONENET_MQTT";
static esp_mqtt_client_handle_t client = NULL;
static int s_msg_id_counter = 0; // 用于生成递增的消息ID

// 处理平台下发的属性设置 (LED控制)
static void handle_set_command(const char *topic, int topic_len, const char *data, int data_len) {
    if (strncmp(topic, TOPIC_PROP_SET, topic_len) == 0) {
        ESP_LOGI(TAG, "收到平台指令: %.*s", data_len, data); // 打印收到的原始数据

        cJSON *root = cJSON_ParseWithLength(data, data_len);
        if (root) {
            cJSON *req_id = cJSON_GetObjectItem(root, "id");
            if (req_id) {
                // 1. 必须回复平台，否则会超时
                cJSON *reply = cJSON_CreateObject();
                cJSON_AddStringToObject(reply, "id", req_id->valuestring);
                cJSON_AddNumberToObject(reply, "code", 200);
                cJSON_AddStringToObject(reply, "msg", "success");
                char *reply_str = cJSON_PrintUnformatted(reply);
                esp_mqtt_client_publish(client, TOPIC_PROP_SET_REPLY, reply_str, 0, 0, 0);
                free(reply_str);
                cJSON_Delete(reply);
                
                // 2. 解析控制命令
                cJSON *params = cJSON_GetObjectItem(root, "params");
                if (params) {
                    // 兼容两种格式: {"LED": 1} 或 {"LED": {"value": 1}}
                    cJSON *led_item = cJSON_GetObjectItem(params, "LED"); 
                    if (led_item) {
                        int state = -1;
                        if (cJSON_IsNumber(led_item)) state = led_item->valueint;
                        else if (cJSON_IsObject(led_item)) {
                            cJSON *val = cJSON_GetObjectItem(led_item, "value");
                            if (val && cJSON_IsNumber(val)) state = val->valueint;
                        } else if (cJSON_IsBool(led_item)) {
                            state = cJSON_IsTrue(led_item) ? 1 : 0;
                        }

                        if (state != -1) {
                            set_system_led(state);
                        }
                    }
                }
            }
            cJSON_Delete(root);
        }
    }
}

// 处理平台对上报数据的响应 (关键调试信息)
static void handle_post_reply(const char *data, int data_len) {
    ESP_LOGI(TAG, "平台响应: %.*s", data_len, data);
    // 如果返回 {"code":200, "msg":"success"} 则成功
    // 如果返回 {"code": 403...} 则说明标识符错或格式错
}

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT Connected");
        // 订阅属性设置主题
        esp_mqtt_client_subscribe(client, TOPIC_PROP_SET, 0);
        // 【关键】订阅上报响应主题，这样才能看到报错
        esp_mqtt_client_subscribe(client, TOPIC_PROP_POST_REPLY, 0); 
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT Disconnected");
        break;

    case MQTT_EVENT_DATA:
        // 分流处理不同主题的消息
        if (strncmp(event->topic, TOPIC_PROP_SET, event->topic_len) == 0) {
            handle_set_command(event->topic, event->topic_len, event->data, event->data_len);
        } else if (strncmp(event->topic, TOPIC_PROP_POST_REPLY, event->topic_len) == 0) {
            handle_post_reply(event->data, event->data_len);
        } else {
            ESP_LOGI(TAG, "收到未知主题数据: %.*s", event->data_len, event->data);
        }
        break;
        
    case MQTT_EVENT_ERROR:
        ESP_LOGI(TAG, "MQTT Error");
        break;
    default:
        break;
    }
}

void onenet_mqtt_start(void) {
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
        .broker.address.port = 1883,
        .credentials.client_id = MQTT_CLIENT_ID,
        .credentials.username = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD
    };

    client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);
}

// 同时发布血糖和温度 (OneNET 标准格式)
// 修改 onenet_mqtt.c 中的这个函数
void onenet_publish_stats(double glucose, double temp) {
    if (client == NULL) return;

    // ============================================================
    // 【关键修改】解决 error 2254: float not conform step
    // 强制保留2位小数：先乘100转整数，再除以100.0
    // 例如: 29.89999... -> 2990 -> 29.90
    // ============================================================
    glucose = (int)(glucose * 100 + 0.5) / 100.0;
    temp = (int)(temp * 10 + 0.5) / 10.0;

    // 防止 buffer 溢出，大小改为 16
    char id_str[16];
    sprintf(id_str, "%d", ++s_msg_id_counter);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "id", id_str);
    cJSON_AddStringToObject(root, "version", "1.0");
    
    cJSON *params = cJSON_CreateObject();
    
    // 血糖对象
    cJSON *item_glu = cJSON_CreateObject();
    cJSON_AddNumberToObject(item_glu, "value", glucose);
    cJSON_AddItemToObject(params, "blood_glucose", item_glu); 
    
    // 温度对象
    cJSON *item_temp = cJSON_CreateObject();
    cJSON_AddNumberToObject(item_temp, "value", temp);
    cJSON_AddItemToObject(params, "TEMP", item_temp); 
    
    cJSON_AddItemToObject(root, "params", params);
    
    char *json_str = cJSON_PrintUnformatted(root);
    esp_mqtt_client_publish(client, TOPIC_PROP_POST, json_str, 0, 1, 0);
    ESP_LOGI(TAG, "发送数据包: %s", json_str);
    
    free(json_str);
    cJSON_Delete(root);
}



// 旧函数兼容
void onenet_publish_double(const char *param_id, double value) {
    if (client == NULL) return;
    
    // 修改点：将大小从 10 改为 16
    char id_str[16];
    sprintf(id_str, "%d", ++s_msg_id_counter);
    
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "id", id_str);
    cJSON_AddStringToObject(root, "version", "1.0");
    cJSON *params = cJSON_CreateObject();
    cJSON *item = cJSON_CreateObject();
    cJSON_AddNumberToObject(item, "value", value);
    cJSON_AddItemToObject(params, param_id, item);
    cJSON_AddItemToObject(root, "params", params);
    char *json_str = cJSON_PrintUnformatted(root);
    esp_mqtt_client_publish(client, TOPIC_PROP_POST, json_str, 0, 1, 0);
    free(json_str);
    cJSON_Delete(root);
}


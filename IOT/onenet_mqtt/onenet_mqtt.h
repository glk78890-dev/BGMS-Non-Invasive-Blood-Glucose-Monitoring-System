#ifndef ONENET_MQTT_H
#define ONENET_MQTT_H

// ================= 配置区域 =================
// 请务必核对 Product ID 和 Device Name 是否与你的平台完全一致
#define PID                 "30nznVm9L3"
#define DEVICE_NAME         "BGMS"

#define MQTT_BROKER_URI     "mqtt://mqtts.heclouds.com"
#define MQTT_CLIENT_ID      DEVICE_NAME
#define MQTT_USERNAME       PID
#define MQTT_PASSWORD       "version=2018-10-31&res=products%2F30nznVm9L3%2Fdevices%2FBGMS&et=1923640686&method=md5&sign=lh4lS2h540HDMCqWkiuwjg%3D%3D"

// 自动生成 Topic，防止手写出错
#define TOPIC_PROP_POST      "$sys/" PID "/" DEVICE_NAME "/thing/property/post"
#define TOPIC_PROP_POST_REPLY "$sys/" PID "/" DEVICE_NAME "/thing/property/post/reply"
#define TOPIC_PROP_SET       "$sys/" PID "/" DEVICE_NAME "/thing/property/set"
#define TOPIC_PROP_SET_REPLY "$sys/" PID "/" DEVICE_NAME "/thing/property/set_reply"
// ===========================================

void onenet_mqtt_start(void);

// 新增：同时上传血糖和温度（推荐使用）
void onenet_publish_stats(double glucose, double temp);

// 保留：旧的单点上传（仅作测试用）
void onenet_publish_double(const char *param_id, double value);

#endif

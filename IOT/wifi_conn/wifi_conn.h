#ifndef WIFI_CONN_H
#define WIFI_CONN_H

#include "esp_err.h"

// 修改这里的 Wi-Fi 账号密码
#define WIFI_SSID      "TEXTWIFI"
#define WIFI_PASSWORD  "12345678"

/**
 * @brief 初始化并连接 Wi-Fi (阻塞模式，直到获取 IP)
 */
void wifi_init_sta(void);

#endif

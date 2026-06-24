#ifndef _ESPTIMER_H
#define _ESPTIMER_H

#include "stdio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

// 对外暴露信号量句柄（main.c的任务需要用这些信号量等待）
extern SemaphoreHandle_t g_i2c_sem;  // 20ms/I2C 信号量
extern SemaphoreHandle_t g_spi_sem;  // 200ms/SPI 信号量

// 定时器初始化函数（main.c调用，初始化所有定时器和信号量）

void esptimer_init(void) ;




#endif


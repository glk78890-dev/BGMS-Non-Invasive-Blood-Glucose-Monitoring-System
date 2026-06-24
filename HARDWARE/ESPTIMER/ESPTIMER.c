#include "esp_timer.h"
#include "ESPTIMER.h"


// 定义信号量（全局变量，仅在本文件可见，通过ESPTIMER.h对外暴露）
SemaphoreHandle_t g_i2c_sem = NULL;
SemaphoreHandle_t g_spi_sem = NULL;

// -------------------------- 定时器回调函数（内部函数，static修饰，仅本文件可用） --------------------------
static void timer_20ms_callback(void *arg) {
    // 20ms定时到，释放I2C信号量（通知I2C任务执行）
    xSemaphoreGiveFromISR(g_i2c_sem, NULL);
}

static void timer_200ms_callback(void *arg) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(g_spi_sem, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

// -------------------------- 对外提供的初始化函数 --------------------------
void esptimer_init(void) 
{
    // 1. 创建二进制信号量（初始值0，任务一开始会等待）
    g_i2c_sem = xSemaphoreCreateBinary();
    g_spi_sem = xSemaphoreCreateBinary();
    if (g_i2c_sem == NULL || g_spi_sem == NULL) {
        // 信号量创建失败（理论上ESP32内存足够，除非创建了大量资源）
        printf("ESPTIMER: 信号量创建失败！\n");
        return;
    }

    // 2. 创建并启动20ms定时器
    esp_timer_create_args_t timer_20ms_args = {
        .callback = timer_20ms_callback,
        .name = "timer_20ms"  // 调试用名称
    };
    esp_timer_handle_t timer_20ms = NULL;
    esp_timer_create(&timer_20ms_args, &timer_20ms);
    esp_timer_start_periodic(timer_20ms, 20 * 1000);  // 20ms = 20000us

    // 3. 创建并启动200ms定时器
    esp_timer_create_args_t timer_200ms_args = {
        .callback = timer_200ms_callback,
        .name = "timer_200ms"
    };
    esp_timer_handle_t timer_200ms = NULL;
    esp_timer_create(&timer_200ms_args, &timer_200ms);
    esp_timer_start_periodic(timer_200ms, 200 * 1000);  // 200ms = 200000us

    printf("ESPTIMER: 定时器初始化完成（20ms + 200ms）\n");
}




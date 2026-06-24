#ifndef __AD9954_H__
#define __AD9954_H__

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"


/* ===================== 引脚定义（需根据硬件连接修改） ===================== */
#define AD9954_CS_PIN     GPIO_NUM_6      // CS 引脚（例：GPIO12）
#define AD9954_SCLK_PIN   GPIO_NUM_7      // SCLK 引脚（例：GPIO14）
#define AD9954_SDIO_PIN   GPIO_NUM_15       // SDIO 引脚（例：GPIO0）
#define AD9954_OSK_PIN    GPIO_NUM_16       // OSK 引脚（例：GPIO7）
#define PS0_PIN           GPIO_NUM_17       // PS0 引脚（例：GPIO9）
#define PS1_PIN           GPIO_NUM_18     // PS1 引脚（例：GPIO11）
#define IOUPDATE_PIN      GPIO_NUM_8      // IOUPDATE 引脚（例：GPIO13）
#define AD9954_SDO_PIN    GPIO_NUM_12      // SDO 引脚（例：GPIO11，输入）
#define AD9954_IOSY_PIN   GPIO_NUM_11      // IOSY 引脚（例：GPIO13）
#define AD9954_RES_PIN    GPIO_NUM_10      // RESET 引脚（例：GPIO15）
#define AD9954_PWR_PIN    GPIO_NUM_9       // PWR 引脚（例：GPIO1）


// #define AD9954_CS_PIN     GPIO_NUM_42      // CS 引脚（例：GPIO12）
// #define AD9954_SCLK_PIN   GPIO_NUM_41      // SCLK 引脚（例：GPIO14）
// #define AD9954_SDIO_PIN   GPIO_NUM_40       // SDIO 引脚（例：GPIO0）
// #define AD9954_OSK_PIN    GPIO_NUM_39       // OSK 引脚（例：GPIO7）
// #define PS0_PIN           GPIO_NUM_38       // PS0 引脚（例：GPIO9）
// #define PS1_PIN           GPIO_NUM_37     // PS1 引脚（例：GPIO11）
// #define IOUPDATE_PIN      GPIO_NUM_36      // IOUPDATE 引脚（例：GPIO13）
// #define AD9954_SDO_PIN    GPIO_NUM_35      // SDO 引脚（例：GPIO11，输入）
// #define AD9954_RES_PIN    GPIO_NUM_47      // RESET 引脚（例：GPIO15）
// #define AD9954_PWR_PIN    GPIO_NUM_21       // PWR 引脚（例：GPIO1）
// #define AD9954_IOSY_PIN   GPIO_NUM_20      // IOSY 引脚（例：GPIO13）


// #define AD9954_CS_PIN     GPIO_NUM_1      // CS 引脚（例：GPIO12）
// #define AD9954_SCLK_PIN   GPIO_NUM_2      // SCLK 引脚（例：GPIO14）
// #define AD9954_SDIO_PIN   GPIO_NUM_42       // SDIO 引脚（例：GPIO0）
// #define AD9954_OSK_PIN    GPIO_NUM_41       // OSK 引脚（例：GPIO7）
// #define PS0_PIN           GPIO_NUM_40       // PS0 引脚（例：GPIO9）
// #define PS1_PIN           GPIO_NUM_39     // PS1 引脚（例：GPIO11）
// #define IOUPDATE_PIN      GPIO_NUM_38      // IOUPDATE 引脚（例：GPIO13）
// #define AD9954_SDO_PIN    GPIO_NUM_48      // SDO 引脚（例：GPIO11，输入）
// #define AD9954_IOSY_PIN   GPIO_NUM_47      // IOSY 引脚（例：GPIO13）
// #define AD9954_RES_PIN    GPIO_NUM_21       // RESET 引脚（例：GPIO15）
// #define AD9954_PWR_PIN    GPIO_NUM_20       // PWR 引脚（例：GPIO1）


/* ===================== AD9954 寄存器地址 ===================== */
#define CFR1    0x00            
#define CFR2    0x01
#define ASF     0x02
#define ARR1    0x03
#define FTW0    0x04
#define POW0    0x05
#define FTW1    0x06
#define NLSCW   0x07
#define PLSCW   0x08
#define RSCW0   0x07
#define RSCW1   0x08
#define RSCW2   0x09
#define RSCW3   0x0A
#define RAM     0x0B

#define No_Dwell 0x80

/* ===================== 扫频模式枚举 ===================== */
typedef enum {
    DownScan  =   0,
    UpScan,
    DoubleScan
} ScanMode;              

/* ===================== 函数声明 ===================== */
void ad9954_gpio_init(void);       // GPIO 初始化
void ad9954_reset(void);           // DDS 复位
void ad9954_send_byte(uint8_t dat);// 发送 1 字节到 AD9954
uint8_t ad9954_read_byte(void);    // 从 AD9954 读取 1 字节
void ad9954_update(void);          // 触发寄存器更新
uint32_t ad9954_get_ftw(double f); // 计算频率控制字 FTW
void ad9954_init(void);            // DDS 初始化
void ad9954_set_freq(double freq); // 设置输出频率
void ad9954_set_amplitude(uint16_t factor); // 设置输出幅度

#endif  
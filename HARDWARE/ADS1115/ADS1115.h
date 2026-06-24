#ifndef __ADS1115_H
#define __ADS1115_H

#include <stdio.h>
#include <stdint.h>
#include "esp_log.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// -------------------------- 硬件配置宏（用户可根据实际硬件修改）--------------------------
#define ADS1115_I2C_PORT        I2C_NUM_0        // ESP32S3的I2C端口（0或1）
#define ADS1115_I2C_SDA_PIN     21               // SDA引脚（根据自己的硬件接线修改）
#define ADS1115_I2C_SCL_PIN     20               // SCL引脚（根据自己的硬件接线修改）
#define ADS1115_I2C_FREQ_HZ     100000           // I2C通信频率（标准模式100kHz，快速模式400kHz）
#define ADS1115_I2C_TIMEOUT_MS  1000             // I2C通信超时时间（毫秒）

// -------------------------- ADS1115地址选择（根据ADDR引脚接线确定）--------------------------
#define ADS1115_ADDR_GND        0x48             // ADDR接GND（默认地址）
#define ADS1115_ADDR_VDD        0x49             // ADDR接VDD
#define ADS1115_ADDR_SDA        0x4A             // ADDR接SDA
#define ADS1115_ADDR_SCL        0x4B             // ADDR接SCL
#define ADS1115_DEFAULT_ADDR    ADS1115_ADDR_GND  // 默认使用GND地址，用户可修改

// -------------------------- ADS1115寄存器地址 --------------------------
#define ADS1115_REG_CONVERSION  0x00             // 转换结果寄存器（只读）
#define ADS1115_REG_CONFIG      0x01             // 配置寄存器（读写）
#define ADS1115_REG_LO_THRESH   0x02             // 低阈值寄存器（比较器用）
#define ADS1115_REG_HI_THRESH   0x03             // 高阈值寄存器（比较器用）

// -------------------------- 输入通道选择（MUX[2:0]位配置）--------------------------
typedef enum {
    ADS1115_CHANNEL_AIN0_AIN1 = 0x00,  // 差分输入：AIN0（+）- AIN1（-）
    ADS1115_CHANNEL_AIN0_AIN3 = 0x01,  // 差分输入：AIN0（+）- AIN3（-）
    ADS1115_CHANNEL_AIN1_AIN3 = 0x02,  // 差分输入：AIN1（+）- AIN3（-）
    ADS1115_CHANNEL_AIN2_AIN3 = 0x03,  // 差分输入：AIN2（+）- AIN3（-）
    ADS1115_CHANNEL_AIN0_GND  = 0x04,  // 单端输入：AIN0 - GND
    ADS1115_CHANNEL_AIN1_GND  = 0x05,  // 单端输入：AIN1 - GND
    ADS1115_CHANNEL_AIN2_GND  = 0x06,  // 单端输入：AIN2 - GND
    ADS1115_CHANNEL_AIN3_GND  = 0x07   // 单端输入：AIN3 - GND
} ads1115_channel_t;

// -------------------------- 可编程增益（PGA[2:0]位配置）--------------------------
typedef enum {
    ADS1115_PGA_6_144V = 0x00,  // 满量程±6.144V，LSB=187.5μV
    ADS1115_PGA_4_096V = 0x01,  // 满量程±4.096V，LSB=125μV
    ADS1115_PGA_2_048V = 0x02,  // 满量程±2.048V，LSB=62.5μV（默认）
    ADS1115_PGA_1_024V = 0x03,  // 满量程±1.024V，LSB=31.25μV
    ADS1115_PGA_0_512V = 0x04,  // 满量程±0.512V，LSB=15.625μV
    ADS1115_PGA_0_256V = 0x05   // 满量程±0.256V，LSB=7.8125μV
} ads1115_pga_t;

// -------------------------- 数据速率（DR[2:0]位配置）--------------------------
typedef enum {
    ADS1115_DR_8SPS    = 0x00,  // 8次/秒
    ADS1115_DR_16SPS   = 0x01,  // 16次/秒
    ADS1115_DR_32SPS   = 0x02,  // 32次/秒
    ADS1115_DR_64SPS   = 0x03,  // 64次/秒
    ADS1115_DR_128SPS  = 0x04,  // 128次/秒（默认）
    ADS1115_DR_250SPS  = 0x05,  // 250次/秒
    ADS1115_DR_475SPS  = 0x06,  // 475次/秒
    ADS1115_DR_860SPS  = 0x07   // 860次/秒（最高速率）
} ads1115_data_rate_t;

// -------------------------- 转换模式 --------------------------
typedef enum {
    ADS1115_MODE_CONTINUOUS = 0x00,  // 连续转换模式
    ADS1115_MODE_SINGLE    = 0x01   // 单次转换模式（默认，低功耗）
} ads1115_conversion_mode_t;

// -------------------------- ADS1115设备配置结构体 --------------------------
typedef struct {
    uint8_t addr;                      // 设备I2C地址
    ads1115_channel_t channel;        // 输入通道
    ads1115_pga_t pga;                // 可编程增益
    ads1115_data_rate_t data_rate;    // 数据速率
    ads1115_conversion_mode_t mode;   // 转换模式
} ads1115_dev_t;

// -------------------------- 函数声明 --------------------------
/**
 * @brief  I2C总线初始化（用于ADS1115通信）
 * @return esp_err_t 错误码（ESP_OK表示成功）
 */
esp_err_t ads1115_i2c_init(void);

/**
 * @brief  初始化ADS1115设备参数
 * @param  dev: ADS1115设备结构体指针
 * @param  addr: 设备I2C地址（ADS1115_ADDR_xxx）
 * @param  channel: 输入通道（ads1115_channel_t）
 * @param  pga: 可编程增益（ads1115_pga_t）
 * @param  data_rate: 数据速率（ads1115_data_rate_t）
 * @param  mode: 转换模式（ads1115_conversion_mode_t）
 * @return esp_err_t 错误码（ESP_OK表示成功）
 */
esp_err_t ads1115_init(ads1115_dev_t *dev, uint8_t addr, ads1115_channel_t channel,
                       ads1115_pga_t pga, ads1115_data_rate_t data_rate, ads1115_conversion_mode_t mode);

/**
 * @brief  设置ADS1115的输入通道
 * @param  dev: ADS1115设备结构体指针
 * @param  channel: 输入通道（ads1115_channel_t）
 * @return esp_err_t 错误码（ESP_OK表示成功）
 */
esp_err_t ads1115_set_channel(ads1115_dev_t *dev, ads1115_channel_t channel);

/**
 * @brief  读取ADS1115的原始转换值（16位二进制补码）
 * @param  dev: ADS1115设备结构体指针
 * @param  raw_data: 存储原始数据的指针
 * @return esp_err_t 错误码（ESP_OK表示成功）
 */
esp_err_t ads1115_read_raw(ads1115_dev_t *dev, int16_t *raw_data);

/**
 * @brief  读取ADS1115的转换结果（转换为电压值）
 * @param  dev: ADS1115设备结构体指针
 * @param  voltage: 存储电压值的指针（单位：V）
 * @return esp_err_t 错误码（ESP_OK表示成功）
 */
esp_err_t ads1115_read_voltage(ads1115_dev_t *dev, float *voltage);

/**
 * @brief  从ADS1115寄存器读取数据
 * @param  addr: 设备I2C地址
 * @param  reg: 寄存器地址
 * @param  data: 存储读取数据的指针（16位）
 * @return esp_err_t 错误码
 */
 esp_err_t ads1115_i2c_read_reg(uint8_t addr, uint8_t reg, uint16_t *data);

#endif  // __ADS1115_H


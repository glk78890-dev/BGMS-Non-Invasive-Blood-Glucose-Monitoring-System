#ifndef __OLED_H
#define __OLED_H

#include <stdio.h>
#include "esp_log.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define I2C_OLED_MASTER_SCL_IO           GPIO_NUM_4   //可以更改任意GPIO
#define I2C_OLED_MASTER_SDA_IO           GPIO_NUM_5
#define I2C_OLED_MASTER_NUM              1
#define I2C_OLED_MASTER_FREQ_HZ          400000
#define I2C_MASTER_TX_BUF_DISABLE   0
#define I2C_MASTER_RX_BUF_DISABLE   0
#define I2C_MASTER_TIMEOUT_MS       1000

#define OLED_ADDR   0x3C
#define OLED_CMD    0
#define OLED_DATA   1

// 声明为static，与实现保持一致
 esp_err_t OLED_WR_Byte( uint8_t data,uint8_t cmd);
 esp_err_t i2c_OLED_master_init(void);

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Set_Pos(uint8_t x, uint8_t y);
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t sizey);
void OLED_Display_On(void);
void OLED_Display_Off(void);
void OLED_DrawBMP(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[]);
void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t no, uint8_t sizey);
void OLED_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t sizey);
uint32_t oled_pow(uint8_t m, uint8_t n);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t sizey);
void OLED_ShowSignedNum(uint8_t x, uint8_t y, int32_t num, uint8_t len, uint8_t sizey);




extern uint8_t mage[];



#endif



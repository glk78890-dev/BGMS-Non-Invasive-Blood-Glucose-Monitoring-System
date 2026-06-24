#ifndef _KEY_H
#define _KEY_H

#include "stdio.h"
#include "driver/gpio.h"

/* 按键引脚定义 */
#define KEY1_GPIO_PIN     GPIO_NUM_39
#define KEY2_GPIO_PIN     GPIO_NUM_40  
#define KEY3_GPIO_PIN     GPIO_NUM_41
#define KEY4_GPIO_PIN     GPIO_NUM_42

/* 按键值定义 */
typedef enum {
    KEY_NONE = 0,   /* 无按键按下 */
    KEY1_PRESS,     /* 按键1按下 */
    KEY2_PRESS,     /* 按键2按下 */
    KEY3_PRESS,     /* 按键3按下 */
    KEY4_PRESS,     /* 按键4按下 */
} KEY_VALUE;

/* 函数声明 */
void KEY_Init(void);
KEY_VALUE KEY_Scan(void);
uint8_t KEY1_Scan(void);
uint8_t KEY2_Scan(void);
uint8_t KEY3_Scan(void);
uint8_t KEY4_Scan(void);



//////////LED
/* 引脚定义 */
#define LED_GPIO_PIN    GPIO_NUM_38  /* LED连接的GPIO端口 */

/* 引脚的输出的电平状态 */
enum GPIO_OUTPUT_STATE
{
    PIN_RESET,
    PIN_SET
};

/* LED端口定义 */
#define LED(x)          do { x ?                                      \
                             gpio_set_level(LED_GPIO_PIN, PIN_SET) :  \
                             gpio_set_level(LED_GPIO_PIN, PIN_RESET); \
                        } while(0)  /* LED翻转 */

/* LED取反定义 */
#define LED_TOGGLE()    do { gpio_set_level(LED_GPIO_PIN, !gpio_get_level(LED_GPIO_PIN)); } while(0)  /* LED翻转 */

/* 函数声明*/
void led_init(void);    /* 初始化LED */


#endif
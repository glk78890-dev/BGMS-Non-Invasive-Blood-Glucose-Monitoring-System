#include "KEY.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void KEY_Init(void)
{
    gpio_config_t gpio_init_struct = {0};
    
    gpio_init_struct.intr_type = GPIO_INTR_DISABLE;
    gpio_init_struct.mode = GPIO_MODE_INPUT;
    gpio_init_struct.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_init_struct.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_init_struct.pin_bit_mask = (1ULL << KEY1_GPIO_PIN) | 
                                   (1ULL << KEY2_GPIO_PIN) |
                                   (1ULL << KEY3_GPIO_PIN) |
                                   (1ULL << KEY4_GPIO_PIN);
    gpio_config(&gpio_init_struct);
}

KEY_VALUE KEY_Scan(void)
{
    if(gpio_get_level(KEY1_GPIO_PIN) == 0)
    {
        vTaskDelay(2 / portTICK_PERIOD_MS);
        if(gpio_get_level(KEY1_GPIO_PIN) == 0)
        {
            while(gpio_get_level(KEY1_GPIO_PIN) == 0);
            vTaskDelay(2 / portTICK_PERIOD_MS);
            return KEY1_PRESS;
        }
    }
    
    if(gpio_get_level(KEY2_GPIO_PIN) == 0)
    {
        vTaskDelay(2 / portTICK_PERIOD_MS);
        if(gpio_get_level(KEY2_GPIO_PIN) == 0)
        {
            while(gpio_get_level(KEY2_GPIO_PIN) == 0);
            vTaskDelay(2 / portTICK_PERIOD_MS);
            return KEY2_PRESS;
        }
    }
    
    if(gpio_get_level(KEY3_GPIO_PIN) == 0)
    {
        vTaskDelay(2 / portTICK_PERIOD_MS);
        if(gpio_get_level(KEY3_GPIO_PIN) == 0)
        {
            while(gpio_get_level(KEY3_GPIO_PIN) == 0);
            vTaskDelay(2 / portTICK_PERIOD_MS);
            return KEY3_PRESS;
        }
    }
    
    if(gpio_get_level(KEY4_GPIO_PIN) == 0)
    {
        vTaskDelay(2 / portTICK_PERIOD_MS);
        if(gpio_get_level(KEY4_GPIO_PIN) == 0)
        {
            while(gpio_get_level(KEY4_GPIO_PIN) == 0);
            vTaskDelay(2 / portTICK_PERIOD_MS);
            return KEY4_PRESS;
        }
    }
    
    return KEY_NONE;
}

uint8_t KEY1_Scan(void)
{
    if(gpio_get_level(KEY1_GPIO_PIN) == 0)
    {
        vTaskDelay(2 / portTICK_PERIOD_MS);
        if(gpio_get_level(KEY1_GPIO_PIN) == 0)
        {
            while(gpio_get_level(KEY1_GPIO_PIN) == 0);
            vTaskDelay(2 / portTICK_PERIOD_MS);
            return 1;
        }
    }
    return 0;
}

uint8_t KEY2_Scan(void)
{
    if(gpio_get_level(KEY2_GPIO_PIN) == 0)
    {
        vTaskDelay(2 / portTICK_PERIOD_MS);
        if(gpio_get_level(KEY2_GPIO_PIN) == 0)
        {
            while(gpio_get_level(KEY2_GPIO_PIN) == 0);
            vTaskDelay(2 / portTICK_PERIOD_MS);
            return 1;
        }
    }
    return 0;
}

uint8_t KEY3_Scan(void)
{
    if(gpio_get_level(KEY3_GPIO_PIN) == 0)
    {
        vTaskDelay(2 / portTICK_PERIOD_MS);
        if(gpio_get_level(KEY3_GPIO_PIN) == 0)
        {
            while(gpio_get_level(KEY3_GPIO_PIN) == 0);
            vTaskDelay(2 / portTICK_PERIOD_MS);
            return 1;
        }
    }
    return 0;
}

uint8_t KEY4_Scan(void)
{
    if(gpio_get_level(KEY4_GPIO_PIN) == 0)
    {
        vTaskDelay(2 / portTICK_PERIOD_MS);
        if(gpio_get_level(KEY4_GPIO_PIN) == 0)
        {
            while(gpio_get_level(KEY4_GPIO_PIN) == 0);
            vTaskDelay(2 / portTICK_PERIOD_MS);
            return 1;
        }
    }
    return 0;
}






// 其他函数实现...


/**
 * @brief       初始化LED
 * @param       无
 * @retval      无
 */
void led_init(void)
{
    gpio_config_t gpio_init_struct = {0};

    gpio_init_struct.intr_type = GPIO_INTR_DISABLE;         /* 失能引脚中断 */
    gpio_init_struct.mode = GPIO_MODE_INPUT_OUTPUT;         /* 输入输出模式 */
    gpio_init_struct.pull_up_en = GPIO_PULLUP_ENABLE;       /* 使能上拉 */
    gpio_init_struct.pull_down_en = GPIO_PULLDOWN_DISABLE;  /* 失能下拉 */
    gpio_init_struct.pin_bit_mask = 1ull << LED_GPIO_PIN;   /* 设置的引脚的位掩码 */
    gpio_config(&gpio_init_struct);                         /* 配置GPIO */

    LED(1);                                                 /* 关闭LED */
}
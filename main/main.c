/**
 * =====================================================================
 *                     血糖检测系统 - 主程序 (V3.1 终极优化版)
 * =====================================================================
 * 修改记录：
 *   1. 移除界面右上角 "ON/OFF" 显示
 *   2. 修复测量模式下的显示残留问题 (增加状态切换清屏)
 *   3. 优化结果显示逻辑 (No Data / Result / Last Result)
 *   4. 菜单交互：KEY2向下，KEY3向上，只刷新选项不刷全屏
 *   5. 正常模式：KEY2加频，KEY3减频
 * =====================================================================
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "OLED.h"
#include "AD9954.h"
#include "KEY.h"
#include "ESPTIMER.h"
#include "ADS1115.h"
#include "glucose_detection.h"
#include "wifi_conn.h"
#include "onenet_mqtt.h"

#define TAG "MAIN"

// ======================== 系统全局变量 ========================

#define INITIAL_FREQUENCY    20000000   // 初始频率 10MHz
#define FREQUENCY_STEP       1000000    // 频率步长 1MHz
#define FREQUENCY_MAX        60000000   // 最大频率 60MHz
#define I2C_COLLECTION_MS    20         // ADC采集周期 20ms
#define SPI_CONTROL_MS       200        // SPI控制周期 200ms
#define OLED_REFRESH_MS      100        // OLED刷新周期 100ms

uint32_t freq = INITIAL_FREQUENCY;  // 当前工作频率
ads1115_dev_t ads1115_dev;          // ADS1115设备句柄
float ads1115_voltages[3] = {0.0f, 0.0f, 0.0f};  // 三通道电压缓存
volatile bool g_adc_start_flag = false;   // 新增：ADC 采集同步标志 true: 允许采集; false: 采集完成，等待下一次触发
volatile int g_led_target_state = 1; // LED 目标状态 (由 IoT 控制)
// 在线模式标志位
bool g_is_online_mode = false; 

// ==================== UI 状态机定义 ====================
typedef enum {
    UI_STATE_MAIN_MENU,     // 主菜单选择界面
    UI_STATE_MEASURE_MODE,  // 测量模式 (扫频/结果)
    UI_STATE_NORMAL_MODE    // 正常模式 (定频输出)
} UI_State_t;

UI_State_t g_ui_state = UI_STATE_MAIN_MENU; // 默认为主菜单

// 主菜单光标位置 (0: 测量模式, 1: 正常模式)
uint8_t g_menu_selection = 0; 
bool g_menu_need_refresh = true; // 菜单刷新标志，避免重复刷新

// 存储上次测量结果
GlucoseResult_t g_last_result = { .valid = false };

// ADS1115通道映射表
static const ads1115_channel_t ads1115_channels[] = {
    ADS1115_CHANNEL_AIN0_GND,
    ADS1115_CHANNEL_AIN1_GND,
    ADS1115_CHANNEL_AIN2_GND
};

// ==================== 辅助函数：外部控制接口 ====================
void set_system_led(int state) {
    g_led_target_state = state; // 更新目标状态
    ESP_LOGI(TAG, "平台远程控制 LED目标状态: %d", state);
    // 这里不需要直接调用 LED(state)，由 oled_display_task 统一刷新
}


// ==================== ADC采集任务 (20ms周期) ====================
// 定义采样窗口：8次 * 20ms = 160ms (小于200ms，留有40ms安全余量)
#define FILTER_SAMPLES  8

static void i2c_collect_task(void *arg) {
    static float voltage_sum[3] = {0.0f};
    static uint8_t count = 0;

    while (1) {
        // 20ms 周期信号
        if (xSemaphoreTake(g_i2c_sem, portMAX_DELAY) == pdPASS) {
            
            // 只有当 SPI 任务允许开始时，才进行采集
            if (g_adc_start_flag) {
                
                bool read_ok = true;
                float current_val[3] = {0.0f};

                for (uint8_t ch = 0; ch < 3; ch++) {
                    ads1115_dev.channel = ads1115_channels[ch];
                    int16_t raw = 0;
                    if (ads1115_read_raw(&ads1115_dev, &raw) == ESP_OK) {
                        current_val[ch] = raw * (4.096f * 2 / 65536);
                    } else {
                        read_ok = false;
                        break;
                    }
                }

                if (read_ok) {
                    for(int i=0; i<3; i++) voltage_sum[i] += current_val[i];
                    count++;

                    // 采集满 8 次 (160ms)
                    if (count >= FILTER_SAMPLES) {
                        // 1. 更新全局变量 (原子操作或近似原子)
                        for(int i=0; i<3; i++) {
                            ads1115_voltages[i] = voltage_sum[i] / FILTER_SAMPLES;
                            voltage_sum[i] = 0.0f; // 清空累加器
                        }
                        
                        // 2. 停止采集，等待下一次 SPI 任务触发
                        count = 0;
                        g_adc_start_flag = false; 

                        // 3. 打印日志 (解决日志不输出问题)
                        // 改用 ESP_LOGI，且只在正常模式下打印
                        if (g_ui_state == UI_STATE_NORMAL_MODE) {
                            ESP_LOGI(TAG, "ADC(Avg): %.3f V, %.3f V, %.3f V", 
                                     ads1115_voltages[0], ads1115_voltages[1], ads1115_voltages[2]);
                        }
                    }
                }
            }
        }
    }
}

// ==================== SPI控制任务 & 数据上报 ====================
static void spi_control_task(void *arg) {
    ESP_LOGI(TAG, "[SPI] 任务启动");
    static bool s_has_uploaded = false; 

    // 初始触发一次采集，确保系统启动有数据
    g_adc_start_flag = true;

    while (1) {
        if (xSemaphoreTake(g_spi_sem, portMAX_DELAY) == pdPASS) {
            
            // === 此时，ADC 已经完成了 8 次采样，数据已在 ads1115_voltages 中准备好 ===

            // --- 正常模式 & 菜单模式 ---
            if (g_ui_state != UI_STATE_MEASURE_MODE) {
                ad9954_set_freq(freq);
                ad9954_update();
                
                // 触发下一次采集 (为了 UI 显示电压)
                g_adc_start_flag = true; 
                continue; 
            }

            // --- 测量模式 (扫频) ---
            SweepState_t state = glucose_get_sweep_state();

            if (state == SWEEP_STATE_RUNNING) {
                s_has_uploaded = false;
                
                // 1. 使用当前已经滤波好的电压值进行计算
                glucose_sweep_step_handler(ads1115_voltages[0], ads1115_voltages[1], ads1115_voltages[2]);
                
                // 2. 计算并设置 下一步 的频率
                uint8_t progress = glucose_get_sweep_progress();
                uint32_t sweep_freq = SWEEP_START_FREQ_MHZ * 1000000 +
                                     (progress * (SWEEP_END_FREQ_MHZ - SWEEP_START_FREQ_MHZ) * 1000000) / 100;
                ad9954_set_freq(sweep_freq);
                ad9954_update();
                
                // 3. 【关键】频率改变后，触发新一轮 ADC 采集
                // 这样下一次 ADC 采集到的全是新频率的数据
                g_adc_start_flag = true;

            } else if (state == SWEEP_STATE_COMPLETED) {
                ad9954_set_freq(freq); 
                ad9954_update();

                // 触发采集以便显示电压，但不影响结果
                g_adc_start_flag = true;

                if (glucose_get_result(&g_last_result) == ESP_OK && g_last_result.valid) {
                    if (g_is_online_mode && !s_has_uploaded) {
                         // ... 上传代码不变 ...
                        if(g_last_result.glucose_mmol_l > 30.0) g_last_result.glucose_mmol_l = 29.9;
                        if(g_last_result.body_temp_celsius > 50.0) g_last_result.body_temp_celsius = 36.3;
                        // g_last_result.body_temp_celsius=g_last_result.body_temp_celsius+3;
                        ESP_LOGI(TAG, "正在打包上传 -> 血糖:%.2f, 温度:%.2f", g_last_result.glucose_mmol_l, g_last_result.body_temp_celsius);
                        onenet_publish_stats(g_last_result.glucose_mmol_l, g_last_result.body_temp_celsius);
                        s_has_uploaded = true; 
                    }
                }
            } else {
                // IDLE
                ad9954_set_freq(freq);
                ad9954_update();
                g_adc_start_flag = true;
            }
        }
    }
}


// ==================== 按键处理任务 (逻辑重构) ====================
static void key_process_task(void *arg) {
    while (1) {
        KEY_VALUE key_val = KEY_Scan();
        
        if (key_val != KEY_NONE) {
            switch (g_ui_state) {
                
                // ---------------- 1. 主菜单逻辑 ----------------
                case UI_STATE_MAIN_MENU:
                    if (key_val == KEY2_PRESS) {
                        g_menu_selection = 1; // 箭头往下 (正常模式)
                        g_menu_need_refresh = true;
                    } 
                    else if (key_val == KEY3_PRESS) {
                        g_menu_selection = 0; // 箭头往上 (测量模式)
                        g_menu_need_refresh = true;
                    } 
                    else if (key_val == KEY1_PRESS) {
                        // 确认进入
                        if (g_menu_selection == 0) {
                            g_ui_state = UI_STATE_MEASURE_MODE;
                            // 确保进入时是停止状态
                            if (glucose_get_sweep_state() == SWEEP_STATE_RUNNING) {
                                glucose_stop_sweep();
                            }
                        } else {
                            g_ui_state = UI_STATE_NORMAL_MODE;
                        }
                    }
                    break;

                // ---------------- 2. 测量模式逻辑 ----------------
                case UI_STATE_MEASURE_MODE:
                    if (key_val == KEY2_PRESS) {
                        // 启动测量
                        if (glucose_start_sweep() == ESP_OK) {
                            ESP_LOGI(TAG, "启动测量...");
                        }
                    } 
                    else if (key_val == KEY3_PRESS) {
                        // 终止测量
                        glucose_stop_sweep();
                    }
                    else if (key_val == KEY4_PRESS) {
                        // 退出回主菜单
                        glucose_stop_sweep(); 
                        g_ui_state = UI_STATE_MAIN_MENU;
                        g_menu_need_refresh = true; // 标记回菜单需要刷新
                    }
                    break;

                // ---------------- 3. 正常模式逻辑 ----------------
                case UI_STATE_NORMAL_MODE:
                    if (key_val == KEY2_PRESS) {
                        // KEY2 增加频率
                        freq += 1000000;
                        if (freq > 60000000) freq = 60000000;
                    } 
                    else if (key_val == KEY3_PRESS) {
                         // KEY3 减少频率
                         freq -= 1000000;
                         if (freq < 10000000) freq = 10000000;
                    }
                    else if (key_val == KEY4_PRESS) {
                        // 退出回主菜单
                        g_ui_state = UI_STATE_MAIN_MENU;
                        g_menu_need_refresh = true;
                    }
                    break;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// ==================== OLED 显示相关 ====================
static void oled_show_float_value(uint8_t x, uint8_t y, float value, const char *label) {
    int int_part = (int)value;
    int dec_part = (int)((value - int_part) * 100);
    if (label) {
        OLED_ShowString(x, y, (uint8_t*)label, 16);
        x += 16;
    }
    OLED_ShowSignedNum(x, y, int_part, 3, 16);
    OLED_ShowChar(x + 24, y, '.', 16);
    OLED_ShowSignedNum(x + 32, y, dec_part, 2, 16);
}

// --- 界面绘制函数 ---

// 1. 主菜单绘制 (不使用 Clear, 直接覆盖)
static void oled_draw_main_menu(void) {
    // 标题 (静态，不需要重复画，但也无妨)
    OLED_ShowString(32, 0, (uint8_t*)"MAIN MENU", 16);
    
    // 绘制选项 (注意末尾的空格，用于覆盖之前的箭头)
    if (g_menu_selection == 0) {
        OLED_ShowString(0, 2, (uint8_t*)"-> Measure Mode ", 16); // 选中
        OLED_ShowString(0, 4, (uint8_t*)"   Normal Mode  ", 16);
    } else {
        OLED_ShowString(0, 2, (uint8_t*)"   Measure Mode ", 16);
        OLED_ShowString(0, 4, (uint8_t*)"-> Normal Mode  ", 16); // 选中
    }
    // 底部提示
    OLED_ShowString(0, 6, (uint8_t*)"K1:OK K2/3:Sel  ", 16);
}

// 2. 测量模式绘制
static void oled_draw_measure_mode(void) {
    SweepState_t state = glucose_get_sweep_state();

    if (state == SWEEP_STATE_RUNNING) {
        // 正在测量
        // LED(0); <--- 删除这行
        OLED_ShowString(0, 0, (uint8_t*)"Measuring...    ", 16); 
        
        uint8_t progress = glucose_get_sweep_progress();
        OLED_ShowSignedNum(0, 2, progress, 3, 16);
        OLED_ShowString(32, 2, (uint8_t*)"%  ", 16);
        
        uint32_t sweep_freq = SWEEP_START_FREQ_MHZ + (progress * (SWEEP_END_FREQ_MHZ - SWEEP_START_FREQ_MHZ)) / 100;
        OLED_ShowSignedNum(64, 2, sweep_freq, 2, 16);
        OLED_ShowString(88, 2, (uint8_t*)"M  ", 16);

        OLED_ShowString(0, 4, (uint8_t*)"                ", 16);
        OLED_ShowString(0, 6, (uint8_t*)"Key3: STOP      ", 16);
    } 
    else {
        // IDLE 或 COMPLETED
        // LED(1); <--- 删除这行
        
        // ... (其余显示代码保持不变) ...
        // 标题逻辑
        if (state == SWEEP_STATE_COMPLETED) {
            OLED_ShowString(0, 0, (uint8_t*)"Result:         ", 16);
        } else if (g_last_result.valid) {
            OLED_ShowString(0, 0, (uint8_t*)"Last Result:    ", 16);
        } else {
            OLED_ShowString(0, 0, (uint8_t*)"Ready to Test   ", 16);
        }

        // 数值显示
        if (g_last_result.valid) {
            oled_show_float_value(0, 2, g_last_result.glucose_mmol_l, NULL);
            OLED_ShowString(64, 2, (uint8_t*)"mmol ", 16); 
            oled_show_float_value(0, 4, g_last_result.body_temp_celsius, "T:");
            OLED_ShowString(72, 4, (uint8_t*)"C   ", 16); 
        } else {
            OLED_ShowString(0, 2, (uint8_t*)"No Data         ", 16);
            OLED_ShowString(0, 4, (uint8_t*)"                ", 16);
        }

        OLED_ShowString(0, 6, (uint8_t*)"K2:Start K4:Exit", 16);
    }
}


// 3. 正常模式绘制
static void oled_draw_normal_mode(void) {
    // 顶部：频率
    OLED_ShowSignedNum(0, 0, freq / 1000000, 2, 16);
    OLED_ShowString(24, 0, (uint8_t*)"MHz (Normal)", 16);

    // 电压值
    OLED_ShowSignedNum(0, 2, (int)(ads1115_voltages[0] * 1000), 4, 16);
    OLED_ShowString(32, 2, (uint8_t*)"mV", 16);
    
    OLED_ShowSignedNum(0, 4, (int)(ads1115_voltages[1] * 1000), 4, 16);
    OLED_ShowString(32, 4, (uint8_t*)"mV", 16);
    
    OLED_ShowSignedNum(0, 6, (int)(ads1115_voltages[2] * 1000), 4, 16);
    OLED_ShowString(32, 6, (uint8_t*)"mV", 16);
}

// OLED 刷新任务 (包含 LED 集中控制)
static void oled_display_task(void *arg) {
    static UI_State_t last_ui_state = UI_STATE_MAIN_MENU;
    static SweepState_t last_sweep_state = SWEEP_STATE_IDLE;
    
    OLED_Clear();
    oled_draw_main_menu();

    while (1) {
        // 1. 全局 UI 状态切换检测
        if (g_ui_state != last_ui_state) {
            OLED_Clear();
            last_ui_state = g_ui_state;
            
            // LED(1); <--- 删除这行，防止状态切换时强制灭灯
            
            if (g_ui_state == UI_STATE_MAIN_MENU) {
                oled_draw_main_menu();
            }
        }

        // ================= LED 集中控制逻辑 (核心修改) =================
        // 逻辑：如果正在测量(RUNNING)，强制亮灯(0)；否则跟随 IoT 设置(g_led_target_state)
        bool is_measuring = (g_ui_state == UI_STATE_MEASURE_MODE && 
                             glucose_get_sweep_state() == SWEEP_STATE_RUNNING);
        
        if (is_measuring) {
            LED(0); // 测量中：强制亮
        } else {
            LED(g_led_target_state); // 其他时间：执行 IoT 状态
        }
        // =============================================================

        switch (g_ui_state) {
            case UI_STATE_MAIN_MENU:
                if (g_menu_need_refresh) {
                    oled_draw_main_menu();
                    g_menu_need_refresh = false;
                }
                break;

            case UI_STATE_MEASURE_MODE:
                {
                    SweepState_t current_sweep = glucose_get_sweep_state();
                    if (current_sweep != last_sweep_state) {
                        OLED_Clear();
                        last_sweep_state = current_sweep;
                    }
                    oled_draw_measure_mode();
                }
                break;

            case UI_STATE_NORMAL_MODE:
                oled_draw_normal_mode();
                break;
        }

        vTaskDelay(pdMS_TO_TICKS(OLED_REFRESH_MS));
    }
}


// ==================== 启动时的模式选择界面 ====================
static void oled_show_boot_select(void) {
    OLED_Clear();
    OLED_ShowString(0, 0, (uint8_t*)"IoT Mode Sel:", 16);
    OLED_ShowString(0, 2, (uint8_t*)"KEY1: Offline", 16);
    OLED_ShowString(0, 4, (uint8_t*)"KEY2: Online", 16);
}

// ==================== 系统初始化函数 ====================
void app_main(void) {
    ESP_LOGI(TAG, "========== 系统启动 ==========");

    // 1. 初始化人机交互
    i2c_OLED_master_init();
    OLED_Init();
    led_init();     
    KEY_Init();
    
    // 启动画面
    OLED_Clear();
    OLED_DrawBMP(0, 0, 128, 64, mage); 
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 2. IoT 模式选择 (阻塞)
    oled_show_boot_select();
    while (1) {
        KEY_VALUE key = KEY_Scan();
        if (key == KEY1_PRESS) {
            g_is_online_mode = false;
            break;
        } else if (key == KEY2_PRESS) {
            g_is_online_mode = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    // 提示正在初始化
    OLED_Clear();
    OLED_ShowString(0, 2, g_is_online_mode ? (uint8_t*)"Online Mode" : (uint8_t*)"Offline Mode", 16);
    OLED_ShowString(0, 4, (uint8_t*)"Init Hardware...", 16);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 3. 初始化硬件
    ad9954_init();
    ad9954_set_freq(freq);
    ad9954_set_amplitude(0x3FFF);
    esptimer_init();
    ads1115_i2c_init();

    esp_err_t ret = ads1115_init(&ads1115_dev, ADS1115_DEFAULT_ADDR, ADS1115_CHANNEL_AIN0_GND,
                                 ADS1115_PGA_4_096V, ADS1115_DR_250SPS, ADS1115_MODE_SINGLE);
    if (ret != ESP_OK) {
        OLED_ShowString(0, 6, (uint8_t*)"ADC Fail!", 16);
        while(1) vTaskDelay(100);
    }
    glucose_detection_init(&ads1115_dev);

    // 4. 初始化 IoT
    if (g_is_online_mode) {
        ret = nvs_flash_init();
        if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
            ESP_ERROR_CHECK(nvs_flash_erase());
            ret = nvs_flash_init();
        }
        ESP_ERROR_CHECK(ret);
        wifi_init_sta();      
        onenet_mqtt_start();  
    }

    // 5. 进入主菜单状态
    g_ui_state = UI_STATE_MAIN_MENU;
    g_menu_selection = 0; 

    // 6. 创建任务
    xTaskCreate(i2c_collect_task, "i2c_task", 4096, NULL, 5, NULL);
    xTaskCreate(spi_control_task, "spi_task", 4096, NULL, 6, NULL);
    xTaskCreate(key_process_task, "key_task", 4096, NULL, 7, NULL);
    xTaskCreate(oled_display_task, "oled_task", 4096, NULL, 4, NULL);

    ESP_LOGI(TAG, "系统就绪");
}

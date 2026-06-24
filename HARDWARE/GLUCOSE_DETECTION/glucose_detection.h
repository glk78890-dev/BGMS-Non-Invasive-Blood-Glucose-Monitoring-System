#ifndef __GLUCOSE_DETECTION_H
#define __GLUCOSE_DETECTION_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "ADS1115.h"

// ========================== 系统参数配置 ==========================
#define SWEEP_START_FREQ_MHZ    10      // 扫频起始频率 10MHz
#define SWEEP_END_FREQ_MHZ      60      // 扫频结束频率 60MHz
#define SWEEP_STEP_FREQ_MHZ     1       // 扫频步进 1MHz
#define SWEEP_INTERVAL_MS       200     // 每个频率点采样间隔 200ms

#define SAMPLE_RESISTANCE_OHM   0.5f    // 采样电阻 0.5Ω
#define INDUCTOR_VALUE_UH       0.1f    // 并联电感值 0.1μH (两个1μH并联)

// AD8302 输出电压参数（根据你的实际电路）
#define AD8302_VMAG_CENTER_V    0.9f    // VMAG 中心电压（对应 0dB）
#define AD8302_VMAG_RANGE_DB    30.0f   // VMAG 满量程范围（±30dB）
#define AD8302_VMAG_RANGE_V     0.9f    // VMAG 电压范围（0.9V）

#define AD8302_VPHS_CENTER_V    0.9f    // VPHS 中心电压（对应 ±90°）
#define AD8302_VPHS_0_DEG_V     1.8f    // VPHS 对应 0° 的电压

// 热敏电阻参数
#define THERMISTOR_R_FIXED_OHM  10000.0f    // 固定电阻 10kΩ
#define THERMISTOR_VCC_V        4.5f        // 供电电压 5V

// ========================== 数据结构定义 ==========================

/**
 * @brief 单个频率点的扫频数据
 */
typedef struct {
    uint32_t freq_hz;           // 频率点（Hz）
    float vmag_raw_v;           // VMAG 原始电压（V）
    float vphs_raw_v;           // VPHS 原始电压（V）
    float magnitude_ratio_db;   // 幅值比（dB）
    float phase_diff_deg;       // 相位差（度）
    float impedance_ohm;        // 阻抗模值（Ω）
} FreqSweepData_t;

/**
 * @brief 血糖检测结果结构体
 */
typedef struct {
    float body_temp_celsius;        // x₁: 体表温度（℃）
    float resonance_impedance_ohm;  // x₂: 谐振点阻抗模值（Ω）
    float resonance_freq_mhz;       // x₃: 谐振点频率（MHz）
    float equiv_capacitance_pf;     // x₄: 等效电容（pF）
    float phase_41mhz_deg;          // x₅: 41MHz 相位差（deg）
    float impedance_22mhz_ohm;      // x₆: 22MHz 阻抗模值（Ω）
    float glucose_mmol_l;           // 预测血糖值（mmol/L）
    bool valid;                     // 数据有效性标志
} GlucoseResult_t;

/**
 * @brief 扫频状态枚举
 */
typedef enum {
    SWEEP_STATE_IDLE = 0,       // 空闲状态
    SWEEP_STATE_RUNNING,        // 扫频进行中
    SWEEP_STATE_COMPLETED,      // 扫频完成
    SWEEP_STATE_ERROR           // 错误状态
} SweepState_t;

// ========================== 函数声明 ==========================

/**
 * @brief  初始化血糖检测模块
 * @return esp_err_t 错误码
 */
esp_err_t glucose_detection_init(ads1115_dev_t *ads_dev);

/**
 * @brief  启动扫频检测（由按键2触发）
 * @return esp_err_t 错误码
 */
esp_err_t glucose_start_sweep(void);

/**
 * @brief  停止扫频检测
 * @return esp_err_t 错误码
 */
esp_err_t glucose_stop_sweep(void);

/**
 * @brief  获取当前扫频状态
 * @return SweepState_t 扫频状态
 */
SweepState_t glucose_get_sweep_state(void);

/**
 * @brief  获取扫频进度（百分比）
 * @return uint8_t 进度（0~100）
 */
uint8_t glucose_get_sweep_progress(void);

/**
 * @brief  获取血糖检测结果
 * @param  result: 结果存储指针
 * @return esp_err_t 错误码
 */
esp_err_t glucose_get_result(GlucoseResult_t *result);

/**
 * @brief  AD8302 电压转换为幅值比（dB）
 * @param  vmag_v: VMAG 原始电压（V）
 * @return float 幅值比（dB）
 */
float ad8302_voltage_to_magnitude_db(float vmag_v);

/**
 * @brief  AD8302 电压转换为相位差（度）
 * @param  vphs_v: VPHS 原始电压（V）
 * @return float 相位差（度，范围 -180° ~ +180°）
 */
float ad8302_voltage_to_phase_deg(float vphs_v);

/**
 * @brief  幅值比（dB）转换为阻抗模值（Ω）
 * @param  magnitude_db: 幅值比（dB）
 * @return float 阻抗模值（Ω）
 */
float magnitude_db_to_impedance_ohm(float magnitude_db);

/**
 * @brief  热敏电阻电压转换为温度（℃）
 * @param  adc_voltage_v: ADC 测量电压（V）
 * @return float 体表温度（℃）
 */
float thermistor_voltage_to_temperature(float adc_voltage_v);

/**
 * @brief  根据谐振点频率计算等效电容（pF）
 * @param  resonance_freq_hz: 谐振频率（Hz）
 * @return float 等效电容（pF）
 */
float calculate_equiv_capacitance_pf(float resonance_freq_hz);

/**
 * @brief  血糖值计算（线性回归模型）
 * @param  result: 包含所有输入参数的结果结构体
 * @return float 血糖值（mmol/L）
 */
float calculate_glucose_value(const GlucoseResult_t *result);
// 扫频步进处理函数声明
void glucose_sweep_step_handler(float ain0_v, float ain1_v, float ain2_v);

#endif  // __GLUCOSE_DETECTION_H

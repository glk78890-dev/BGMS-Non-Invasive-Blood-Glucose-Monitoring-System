#include "ADS1115.h"

// 日志标签（调试用）
static const char *TAG = "ADS1115";

/**
 * @brief  I2C写数据到ADS1115寄存器
 * @param  addr: 设备I2C地址
 * @param  reg: 寄存器地址
 * @param  data: 要写入的数据（16位）
 * @return esp_err_t 错误码
 */
static esp_err_t ads1115_i2c_write_reg(uint8_t addr, uint8_t reg, uint16_t data) {
    uint8_t buf[3];
    buf[0] = reg;                      // 寄存器地址
    buf[1] = (data >> 8) & 0xFF;       // 数据高位字节
    buf[2] = data & 0xFF;              // 数据低位字节

    // I2C传输配置
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);  // 写地址
    i2c_master_write_byte(cmd, buf[0], true);                          // 寄存器地址
    i2c_master_write_byte(cmd, buf[1], true);                          // 高位数据
    i2c_master_write_byte(cmd, buf[2], true);                          // 低位数据
    i2c_master_stop(cmd);

    // 执行I2C传输
    esp_err_t ret = i2c_master_cmd_begin(ADS1115_I2C_PORT, cmd, ADS1115_I2C_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    return ret;
}

/**
 * @brief  从ADS1115寄存器读取数据
 * @param  addr: 设备I2C地址
 * @param  reg: 寄存器地址
 * @param  data: 存储读取数据的指针（16位）
 * @return esp_err_t 错误码
 */
 esp_err_t ads1115_i2c_read_reg(uint8_t addr, uint8_t reg, uint16_t *data) {
    uint8_t buf[2];

    // 第一步：发送要读取的寄存器地址
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(ADS1115_I2C_PORT, cmd, ADS1115_I2C_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C write reg failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 第二步：读取寄存器数据（16位）
    cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_READ, true);   // 读地址
    i2c_master_read_byte(cmd, &buf[0], I2C_MASTER_ACK);               // 读取高位字节（ACK）
    i2c_master_read_byte(cmd, &buf[1], I2C_MASTER_NACK);              // 读取低位字节（NACK）
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(ADS1115_I2C_PORT, cmd, ADS1115_I2C_TIMEOUT_MS / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C read reg failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 组合16位数据（高位在前，低位在后）
    *data = (buf[0] << 8) | buf[1];
    return ESP_OK;
}

/**
 * @brief  生成ADS1115配置寄存器的值
 * @param  dev: ADS1115设备结构体指针
 * @return uint16_t 配置寄存器值
 */
static uint16_t ads1115_gen_config(ads1115_dev_t *dev) {
    uint16_t config = 0x0000;

    // 15位：OS位（运行状态）- 单次模式下启动转换，连续模式下无意义
    config |= (dev->mode == ADS1115_MODE_SINGLE) ? 0x8000 : 0x0000;

    // 14-12位：MUX位（通道选择）
    config |= ((uint16_t)dev->channel << 12);

    // 11-9位：PGA位（增益选择）
    config |= ((uint16_t)dev->pga << 9);

    // 8位：MODE位（转换模式）
    config |= ((uint16_t)dev->mode << 8);

    // 7-5位：DR位（数据速率）
    config |= ((uint16_t)dev->data_rate << 5);

    // 4位：COMP_MODE位（比较器模式）- 默认传统模式（0）
    config |= 0x0000;

    // 3位：COMP_POL位（比较器极性）- 默认低电平有效（0）
    config |= 0x0000;

    // 2位：COMP_LAT位（比较器锁存）- 默认非锁存（0）
    config |= 0x0000;

    // 1-0位：COMP_QUE位（比较器队列）- 默认禁用比较器（11）
    config |= 0x0003;

    return config;
}

/**
 * @brief  I2C总线初始化（用于ADS1115通信）
 */
esp_err_t ads1115_i2c_init(void) {
    i2c_config_t i2c_config = {
        .mode = I2C_MODE_MASTER,                  // 主机模式
        .sda_io_num = ADS1115_I2C_SDA_PIN,       // SDA引脚
        .sda_pullup_en = GPIO_PULLUP_ENABLE,      // 启用SDA上拉
        .scl_io_num = ADS1115_I2C_SCL_PIN,       // SCL引脚
        .scl_pullup_en = GPIO_PULLUP_ENABLE,      // 启用SCL上拉
        .master.clk_speed = ADS1115_I2C_FREQ_HZ   // 通信频率
    };

    // 配置I2C总线
    esp_err_t ret = i2c_param_config(ADS1115_I2C_PORT, &i2c_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C param config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 安装I2C驱动（0表示不使用DMA）
    ret = i2c_driver_install(ADS1115_I2C_PORT, i2c_config.mode, 0, 0, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C driver install failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "I2C init success (SDA:%d, SCL:%d, Freq:%dkHz)",
             ADS1115_I2C_SDA_PIN, ADS1115_I2C_SCL_PIN, ADS1115_I2C_FREQ_HZ / 1000);
    return ESP_OK;
}

/**
 * @brief  获取数据速率对应的毫秒数（辅助函数）
 */
static uint32_t ads1115_get_data_rate_ms(ads1115_data_rate_t data_rate) {
    switch (data_rate) {
        case ADS1115_DR_8SPS:    return 125;
        case ADS1115_DR_16SPS:   return 62;
        case ADS1115_DR_32SPS:   return 31;
        case ADS1115_DR_64SPS:   return 16;
        case ADS1115_DR_128SPS:  return 8;
        case ADS1115_DR_250SPS:  return 4;
        case ADS1115_DR_475SPS:  return 2;
        case ADS1115_DR_860SPS:  return 1;
        default:                 return 8;  // 默认128SPS
    }
}

/**
 * @brief  初始化ADS1115设备参数
 */
esp_err_t ads1115_init(ads1115_dev_t *dev, uint8_t addr, ads1115_channel_t channel,
                       ads1115_pga_t pga, ads1115_data_rate_t data_rate, ads1115_conversion_mode_t mode) {
    if (dev == NULL) {
        ESP_LOGE(TAG, "dev is NULL");
        return ESP_ERR_INVALID_ARG;
    }

    // 初始化设备参数
    dev->addr = addr;
    dev->channel = channel;
    dev->pga = pga;
    dev->data_rate = data_rate;
    dev->mode = mode;

    // 生成配置并写入配置寄存器
    uint16_t config = ads1115_gen_config(dev);
    esp_err_t ret = ads1115_i2c_write_reg(dev->addr, ADS1115_REG_CONFIG, config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Init config write failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 单次模式下，等待首次转换完成（根据数据速率计算最大等待时间）
        if (dev->mode == ADS1115_MODE_SINGLE) {
            uint32_t delay_ms = ads1115_get_data_rate_ms(dev->data_rate) + 1;  // 250SPS→4+1=5ms
            vTaskDelay(delay_ms / portTICK_PERIOD_MS);
        }

    ESP_LOGI(TAG, "ADS1115 init success (addr:0x%02X, channel:%d, pga:%d, mode:%d)",
             addr, channel, pga, mode);
    return ESP_OK;
}



/**
 * @brief  设置ADS1115的输入通道
 */
esp_err_t ads1115_set_channel(ads1115_dev_t *dev, ads1115_channel_t channel) {
    if (dev == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    dev->channel = channel;
    uint16_t config = ads1115_gen_config(dev);
    
    // 写入配置寄存器（启动转换）
    esp_err_t ret = ads1115_i2c_write_reg(dev->addr, ADS1115_REG_CONFIG, config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Set channel failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 单次模式：轮询等待转换完成
    if (dev->mode == ADS1115_MODE_SINGLE) {
        uint32_t timeout_ms = 100;  // 最大等待100ms
        uint32_t start_tick = xTaskGetTickCount();
        
        while (1) {
            uint16_t config_readback = 0;
            ret = ads1115_i2c_read_reg(dev->addr, ADS1115_REG_CONFIG, &config_readback);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Read config failed during conversion wait");
                return ret;
            }
            
            // 检查OS位（bit 15）：1=转换完成，0=转换中
            if (config_readback & 0x8000) {
                ESP_LOGI(TAG, "Channel %d conversion completed", channel);
                break;
            }
            
            // 超时检查
            if ((xTaskGetTickCount() - start_tick) * portTICK_PERIOD_MS > timeout_ms) {
                ESP_LOGE(TAG, "Conversion timeout for channel %d", channel);
                return ESP_ERR_TIMEOUT;
            }
            
            vTaskDelay(1 / portTICK_PERIOD_MS);  // 短暂延时1ms
        }
    }

    return ESP_OK;
}



/**
 * @brief  读取ADS1115的原始转换值
 */
esp_err_t ads1115_read_raw(ads1115_dev_t *dev, int16_t *raw_data) {
    if (dev == NULL || raw_data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    //  单次模式：启动新转换
    if (dev->mode == ADS1115_MODE_SINGLE) {
        uint16_t config = ads1115_gen_config(dev);
        esp_err_t ret = ads1115_i2c_write_reg(dev->addr, ADS1115_REG_CONFIG, config);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Start conversion failed: %s", esp_err_to_name(ret));
            return ret;
        }

        //  轮询等待转换完成
        uint32_t timeout_ms = 100;
        uint32_t start_tick = xTaskGetTickCount();
        
        while (1) {
            uint16_t config_readback = 0;
            ret = ads1115_i2c_read_reg(dev->addr, ADS1115_REG_CONFIG, &config_readback);
            if (ret != ESP_OK) {
                return ret;
            }
            
            if (config_readback & 0x8000) {  // OS=1，转换完成
                break;
            }
            
            if ((xTaskGetTickCount() - start_tick) * portTICK_PERIOD_MS > timeout_ms) {
                ESP_LOGE(TAG, "Conversion timeout");
                return ESP_ERR_TIMEOUT;
            }
            
            vTaskDelay(1 / portTICK_PERIOD_MS);
        }
    }

    // 读取转换结果
    uint16_t raw_u16 = 0;
    esp_err_t ret = ads1115_i2c_read_reg(dev->addr, ADS1115_REG_CONVERSION, &raw_u16);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Read raw failed: %s", esp_err_to_name(ret));
        return ret;
    }

    *raw_data = (int16_t)raw_u16;
    return ESP_OK;
}


/**
 * @brief  读取ADS1115的转换结果（转换为电压值）
 */
esp_err_t ads1115_read_voltage(ads1115_dev_t *dev, float *voltage) {
    if (dev == NULL || voltage == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    int16_t raw_data = 0;
    esp_err_t ret = ads1115_read_raw(dev, &raw_data);
    if (ret != ESP_OK) {
        return ret;
    }

    // 根据PGA计算LSB（最小量化单位），电压 = 原始值 * LSB
    float lsb = 0.0f;
    switch (dev->pga) {
        case ADS1115_PGA_6_144V: lsb = 6.144f * 2 / 65536; break;  // ±6.144V → 总范围12.288V
        case ADS1115_PGA_4_096V: lsb = 4.096f * 2 / 65536; break;
        case ADS1115_PGA_2_048V: lsb = 2.048f * 2 / 65536; break;
        case ADS1115_PGA_1_024V: lsb = 1.024f * 2 / 65536; break;
        case ADS1115_PGA_0_512V: lsb = 0.512f * 2 / 65536; break;
        case ADS1115_PGA_0_256V: lsb = 0.256f * 2 / 65536; break;
        default: lsb = 2.048f * 2 / 65536; break;  // 默认±2.048V
    }

    *voltage = raw_data * lsb;
    ESP_LOGD(TAG, "Voltage: %.4fV", *voltage);
    return ESP_OK;
}


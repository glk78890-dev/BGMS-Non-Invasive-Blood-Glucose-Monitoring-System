#include "ad9954.h"

/* -------------------- 引脚电平操作宏（简化代码） -------------------- */
#define AD9954_CS_SET()    gpio_set_level(AD9954_CS_PIN, 1)
#define AD9954_CS_CLR()    gpio_set_level(AD9954_CS_PIN, 0)
#define AD9954_SCLK_SET()  gpio_set_level(AD9954_SCLK_PIN, 1)
#define AD9954_SCLK_CLR()  gpio_set_level(AD9954_SCLK_PIN, 0)
#define AD9954_SDIO_SET()  gpio_set_level(AD9954_SDIO_PIN, 1)
#define AD9954_SDIO_CLR()  gpio_set_level(AD9954_SDIO_PIN, 0)
#define AD9954_OSK_SET()   gpio_set_level(AD9954_OSK_PIN, 1)
#define AD9954_OSK_CLR()   gpio_set_level(AD9954_OSK_PIN, 0)
#define PS0_SET()          gpio_set_level(PS0_PIN, 1)
#define PS0_CLR()          gpio_set_level(PS0_PIN, 0)
#define PS1_SET()          gpio_set_level(PS1_PIN, 1)
#define PS1_CLR()          gpio_set_level(PS1_PIN, 0)
#define IOUPDATE_SET()     gpio_set_level(IOUPDATE_PIN, 1)
#define IOUPDATE_CLR()     gpio_set_level(IOUPDATE_PIN, 0)
#define AD9954_RES_SET()   gpio_set_level(AD9954_RES_PIN, 1)
#define AD9954_RES_CLR()   gpio_set_level(AD9954_RES_PIN, 0)
#define AD9954_PWR_SET()   gpio_set_level(AD9954_PWR_PIN, 1)
#define AD9954_PWR_CLR()   gpio_set_level(AD9954_PWR_PIN, 0)
#define AD9954_SDO_GET()   gpio_get_level(AD9954_SDO_PIN)

/* -------------------- AD9954 参考时钟（需与硬件一致） -------------------- */
#define AD9954_FCLK_HZ  400000000.0  // 假设参考时钟为 400MHz，需根据硬件修改
#define FTW_COEFFICIENT (4294967296.0 / AD9954_FCLK_HZ) // 2^32 / 参考时钟


/* -------------------- GPIO 初始化 -------------------- */
void ad9954_gpio_init(void) {
    // 配置输出引脚
    gpio_set_direction(AD9954_CS_PIN,   GPIO_MODE_OUTPUT);
    gpio_set_direction(AD9954_SCLK_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(AD9954_SDIO_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(AD9954_OSK_PIN,  GPIO_MODE_OUTPUT);
    gpio_set_direction(PS0_PIN,         GPIO_MODE_OUTPUT);
    gpio_set_direction(PS1_PIN,         GPIO_MODE_OUTPUT);
    gpio_set_direction(IOUPDATE_PIN,    GPIO_MODE_OUTPUT);
    gpio_set_direction(AD9954_RES_PIN,  GPIO_MODE_OUTPUT);
    gpio_set_direction(AD9954_PWR_PIN,  GPIO_MODE_OUTPUT);
    gpio_set_direction(AD9954_IOSY_PIN, GPIO_MODE_OUTPUT);

    // 配置输入引脚
    gpio_set_direction(AD9954_SDO_PIN, GPIO_MODE_INPUT);

    // 初始电平（默认低或高，根据芯片需求）
    AD9954_CS_SET();
    AD9954_SCLK_CLR();
    AD9954_SDIO_CLR();
    AD9954_OSK_CLR();
    PS0_CLR();
    PS1_CLR();
    IOUPDATE_CLR();
    AD9954_RES_CLR();
    AD9954_PWR_CLR();
}


/* -------------------- AD9954 复位 -------------------- */
void ad9954_reset(void) {
    AD9954_CS_SET();
    AD9954_RES_CLR();
    vTaskDelay(pdMS_TO_TICKS(10));  // 复位低电平保持 10ms
    AD9954_RES_SET();
    vTaskDelay(pdMS_TO_TICKS(10));
    AD9954_RES_CLR();
    vTaskDelay(pdMS_TO_TICKS(10));
    AD9954_CS_CLR();
    AD9954_SCLK_CLR();
    PS0_CLR();
    PS1_CLR();
    IOUPDATE_CLR();
    AD9954_CS_SET();
}


/* -------------------- 向 AD9954 发送 1 字节 -------------------- */
void ad9954_send_byte(uint8_t dat) {
    for (uint8_t i = 0; i < 8; i++) {
        AD9954_SCLK_CLR();
        if (dat & 0x80) {
            AD9954_SDIO_SET();
        } else {
            AD9954_SDIO_CLR();
        }
        AD9954_SCLK_SET();
        dat <<= 1;
        esp_rom_delay_us(1);  // 小延时保证时序稳定
    }
}


/* -------------------- 从 AD9954 读取 1 字节 -------------------- */
uint8_t ad9954_read_byte(void) {
    uint8_t dat = 0;
    for (uint8_t i = 0; i < 8; i++) {
        AD9954_SCLK_CLR();
        esp_rom_delay_us(1);
        dat |= AD9954_SDO_GET();
        if (i < 7) {  // 最后一位无需左移，避免溢出
            dat <<= 1;
        }
        AD9954_SCLK_SET();
        esp_rom_delay_us(1);
    }
    return dat;
}


/* -------------------- 触发 AD9954 寄存器更新 -------------------- */
void ad9954_update(void) {
    IOUPDATE_CLR();
    esp_rom_delay_us(2);  // 保持低电平至少 2us
    IOUPDATE_SET();
    esp_rom_delay_us(2);
    IOUPDATE_CLR();
}


/* -------------------- 计算频率控制字 FTW -------------------- */
uint32_t ad9954_get_ftw(double freq) {
    return (uint32_t)(FTW_COEFFICIENT * freq);
}


/* -------------------- AD9954 初始化（配置核心寄存器） -------------------- */
void ad9954_init(void) {
    ad9954_gpio_init();   // GPIO 初始化
    ad9954_reset();       // 芯片复位
    vTaskDelay(pdMS_TO_TICKS(300));  // 复位后稳定延时 300ms

    AD9954_CS_CLR();  // 使能片选

    // 配置 CFR1 寄存器（地址 0x00，写操作）
    ad9954_send_byte(CFR1);
    ad9954_send_byte(0x02);
    ad9954_send_byte(0x10);
    ad9954_send_byte(0x00);
    ad9954_send_byte(0x40);  // 比较器掉电（也可改为 0x00 使能比较器）

    // 配置 CFR2 寄存器（地址 0x01，写操作）
    ad9954_send_byte(CFR2);
    ad9954_send_byte(0x00);
    ad9954_send_byte(0x08);
    // PLL 倍频配置（示例：倍频系数 16，需根据硬件时钟修改）
    #define PLL_MULTIPLIER 20
    ad9954_send_byte(PLL_MULTIPLIER << 3 | 0x04 | 0x03);

    AD9954_CS_SET();  // 取消片选
}


/* -------------------- 设置 AD9954 输出频率 -------------------- */
void ad9954_set_freq(double freq) {
    uint32_t ftw = ad9954_get_ftw(freq);

    AD9954_CS_CLR();  // 使能片选

    // 写入 FTW0 寄存器（频率控制字，64 位，此处写低 32 位）
    ad9954_send_byte(FTW0);
    ad9954_send_byte((uint8_t)(ftw >> 24));
    ad9954_send_byte((uint8_t)(ftw >> 16));
    ad9954_send_byte((uint8_t)(ftw >> 8));
    ad9954_send_byte((uint8_t)ftw);

    AD9954_CS_SET();  // 取消片选
    ad9954_update();  // 触发寄存器更新，使频率生效
}


/* -------------------- 设置 AD9954 输出幅度 -------------------- */
void ad9954_set_amplitude(uint16_t factor) {
    AD9954_CS_CLR();  // 使能片选

    // 写入 ASF 寄存器（幅度控制，14 位）
    ad9954_send_byte(ASF);
    ad9954_send_byte(factor >> 8);
    ad9954_send_byte(factor);

    AD9954_CS_SET();  // 取消片选
    ad9954_update();  // 触发寄存器更新，使幅度生效
}
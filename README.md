# 🩸 BGMS — 无创血糖监测系统（Non-Invasive Blood Glucose Monitoring System）

> **版本 V3.1 "极致优化"** ｜ 基于 ESP32-S3 + 射频阻抗谱分析  
> 国家级大学生创新创业训练计划项目

---

## 📖 项目简介

BGMS 是一款**基于射频阻抗谱（RF Impedance Spectroscopy）的无创血糖检测仪**。设备通过 AD9954 DDS 频率合成器产生 10–60 MHz 的射频扫频信号，经皮肤组织后由 AD8302 幅相检测器提取反射信号的**幅度和相位**信息，结合 NTC 热敏电阻测量的体温数据，通过**多元线性回归模型**计算出血糖浓度值（mmol/L），并在 OLED 屏幕上实时显示。

设备支持两种工作模式：
- **🌐 在线模式**：通过 WiFi + MQTT 连接中国移动 OneNET 物联网云平台，上传血糖与体温数据，支持远程 LED 控制
- **📴 离线模式**：完全独立运行，仅在 OLED 屏幕上显示测量结果

---

## 🧠 核心原理

```
┌──────────┐    10-60 MHz     ┌──────────┐    反射信号     ┌──────────┐
│  AD9954  │ ──────────────▶ │   皮肤   │ ──────────────▶ │  AD8302  │
│ DDS 扫频 │                  │  组织    │                  │ 幅相检测  │
└──────────┘                  └──────────┘                  └─────┬────┘
                                                                  │
                                                        ┌─────────▼─────────┐
                                                        │  VMAG (幅度电压)   │
                                                        │  VPHS (相位电压)   │
                                                        └─────────┬─────────┘
                                                                  │
                                                          ┌───────▼───────┐
                                                          │   ADS1115     │
                                                          │  16-bit ADC   │
                                                          └───────┬───────┘
                                                                  │
                                              ┌───────────────────▼───────────────────┐
                                              │         ESP32-S3 数据处理             │
                                              │                                       │
                                              │  • 阻抗计算: |Z| = R × 10^(Gain/20)   │
                                              │  • 谐振点检测 (最小阻抗频率)            │
                                              │  • 等效电容计算                       │
                                              │  • 体温 NTC 查表插值                  │
                                              │  • 6 特征多元线性回归 → 血糖浓度       │
                                              └───────────────────┬───────────────────┘
                                                                  │
                                              ┌───────────────────▼───────────────────┐
                                              │  结果输出: OLED 显示 / MQTT 上传云端    │
                                              └───────────────────────────────────────┘
```

### 回归模型

葡萄糖浓度（mmol/L）通过以下 6 特征多元线性回归模型计算：

```
Glucose = 0.10 × T_body
        - 15.0 × Z_resonance
        + 0.05 × F_resonance
        - 0.01 × C_equivalent
        + 0.02 × Phase(@41MHz)
        + 5.0 × Z(@22MHz)
        + 2.50
```

| 特征 | 含义 | 来源 |
|------|------|------|
| `T_body` | 体温 (°C) | NTC 热敏电阻查表插值 |
| `Z_resonance` | 谐振点阻抗 (Ω) | 扫频寻找最小阻抗 |
| `F_resonance` | 谐振频率 (MHz) | 最小阻抗对应的频率 |
| `C_equivalent` | 等效电容 (F) | `C = 1/(4π²f²L)`，L = 0.1 μH |
| `Phase(@41MHz)` | 41 MHz 处相位 (°) | 线性插值 |
| `Z(@22MHz)` | 22 MHz 处阻抗 (Ω) | 线性插值 |

---

## 🔧 硬件系统

### 主控与通信

| 组件 | 型号 | 接口 | 说明 |
|------|------|------|------|
| **主控 MCU** | ESP32-S3 (Xtensa LX7) | — | 双核 240 MHz，WiFi/BLE |
| **DDS 频率合成器** | AD9954 (400 MHz) | 位带 SPI | 产生 10–60 MHz 扫频信号 |
| **幅相检测器** | AD8302 | 模拟输出 | 反射信号增益/相位差 → 直流电压 |
| **16 位 ADC** | ADS1115 | I²C_NUM_0 (100 kHz) | 3 通道同步采集 |
| **OLED 显示屏** | 0.96" 128×64 SSD1306 | I²C_NUM_1 (400 kHz) | 地址 0x3C |
| **温度传感器** | NTC 热敏电阻 (10kΩ) | 分压 → ADS1115 CH2 | 体温测量 |

### GPIO 引脚映射

<details>
<summary>点击展开完整引脚分配表</summary>

#### AD9954 DDS（位带 SPI）

| 引脚 | GPIO | 方向 |
|------|------|------|
| CS (片选) | GPIO6 | OUT |
| SCLK (时钟) | GPIO7 | OUT |
| SDIO (数据) | GPIO15 | OUT |
| SDO (数据读) | GPIO12 | IN |
| OSK | GPIO16 | OUT |
| PS0 | GPIO17 | OUT |
| PS1 | GPIO18 | OUT |
| IOUPDATE | GPIO8 | OUT |
| RESET | GPIO10 | OUT |
| PWR | GPIO9 | OUT |
| IOSY | GPIO11 | IN |

#### I²C 总线

| 总线 | SDA | SCL | 速率 | 外设 |
|------|-----|-----|------|------|
| I²C_NUM_0 | GPIO21 | GPIO20 | 100 kHz | ADS1115 |
| I²C_NUM_1 | GPIO5 | GPIO4 | 400 kHz | OLED |

#### 按键与 LED

| 元件 | GPIO | 说明 |
|------|------|------|
| KEY1 | GPIO39 | 多功能按键 1 |
| KEY2 | GPIO40 | 多功能按键 2 |
| KEY3 | GPIO41 | 多功能按键 3 |
| KEY4 | GPIO42 | 多功能按键 4 |
| LED | GPIO38 | 状态指示灯 |

</details>

### ADS1115 模拟通道

| 通道 | 信号 | 说明 |
|------|------|------|
| AIN0 | VMAG | AD8302 幅度输出电压 (0.9V = 0 dB) |
| AIN1 | VPHS | AD8302 相位输出电压 (0.9V = 90°) |
| AIN2 | NTC_V | 热敏电阻分压 (10kΩ 上拉至 4.5V) |

---

## 📂 项目结构

```
BGMS/
├── CMakeLists.txt                    # 根 CMake 构建文件
├── sdkconfig                         # ESP-IDF SDK 配置
├── README.md                         # 本文件
├── main/
│   ├── CMakeLists.txt                # 主组件注册
│   └── main.c                        # 系统入口 (任务创建、UI 状态机)
├── HARDWARE/
│   ├── AD9954/                       # DDS 频率合成器驱动
│   │   ├── AD9954.h / .c
│   │   └── CMakeLists.txt
│   ├── ADS1115/                      # 16 位 I²C ADC 驱动
│   │   ├── ADS1115.h / .c
│   │   └── CMakeLists.txt
│   ├── OLED/                         # OLED 显示驱动
│   │   ├── OLED.h / .c / oledfont.h
│   │   └── CMakeLists.txt
│   ├── KEY/                          # 按键与 LED 驱动
│   │   ├── KEY.h / .c
│   │   └── CMakeLists.txt
│   ├── ESPTIMER/                     # ESP 硬件定时器封装
│   │   ├── ESPTIMER.h / .c
│   │   └── CMakeLists.txt
│   └── GLUCOSE_DETECTION/            # 血糖检测核心算法
│       ├── glucose_detection.h / .c
│       └── CMakeLists.txt
└── IOT/
    ├── wifi_conn/                     # WiFi STA 连接管理
    │   ├── wifi_conn.h / .c
    │   └── CMakeLists.txt
    └── onenet_mqtt/                   # OneNET MQTT 客户端
        ├── onenet_mqtt.h / .c
        └── CMakeLists.txt
```

---

## ⚙️ 软件架构

系统基于 **FreeRTOS 实时操作系统**，采用**多任务 + 信号量同步**的并发设计：

```
┌─────────────────────────────────────────────────────────┐
│                     系统初始化                            │
│  GPIO → I²C → SPI → ADS1115 → AD9954 → OLED → WiFi     │
└────────────────────┬────────────────────────────────────┘
                     │
    ┌────────────────▼────────────────────┐
    │       硬件定时器 (ISR)               │
    │                                     │
    │  • 20 ms 定时器 → g_i2c_sem         │
    │  • 200 ms 定时器 → g_spi_sem        │
    └────────┬───────────────┬────────────┘
             │               │
    ┌────────▼────────┐  ┌──▼──────────────────┐
    │ i2c_collect_task │  │ spi_control_task    │
    │   Priority: 5    │  │   Priority: 6       │
    │   每 20ms 触发    │  │   每 200ms 触发      │
    │                  │  │                     │
    │ • 读取 VMAG     │  │ • 设置 AD9954 频率   │
    │ • 读取 VPHS     │  │ • 扫频步进控制       │
    │ • 读取 NTC      │  │ • 触发数据上传       │
    │ • 8 样本滑动平均 │  │                     │
    └────────┬────────┘  └──┬──────────────────┘
             │               │
    ┌────────▼────────┐  ┌──▼──────────────────┐
    │ key_process_task │  │ oled_display_task   │
    │   Priority: 7    │  │   Priority: 4       │
    │   每 10ms 轮询    │  │   每 100ms 刷新      │
    │                  │  │                     │
    │ • 按键消抖       │  │ • OLED 界面渲染     │
    │ • UI 状态迁移    │  │ • LED 状态控制      │
    └─────────────────┘  └─────────────────────┘
```

### UI 状态机

| 状态 | 说明 | 操作 |
|------|------|------|
| `UI_STATE_MAIN_MENU` | 主菜单 | KEY2/KEY3 上下选择；KEY2 短按进入测量模式，KEY3 短按进入普通模式 |
| `UI_STATE_MEASURE_MODE` | 扫频测量 | KEY2 开始测量；KEY3 停止测量；自动 10–60 MHz 扫频并显示结果 |
| `UI_STATE_NORMAL_MODE` | 定点频率 | KEY2 增加频率；KEY3 减少频率（10–60 MHz，1 MHz 步进）|

---

## 🚀 快速开始

### 环境要求

- **ESP-IDF** v5.1.2 或更高版本
- **目标芯片**：ESP32-S3
- **工具链**：Xtensa ESP32-S3 ELF GCC
- **烧录端口**：COM16（可在 `.vscode/settings.json` 中修改）

### 克隆项目

```bash
git clone https://github.com/<your-username>/BGMS.git
cd BGMS
```

### 配置 WiFi 与 OneNET

1. 修改 [`IOT/wifi_conn/wifi_conn.h`](IOT/wifi_conn/wifi_conn.h) 中的 WiFi 凭据：

```c
#define WIFI_SSID      "你的WiFi名称"
#define WIFI_PASSWORD  "你的WiFi密码"
```

2. 修改 [`IOT/onenet_mqtt/onenet_mqtt.h`](IOT/onenet_mqtt/onenet_mqtt.h) 中的 OneNET 设备信息：

```c
#define ONENET_PRODUCT_ID  "你的产品ID"
#define ONENET_DEVICE_NAME "你的设备名称"
```

### 编译与烧录

```bash
# 设置目标芯片
idf.py set-target esp32s3

# 编译项目
idf.py build

# 烧录到设备（替换 COM_PORT 为实际端口）
idf.py -p COM16 flash

# 查看串口输出
idf.py -p COM16 monitor
```

---

## 📊 扫频参数

| 参数 | 值 |
|------|------|
| 起始频率 | 10 MHz |
| 终止频率 | 60 MHz |
| 频率步进 | 1 MHz |
| 频率点数 | 51 个 |
| 每点采样时间 | 200 ms |
| 总扫频时间 | ≈ 10.2 秒 |
| 采样电阻 | 0.5 Ω |
| 并联电感 | 0.1 μH |
| 滑动平均窗口 | 8 样本 (160 ms) |

---

## ☁️ OneNET 云平台

设备通过 MQTT 协议连接中国移动 OneNET 物联网开放平台：

- **服务器地址**：`mqtts.heclouds.com:1883`
- **上报主题**：`$sys/{product_id}/{device_name}/thing/property/post`
- **订阅主题**：`$sys/{product_id}/{device_name}/thing/property/set`

### 上报数据格式 (JSON)

```json
{
    "id": "1",
    "params": {
        "glucose": {
            "value": 5.6
        },
        "temperature": {
            "value": 36.5
        }
    },
    "version": "1.0"
}
```

### 远程 LED 控制

云平台下发 LED 控制指令，设备订阅并响应：

```json
{
    "id": "1",
    "params": {
        "LED": {
            "value": 1
        }
    },
    "version": "1.0"
}
```

---

## 📝 更新日志

### V3.1 "极致优化" (当前版本)

- ✅ 移除右上角 ON/OFF 显示
- ✅ 修复模式切换时显示残影问题 (切换时清屏)
- ✅ 优化结果显示逻辑：No Data / 结果显示 / 历史结果显示
- ✅ 优化菜单交互：KEY2 下移、KEY3 上移，仅局部刷新
- ✅ 普通模式：KEY2 增大频率、KEY3 减小频率
- ✅ 校准血糖/温度值的四舍五入与合理范围钳位

---

## 👥 贡献者

本项目为**大学生创新创业训练计划**项目成果。

---

## 📄 许可证

本项目仅用于学术研究与教育目的。所有权利保留。

---

## ⚠️ 免责声明

本设备为**科研原型机**，尚未通过医疗器械认证，**不可用于临床诊断或治疗决策**。血糖测量结果仅供参考，如有健康疑虑，请咨询专业医师并使用经认证的医疗器械进行检测。

---

*Built with [ESP-IDF](https://github.com/espressif/esp-idf) on ESP32-S3 · V3.1 "极致优化"*

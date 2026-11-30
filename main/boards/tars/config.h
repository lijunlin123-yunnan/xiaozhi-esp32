# TARS 板型配置文件（小智固件自定义板型）
#
# 参考板型：main/boards/bread-compact-wifi-lcd/config.h（ST7735 128×160 + I2S 单工音频）
# 适配硬件：TARS 具身机器人（ESP32-S3-WROOM-1-N16R8 + 4×MG90S + 2×ST7735 + INMP441 + MAX98357A）
#
# ⚠️ 引脚说明（重要）：
#   1. 舵机占用 GPIO38-41（TARS 原版接线），屏幕引脚已避开这 4 个
#   2. 音频用单工 I2S（AUDIO_I2S_METHOD_SIMPLEX），麦克风/功放各一组引脚，与 TARS 硬件一致
#   3. 屏幕 DC/RST/BL 引脚为"参考值"，实际以您的 TARS PCB 原理图为准（拿到板子后核对）
#   4. 双屏：小智默认单屏。第一版先点亮主屏（DISPLAY_CS_PIN），第二块屏（DISPLAY_CS_PIN_2）注释保留，后续二次开发
#
# 引脚来源：TARS README 接线速查 + 面包板参考板型

#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

// ==================== 音频（I2S 单工） ====================
// TARS 硬件：INMP441 数字麦克风 + MAX98357A 数字功放
// 与 bread-compact-wifi-lcd 板型同款接法，小智原生支持

#define AUDIO_INPUT_SAMPLE_RATE  16000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

// 单工 I2S：麦克风与功放各用一组引脚（TARS 的接法）
#define AUDIO_I2S_METHOD_SIMPLEX

#ifdef AUDIO_I2S_METHOD_SIMPLEX

// 麦克风 INMP441（H2/H3 接口）
#define AUDIO_I2S_MIC_GPIO_WS   GPIO_NUM_4
#define AUDIO_I2S_MIC_GPIO_SCK  GPIO_NUM_5
#define AUDIO_I2S_MIC_GPIO_DIN  GPIO_NUM_6

// 功放 MAX98357A（U1）
#define AUDIO_I2S_SPK_GPIO_DOUT GPIO_NUM_7
#define AUDIO_I2S_SPK_GPIO_BCLK GPIO_NUM_15
#define AUDIO_I2S_SPK_GPIO_LRCK GPIO_NUM_16

#else

// 双工模式备用（如果后续硬件改造用带 codec 的板子）
#define AUDIO_I2S_GPIO_WS   GPIO_NUM_4
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_5
#define AUDIO_I2S_GPIO_DIN  GPIO_NUM_6
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_7

#endif

// ==================== 舵机（TARS 四腿，MG90S） ====================
// TARS 原版接线：Servo1→GPIO38, Servo2→GPIO39, Servo3→GPIO40, Servo4→GPIO41
// 这 4 个 GPIO 是 TARS 专属定义，小智板类中通过 MCP 工具调用

#define SERVO_GPIO_1 GPIO_NUM_38
#define SERVO_GPIO_2 GPIO_NUM_39
#define SERVO_GPIO_3 GPIO_NUM_40
#define SERVO_GPIO_4 GPIO_NUM_41

// ==================== 按键与 LED ====================
// TARS 原版用 BOOT 键（GPIO0）作为配网/交互入口，与面包板参考一致
#define BOOT_BUTTON_GPIO        GPIO_NUM_0
#define VOLUME_UP_BUTTON_GPIO   GPIO_NUM_NC
#define VOLUME_DOWN_BUTTON_GPIO GPIO_NUM_NC
#define TOUCH_BUTTON_GPIO       GPIO_NUM_NC

// ==================== 屏幕（ST7735 128×160，主屏） ====================
// TARS 用 2 块 ST7735 1.8寸屏（H1/H4 两路独立片选）
// 第一版：先点亮主屏（小智默认单屏框架）

#ifdef CONFIG_LCD_ST7735_128X160
#define LCD_TYPE_ST7789_SERIAL   // ST7735 与 ST7789 同一驱动族（官方内置）
#define DISPLAY_WIDTH   128
#define DISPLAY_HEIGHT  160
#define DISPLAY_MIRROR_X true
#define DISPLAY_MIRROR_Y true
#define DISPLAY_SWAP_XY false
#define DISPLAY_INVERT_COLOR    false
#define DISPLAY_RGB_ORDER  LCD_RGB_ELEMENT_ORDER_RGB
#define DISPLAY_OFFSET_X  0
#define DISPLAY_OFFSET_Y  0
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false
#define DISPLAY_SPI_MODE 0
#endif

// 屏幕 SPI 引脚（避开舵机 GPIO38-41；参考值，以 PCB 原理图为准）
#define DISPLAY_MOSI_PIN GPIO_NUM_47   // SDA
#define DISPLAY_CLK_PIN  GPIO_NUM_21   // SCL
#define DISPLAY_DC_PIN   GPIO_NUM_42   // DC（参考值）
#define DISPLAY_RST_PIN  GPIO_NUM_45   // RST（参考值）
#define DISPLAY_CS_PIN   GPIO_NUM_2    // 主屏 CS（H1 片选，参考值）
#define DISPLAY_BACKLIGHT_PIN GPIO_NUM_NC  // 若屏幕无背光引脚可留空

// 第二块屏（H4 片选）——小智默认单屏，双屏二次开发时启用
// #define DISPLAY_CS_PIN_2  GPIO_NUM_3

#endif // _BOARD_CONFIG_H_

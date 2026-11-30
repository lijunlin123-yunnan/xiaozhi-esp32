// TARS 板类实现（小智固件自定义板型）
//
// 参考板型：main/boards/bread-compact-wifi-lcd（ST7735 128×160 + I2S 单工音频）
// 新增能力：4×MG90S 舵机注册为 MCP 工具（参考官方 ESP-Hi 机器狗先例）
//
// ⚠️ 本文件是适配骨架：
//   1. tars_servo_action / tars_servo_emotion 等函数需从 TARS 原版固件源码移植
//   2. 音频用 NoAudioCodec + 单工 I2S（无 I2C codec）
//   3. 屏幕用 ST7735（与 ST7789 同驱动族）
//   4. 编译前需把本文件放入 xiaozhi-esp32/main/boards/tars/ 并注册 Kconfig/CMake

#include "wifi_board.h"
#include "audio_codecs/no_audio_codec.h"
#include "display/lcd_display.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "mcp_server.h"

#include <esp_log.h>
#include <driver/i2c_master.h>
#include <driver/spi_common.h>
#include <driver/ledc.h>

#define TAG "TarsBoard"

// ==================== 舵机动作定义（需从 TARS 原版固件移植） ====================
// 以下枚举和函数为骨架，实际步态时序（零点校准、四腿交替、转向）从
// TARS 原版固件源码（ESP-IDF 5.5.3）移植到本板类

typedef enum {
    SERVO_ACTION_FORWARD,
    SERVO_ACTION_BACKWARD,
    SERVO_ACTION_TURN_LEFT,
    SERVO_ACTION_TURN_RIGHT,
    SERVO_ACTION_STOP,
    SERVO_ACTION_NOD,
    SERVO_ACTION_SHAKE
} tars_servo_action_t;

// 舵机 PWM 初始化（MG90S：50Hz，0.5~2.5ms 脉宽）
static void tars_servo_init(void) {
    ledc_timer_config_t timer_cfg = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_14_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 50,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_cfg));

    const gpio_num_t servos[] = {SERVO_GPIO_1, SERVO_GPIO_2, SERVO_GPIO_3, SERVO_GPIO_4};
    for (int i = 0; i < 4; i++) {
        ledc_channel_config_t ch_cfg = {
            .gpio_num = servos[i],
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = (ledc_channel_t)i,
            .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = LEDC_TIMER_0,
            .duty = 0,
            .hpoint = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&ch_cfg));
    }
}

// 动作执行（骨架：实际步态逻辑从原版移植）
static void tars_servo_action(tars_servo_action_t action) {
    // TODO: 移植 TARS 原版固件的四舵机步态时序
    ESP_LOGI(TAG, "servo action: %d", (int)action);
}

// 情绪动作（骨架）
static void tars_servo_emotion(const std::string& emotion) {
    if (emotion == "happy") {
        tars_servo_action(SERVO_ACTION_NOD);
    } else if (emotion == "sad") {
        tars_servo_action(SERVO_ACTION_SHAKE);
    } else {
        ESP_LOGI(TAG, "unknown emotion: %s", emotion.c_str());
    }
}

// ==================== 板类实现 ====================

class TarsBoard : public WifiBoard {
private:
    i2c_master_bus_handle_t codec_i2c_bus_ = nullptr;
    Display* display_ = nullptr;

    void InitializeSpi() {
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = DISPLAY_MOSI_PIN;
        buscfg.miso_io_num = GPIO_NUM_NC;
        buscfg.sclk_io_num = DISPLAY_CLK_PIN;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        buscfg.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeDisplay() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;

        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_DC_PIN;
        io_config.spi_mode = DISPLAY_SPI_MODE;
        io_config.pclk_hz = 40 * 1000 * 1000;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &panel_io));

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_RST_PIN;
        panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
        panel_config.bits_per_pixel = 16;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(panel_io, &panel_config, &panel));

        esp_lcd_panel_reset(panel);
        esp_lcd_panel_init(panel);
        esp_lcd_panel_invert_color(panel, DISPLAY_INVERT_COLOR);
        esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY);
        esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y);

        display_ = new SpiLcdDisplay(panel_io, panel,
                                     DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                     DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y,
                                     DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

    void InitializeTools() {
        auto& mcp_server = McpServer::GetInstance();

        // ---- TARS 运动工具（参考 ESP-Hi 机器狗 self.dog.forward 先例）----
        mcp_server.AddTool("self.tars.forward",
            "TARS walks forward by moving its four legs",
            PropertyList(),
            [this](const PropertyList&) -> ReturnValue {
                tars_servo_action(SERVO_ACTION_FORWARD);
                return true;
            });

        mcp_server.AddTool("self.tars.backward",
            "TARS walks backward",
            PropertyList(),
            [this](const PropertyList&) -> ReturnValue {
                tars_servo_action(SERVO_ACTION_BACKWARD);
                return true;
            });

        mcp_server.AddTool("self.tars.turn_left",
            "TARS turns left in place",
            PropertyList(),
            [this](const PropertyList&) -> ReturnValue {
                tars_servo_action(SERVO_ACTION_TURN_LEFT);
                return true;
            });

        mcp_server.AddTool("self.tars.turn_right",
            "TARS turns right in place",
            PropertyList(),
            [this](const PropertyList&) -> ReturnValue {
                tars_servo_action(SERVO_ACTION_TURN_RIGHT);
                return true;
            });

        mcp_server.AddTool("self.tars.stop",
            "TARS stops and stands still",
            PropertyList(),
            [this](const PropertyList&) -> ReturnValue {
                tars_servo_action(SERVO_ACTION_STOP);
                return true;
            });

        // ---- 带参数的行走工具：你说"往前走两步"，LLM 解析 steps=2 ----
        mcp_server.AddTool("self.tars.walk",
            "TARS walks forward by the given number of steps",
            PropertyList({
                Property("steps", kPropertyTypeInteger, 1, 10)
            }),
            [this](const PropertyList& properties) -> ReturnValue {
                int steps = properties["steps"].value<int>();
                for (int i = 0; i < steps; i++) {
                    tars_servo_action(SERVO_ACTION_FORWARD);
                }
                return true;
            });

        // ---- 情绪动作（安全动作，默认可用）----
        mcp_server.AddTool("self.tars.emotion",
            "TARS shows an emotion gesture: happy, sad, excited, nod, shake",
            PropertyList({
                Property("emotion", kPropertyTypeString)
            }),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string emotion = properties["emotion"].value<std::string>();
                tars_servo_emotion(emotion);
                return true;
            });
    }

public:
    TarsBoard() {
        tars_servo_init();
        InitializeSpi();
        InitializeDisplay();
        InitializeTools();
    }

    virtual AudioCodec* GetAudioCodec() override {
        // TARS 无 I2C codec：麦克风/功放直连 I2S（单工），用 NoAudioCodec + 单工 I2S
        static NoAudioCodec audio_codec(AUDIO_INPUT_SAMPLE_RATE,
                                        AUDIO_OUTPUT_SAMPLE_RATE,
                                        AUDIO_I2S_MIC_GPIO_WS,
                                        AUDIO_I2S_MIC_GPIO_SCK,
                                        AUDIO_I2S_MIC_GPIO_DIN,
                                        AUDIO_I2S_SPK_GPIO_DOUT,
                                        AUDIO_I2S_SPK_GPIO_BCLK,
                                        AUDIO_I2S_SPK_GPIO_LRCK);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override {
        return display_;
    }

    virtual Backlight* GetBacklight() override {
        if (DISPLAY_BACKLIGHT_PIN != GPIO_NUM_NC) {
            static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
            return &backlight;
        }
        return nullptr;
    }
};

DECLARE_BOARD(TarsBoard);

// EOF - TARS board (v1 single-screen build)

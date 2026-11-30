# TARS 板型（xiaozhi-esp32 自定义板型）

《星际穿越》TARS 具身机器人适配小智固件的自定义板型。

## 硬件

| 部件 | 规格 | 引脚 |
|---|---|---|
| 主控 | ESP32-S3-WROOM-1-N16R8（16MB Flash / 8MB PSRAM） | — |
| 舵机 ×4 | MG90S 金属齿轮 | GPIO38/39/40/41 |
| 屏幕 ×2 | ST7735 1.8" 128×160 SPI | 主屏 CS=GPIO2（参考值） |
| 麦克风 | INMP441 I2S | WS=4 / SCK=5 / DIN=6 |
| 功放 | MAX98357A I2S | DOUT=7 / BCLK=15 / LRCK=16 |
| 电池 | 1S2P 3.7V 6600mAh 18650 | CN1 |

> ⚠️ 屏幕 DC/RST/BL/CS 为参考值，需以 TARS PCB 原理图实际引脚为准。

## 文件

- `config.h` —— 引脚与硬件参数
- `config.json` —— 板型元数据（esp32s3 / 16MB Flash / ST7735）
- `tars_board.cc` —— 板类实现 + 舵机 MCP 工具注册

## 使用（云编译）

1. fork `78/xiaozhi-esp32` 仓库
2. 把本目录（3 个文件）放入 `main/boards/tars/`
3. 在 `main/Kconfig.projbuild` 添加 TARS 板型条目
4. 在 `main/CMakeLists.txt` 添加构建分支
5. push 到自己的仓库 → GitHub Actions 手动触发 build → 下载 `merged-binary.bin`
6. 用 esptool 烧录：`esptool.py --chip esp32s3 --port COMx write_flash 0x0 merged-binary.bin`

## 待办（拿到硬件后）

- [ ] 核对屏幕/音频实际引脚（对照 TARS PCB 原理图）
- [ ] 从 TARS 原版固件源码移植四舵机步态时序（零点校准、前进/转向动作）
- [ ] 双屏适配（小智默认单屏，第二块屏二次开发）
- [ ] 动作安全策略（行走类工具在标定后使能）
- [ ] 云编译验证通过后下载 merged-binary.bin 并烧录首测

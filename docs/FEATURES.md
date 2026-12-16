# 功能与代码入口

[中文](FEATURES.md) · [English](FEATURES.en.md)

下表说明根工程已经接入的功能和仍需提供的驱动。

| 功能 | 板端实现 | 状态与客户工作 |
| --- | --- | --- |
| 启动、生命周期、错误处理 | [main/terminal.c](../main/terminal.c) | 单任务串行处理事件和结果重试 |
| 设备授权与绑定 | [main/factory_license.c](../main/factory_license.c) / [main/factory_usb.c](../main/factory_usb.c) | 需要本设备授权与可信公钥，NVS 持久化 |
| Wi-Fi、PIN、重连 | [main/terminal.c](../main/terminal.c) | TCP 5004 主连接、UDP 5000 发现；独立 BLE 通知与配对引导 |
| 日夜主题、手机电量 | [main/terminal_board.c](../main/terminal_board.c) / [main/ui/electric_ui.c](../main/ui/electric_ui.c) | 参考 UI 已接入，修改布局只改 UI 任务 |
| 车辆控制 | [main/terminal_board.c](../main/terminal_board.c) | 根工程为显式 DEMO；量产替换 CAN/UART |
| 车况与故障上报 | [main/terminal_board.c](../main/terminal_board.c) | 根工程为显式 DEMO；量产替换 CAN/UART |
| [感应解锁](PROXIMITY_UNLOCK.md) | `main/terminal.c`、`main/terminal_control.h` | 独立 BLE 采样/校准、来源隔离回执；锁状态为 DEMO |
| [车辆开关机](VEHICLE_POWER.md) | `main/terminal.c`、`main/terminal_control.h` | 主业务指令、实际状态回执；背光开关为 DEMO |
| [座桶](SEAT_CONTROL.md) | `main/terminal_control.h` | 指令59单次开盖，无新增状态；根工程为DEMO，真实锁需适配 |
| 导航 HUD | [main/hud_view.c](../main/hud_view.c) / [main/terminal_board.c](../main/terminal_board.c) | 转向、距离、道路等事件绘制，投屏期间也保留 |
| 导航视频、独立镜像 | [main/terminal_video.c](../main/terminal_video.c) | 热点、UDP、H.264/MJPEG、显示回执；镜像不启动导航 |
| Android 通知 | [main/notice_view.c](../main/notice_view.c) / [main/terminal_board.c](../main/terminal_board.c) | 核心通知快照、显示与移除；动作 API 需接 UI，需手机授权 |
| iPhone ANCS | [main/ancs_adapter.c](../main/ancs_adapter.c) | 完整 GATT 订阅适配，需 iOS 授权；不能用意图代替就绪状态 |
| 通话与 HFP | — | 未启用，通话音频需要外部 HFP 硬件 |
| 音乐按键 | — | 未启用，需接按键和手机媒体会话 |
| 路线与位置扩展 | — | 见离线地图的路线版本和位置匹配 |
| 仪表风格切换 | [main/terminal_board.c](../main/terminal_board.c) / [main/ui/electric_ui.c](../main/ui/electric_ui.c) | 两种基础参考布局，显示完成后持久化确认 |
| PNG 广告、一次播放 | [NVS](ADVERTISING.md) | 默认关闭，仅提供回执存储。需要 PNG 显示和安全状态判断 |
| Wi-Fi 大文件 | — | 按业务用途独立接入任务传输 |
| OTA 传输 | — | 未启用，需升级分区、校验与回滚 |
| 联调与排障 | [tools/test_host.py](../tools/test_host.py) | 编译、内存/色彩/UI 算法检查；设备验收仍需实板 |
| [离线地图](OFFLINE_MAPS.md) | `main/route_map_*.c` | 根工程已接压缩传输、有限窗口与 Wi-Fi 位置；需新版二进制 SDK |

## 建议接入顺序

1. 导入 SDK、编译、配置授权、配对，验证日夜主题。
2. 用真实确认结果替换 DEMO 车况/控车，测试旧会话与队列满重试。
3. 先 HUD 后视频，确认显示回执、停止与重连。
4. 驱动存在后再开启通知、外部 HFP、音乐或路线扩展。
5. 广告将 `examples/device/advertising.c` 连接 `ad_receipts.h` 和 PNG 显示，消费回执在播放前提交。NVS 例子保存 64 条持久回执，满时失败；量产需与服务端约定保留策略，解绑不得清回执。
6. 量产还需签名清单校验、OTA 分区、持久化进度、非活动分区写入、启动校验和回滚。根工程 factory 分区不能直接用于量产 OTA。

继续阅读[设备配置](PROVISIONING.md)、[架构](ARCHITECTURE.md)和[验证](VALIDATION.md)。

# 万里畅行 ESP32-P4 开源接入参考工程

[English](README.en.md) · [功能与代码入口](docs/FEATURES.md) · [架构](docs/ARCHITECTURE.md)

面向 JC1060P470C_I_W_Y / JD9165 1024×600 屏、ESP32-P4 + ESP32-C6 的完整应用参考。Wi-Fi 配对、导航/镜像接收、HUD、通知和仪表切换使用实际板级驱动；车辆数据始终标记 DEMO。

**本仓库开源应用与适配代码，万里畅行硬件 SDK 内部实现仍为闭源静态库。** 客户从接入团队取得 SDK 1.0.0 / r39 / ABI 14 / ESP-IDF 5.5.4 的二进制包和本设备授权。本仓库不包含 SDK 实现、二进制分发、设备授权或私钥。

本仓库是可选的板级参考应用。接入已有固件时，从硬件 SDK 包内的 `examples/device` 和[首次连接](https://oou.net/zh/docs/quick-start)开始。

本工程使用 Wi-Fi 传车况、手动控车和投屏。BLE 辅助连接负责配对、通知和感应解锁。要让蓝牙独立传车况，请从[单蓝牙示例](https://oou.net/zh/docs/bluetooth-only)开始。两种方案都需要车主认证和型号授权。

## 首次接入准备

从[官网获取 APP](https://oou.net/zh/downloads)，在手机可联网时完成登录；安装渠道、后台环境或账号不清楚时联系[接入团队](https://oou.net/zh/contact)。由有权限的管理员确认本机已登记、型号开启 Wi-Fi 和本次测试功能。SDK ZIP、设备授权和可信公钥分开交付，见[材料清单](https://oou.net/zh/docs/platform-and-license)。

在仓库根目录构建。首次连接按[设备配置](docs/PROVISIONING.md)写入授权、获取热点信息并完成 PIN 配对。

## 先运行完整 P4 工程

安装 ESP-IDF 5.5.4 及其工具链、Python 3.10+ 和 Git。SDK 包路径与 IDF 路径替换为本机实际值：

```sh
git clone https://github.com/oounet/moto-esp32p4-example.git
cd moto-esp32p4-example
python3 tools/import_sdk.py /path/to/package.zip
python3 tools/fetch_lvgl.py
. /path/to/esp-idf-v5.5.4/export.sh
idf.py build
```

SDK 导入会核验包内校验和，只安装头文件、静态库、组件和元数据到被 Git 忽略的 `vendor/moto-sdk`。LVGL 固定到官方 9.3.0 提交。组件管理器按 `dependencies.lock` 获取 Espressif 依赖，不需要任何相邻私有仓库。构建产物为 `build/moto_p4_example.bin`。

初次无授权构建可用于检查编译和屏幕驱动，设备显示 LICENSE REQUIRED，不会假装认证成功。取得可信公开验签头后重新构建：

```sh
idf.py -DMOTO_LICENSE_TRUST_HEADER=/absolute/path/to/moto-license-trust.h build
```

头文件声明 `static const uint8_t moto_license_trust_key[65]`，值为平台可信 P-256 公钥。不要从待验证的 License 中自行提取信任。授权写入步骤见 [设备配置](docs/PROVISIONING.md)。

仅在确认板型、接线、原分区和备份后，使用自己的串口执行 `idf.py -p PORT flash monitor`；已有设备且分区相同时可只更新 `app-flash`。这些命令会写硬件，本项目的构建和测试不会自动执行它们。

## 台架 OTA

迁移前先核对受控备份和恢复方法。旧授权不能重下转为 `MOTOLIC2`。尚未确认新授权、绑定和旧镜像回滚条件时停止迁移。参考工程的试启动健康检查依赖视频、网络与版本。量产另需验证引导程序签名与防降级、实际车辆联锁、供电、自检失败和断电回滚。

1. 使用 16 MiB Flash。`ota_0`、`ota_1` 各 `0x7F0000` 字节。旧板先备份并核对分区，再完整烧录引导程序、分区表、初始 OTA 数据和应用。只刷应用无法从单 factory 分区迁移。
2. 使用新签发的 `MOTOLIC2` 授权并重新绑定。应用分别保存到 `license_v2` 和 `license_auth_v2`，不会覆盖旧授权。设备仍需预置平台授权验签公钥。
3. 在独立台架上接稳定电源，运行 `idf.py menuconfig`，启用 `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` 和 `CONFIG_MOTO_BENCH_OTA`。后者默认关闭。当前固件和目标固件都需开启。实车必须把 `main/terminal_ota.c` 的 `allow` 换成真实驻车和供电判断。
4. 当前版本为 `0.1.0` 时，运行 `idf.py -DPROJECT_VER=0.1.1 build`。上传 `build/moto_p4_example.bin`，硬件填 `JC1060-ESP32-P4-C6`，目标版本填 `0.1.1`。通过 Wi-Fi 主连接按[单车发布流程](https://oou.net/zh/docs/ota)验证。重启后核对设备运行版本和平台的安装确认结果。

## 代码导览

`main/` 使用硬件 SDK 的公开会话接口，处理连接接管、镜像和视频。参见[架构](docs/ARCHITECTURE.md)与[功能表](docs/FEATURES.md)。

## 验证

```sh
python3 tools/test_host.py
python3 tools/audit_public.py
```

验证记录见 [VALIDATION.md](docs/VALIDATION.md)。本次公开版本的 UI 为原生 LVGL 参考界面，只使用可再分发字体；没有打包原仪表图片及系统字体。P4/C6 无经典蓝牙 HFP，通话音频需要外部硬件。SDK 队列、UI、解码、无线与掉电持久化必须在客户目标板独立验证。

应用代码采用 MIT，第三方代码/字体保留原许可，见 [THIRD_PARTY.md](THIRD_PARTY.md)。此许可不包含 万里畅行硬件 SDK 二进制及其头文件的再分发授权。

吞吐、帧率和重连表现需在目标硬件上测量。见[验证记录](docs/VALIDATION.md)。

## 资源、存储与售后

本例使用 67 字节的 `license_auth_v2` 记录。分区与掉电要求见[持久化](https://oou.net/zh/docs/persistence)。另见[资源评估](https://oou.net/zh/docs/resources-and-porting)和[管理与交付](https://oou.net/zh/operations)。

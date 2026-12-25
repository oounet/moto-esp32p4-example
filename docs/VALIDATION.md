# 验证记录 / Validation

## 2026-12-25 · 硬件 SDK 1.0.0 · r39 · ABI 14

在独立目录导入候选包，使用 ESP-IDF 5.5.4 编译并链接默认配置（`0.1.0`）。应用镜像为 `0x2713a0` 字节，引导程序剩余 `0x1a0` 字节。主机测试覆盖板级配置、导入校验、控制回执、显示和模拟升级。未写入真实授权，未烧录。需在实板分别验证 BLE 配对、接管与感应校准，Wi-Fi 锁状态订阅，控制器实测结果，断线恢复和断电回滚。锁状态为 DEMO。

The default build (`0.1.0`) compiled and linked with ESP-IDF 5.5.4 after importing the candidate in an isolated directory. The application image occupied `0x2713a0` bytes. The bootloader had `0x1a0` bytes free. Host checks covered board configuration, package import, control receipts, display logic and simulated updates. No real license was provisioned and no board was flashed. Verify BLE pairing, handoff and proximity calibration, Wi-Fi lock subscriptions, real actuator feedback, reconnection and power-loss rollback on hardware. Lock readings are DEMO data.

## 2026-12-25 · 硬件 SDK 1.0.0 · r38 · ABI 14

ESP-IDF 5.5.4 分别编译默认配置（`0.1.0`）和启用台架升级的配置（`0.1.1`），检查了镜像内嵌版本。主机测试用模拟分区、NVS 和引导程序验证跨扇区写入、拒绝错误镜像、自检失败、回滚，以及确认试启动后未保存结果就重启的恢复路径。未烧录开发板，未做实机升级和断电测试。

ESP-IDF 5.5.4 built the default configuration (`0.1.0`) and the bench OTA configuration (`0.1.1`). Both embedded versions were checked. Host tests used mock partitions, NVS and bootloader calls for sector crossings, invalid images, failed self-tests, rollback and a reset between boot confirmation and saving the result. No board was flashed. On-device updates and power cuts remain untested.

## 2026-12-23 · 硬件 SDK 1.0.0 · r36 · ABI 13

根工程在干净目录中导入候选包，使用 ESP-IDF 5.5.4 编译链接。主机测试检查导入校验、控制回执、广告回执、仪表画面和 HUD。本轮没有烧录开发板。实际配对、无线重连、视频解码、屏幕显示与触摸仍需实机验证。

The root project imported the candidate into a clean directory and linked with ESP-IDF 5.5.4. Host checks covered package import, control receipts, advertising receipts, instrument rendering and HUD. This round did not flash hardware. Pairing, radio recovery, video decoding, display and touch still require on-device tests.

```sh
python3 tools/test_host.py
python3 tools/audit_public.py
idf.py build
```

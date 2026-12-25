# 验证记录 / Validation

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

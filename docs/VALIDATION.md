# 验证记录 / Validation

## 2026-12-16 · 硬件 SDK 1.0.0 · r29 · ABI 9

根工程在干净目录中导入候选包，使用 ESP-IDF 5.5.4 编译链接。主机测试检查导入校验、控制回执、地图传输、广告回执、仪表画面和 HUD。本轮没有烧录开发板。实际配对、无线重连、视频解码、屏幕显示与触摸仍需实机验证。

The root project imported the candidate into a clean directory and linked with ESP-IDF 5.5.4. Host checks covered package import, control receipts, map transport, advertising receipts, instrument rendering and HUD. This round did not flash hardware. Pairing, radio recovery, video decoding, display and touch still require on-device tests.

```sh
python3 tools/test_host.py
python3 tools/audit_public.py
idf.py build
```

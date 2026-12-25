# Feature map

[中文](FEATURES.md) · [English](FEATURES.en.md)

This table identifies the features in the root application and the drivers still required.

| Feature | Board implementation | State / work required |
| --- | --- | --- |
| Startup, lifetime, errors | [main/terminal.c](../main/terminal.c) | One task serializes events and retries result submission |
| License and pairing | [main/factory_license.c](../main/factory_license.c) / [main/factory_usb.c](../main/factory_usb.c) | Requires device license and trusted public key; NVS persistence |
| Wi-Fi, PIN, reconnect | [main/terminal.c](../main/terminal.c) | TCP 5004 business, UDP 5000 discovery; separate BLE notifications and bootstrap |
| Theme and phone battery | [main/terminal_board.c](../main/terminal_board.c) / [main/ui/electric_ui.c](../main/ui/electric_ui.c) | Reference UI wired; change layout on UI task |
| Vehicle controls | [main/terminal_board.c](../main/terminal_board.c) | Explicit DEMO; replace with real CAN/UART |
| Vehicle state and faults | [main/terminal_board.c](../main/terminal_board.c) | Explicit DEMO; replace with real CAN/UART |
| [Proximity unlock](PROXIMITY_UNLOCK.en.md) | `main/terminal.c`, `main/terminal_control.h` | BLE sampling/calibration and origin-bound completion; lock state is DEMO |
| [Vehicle power](VEHICLE_POWER.en.md) | `main/terminal.c`, `main/terminal_control.h` | Primary commands and observed results; backlight power is DEMO |
| [Seat compartment](SEAT_CONTROL.en.md) | `main/terminal_control.h` | Command59 releases once without new state; root is DEMO, wire a real lock |
| Navigation HUD | [main/hud_view.c](../main/hud_view.c) / [main/terminal_board.c](../main/terminal_board.c) | Turn/distance/road rendering remains active during video |
| Navigation video and standalone mirror | [main/terminal_video.c](../main/terminal_video.c) | AP, UDP, H.264/MJPEG, presentation receipts; mirror does not start navigation |
| Android notifications | [main/notice_view.c](../main/notice_view.c) / [main/terminal_board.c](../main/terminal_board.c) | Owned core snapshot, display and removal; wire action UI and obtain phone permission |
| iPhone ANCS | [main/ancs_adapter.c](../main/ancs_adapter.c) | GATT subscription adapter; iOS permission and actual readiness required |
| Calls and HFP | — | Disabled. Call audio requires external HFP hardware |
| Music controls | — | Disabled. Requires buttons and a phone media session |
| Instrument selection | [main/terminal_board.c](../main/terminal_board.c) / [main/ui/electric_ui.c](../main/ui/electric_ui.c) | Two basic layouts; persist/confirm after rendering |
| PNG advertising and once-only playback | [NVS](ADVERTISING.md) | Disabled. Receipt storage only. Supply a PNG player and safe-idle checks |
| Wi-Fi bulk transfer | — | Implement a task data path for each transfer purpose |
| Bench OTA | [main/terminal_ota.c](../main/terminal_ota.c) | Off by default. Primary Wi-Fi connection, A/B slots, NVS checkpoints and trial boots |
| Validation and troubleshooting | [tools/test_host.py](../tools/test_host.py) | Build and memory/color/UI checks; board acceptance still required |

## Suggested order

1. Import SDK, build, provision, pair and switch theme.
2. Replace DEMO telemetry/control with confirmed hardware results; test stale sessions and queue-full retry.
3. Validate HUD, then video; confirm displayed-frame receipts and stop/reconnect behavior.
4. Add notifications, external HFP, or music only when their drivers exist.
5. For ads, wire `examples/device/advertising.c` to `ad_receipts.h` and a PNG display; commit consumption before playback. The NVS sample holds 64 durable receipts and fails when full; design retention with the service before production. Never clear receipts on unbind.
6. See the [bench procedure](../README.en.md). Wire in parking and power checks and test power loss, boot authentication and rollback on the target board.

See [provisioning](PROVISIONING.md), [architecture](ARCHITECTURE.md), and [validation](VALIDATION.md).

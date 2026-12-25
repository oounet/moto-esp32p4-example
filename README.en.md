# Infinite Ride ESP32-P4 open integration reference

[中文](README.md) · [Features](docs/FEATURES.en.md) · [Architecture](docs/ARCHITECTURE.md)

A board application for JC1060P470C_I_W_Y, JD9165 1024×600, ESP32-P4 + ESP32-C6. Wi-Fi pairing, navigation/mirroring reception, HUD, notifications and instrument switching have board adapters. Vehicle telemetry remains visibly DEMO data.

**The application and adapters are open source; Infinite Ride hardware SDK implementation remains in proprietary static libraries.** Obtain the SDK 1.0.0 / r39 / ABI 14 / ESP-IDF 5.5.4 binary package and your device's license from the integration team. No SDK implementation, SDK distribution, device license or private key is published here.

This repository is an optional hardware example. For an existing firmware project, start with `examples/device` in the hardware SDK and [First connection](https://oou.net/en/docs/quick-start).

This application uses Wi-Fi for vehicle state, manual control and projection. The BLE companion handles pairing, notifications and proximity unlock. For independent Bluetooth vehicle data, start with the [Bluetooth-only example](https://oou.net/en/docs/bluetooth-only). Both designs require owner authentication and model authorization.

## Before first connection

[Get the APP](https://oou.net/en/downloads) and sign in while the phone has internet access. Contact the [integration team](https://oou.net/en/contact) for the installation channel, service environment or console access. An authorized administrator must confirm device registration and the model’s Wi-Fi/test features. The SDK ZIP, device license and trusted public key are separate delivery items; use the [setup checklist](https://oou.net/en/docs/platform-and-license).

Build from the repository root. Follow [Provisioning](docs/PROVISIONING.md) for the license, hotspot details and PIN pairing.

## Build the full board application

Install ESP-IDF 5.5.4 with its toolchain, Python 3.10+ and Git. Substitute your SDK package and IDF installation paths:

```sh
git clone https://github.com/oounet/moto-esp32p4-example.git
cd moto-esp32p4-example
python3 tools/import_sdk.py /path/to/package.zip
python3 tools/fetch_lvgl.py
. /path/to/esp-idf-v5.5.4/export.sh
idf.py build
```

The importer checks package hashes and installs only headers, archives, component metadata and notices into ignored `vendor/moto-sdk`. LVGL is pinned to its official 9.3.0 commit. ESP-IDF resolves Espressif components from `dependencies.lock`. No adjacent private repositories are needed. Output: `build/moto_p4_example.bin`.

Without provisioning, the build can exercise the display but shows LICENSE REQUIRED and does not fake authentication. Add the platform's trusted public verification header:

```sh
idf.py -DMOTO_LICENSE_TRUST_HEADER=/absolute/path/to/moto-license-trust.h build
```

The header declares `static const uint8_t moto_license_trust_key[65]`, containing the trusted P-256 public key. Do not derive trust from the license being checked. See [Provisioning](docs/PROVISIONING.md).

After checking your board, wiring, partition layout and backup, use your serial port with `idf.py -p PORT flash monitor`; an existing compatible partition layout can use `app-flash`. These commands write hardware; builds/tests never flash automatically.

## Bench OTA

Check the backup and recovery path before migration. Downloading a legacy license again cannot convert it to `MOTOLIC2`. Stop until provisioning, binding and rollback to the old image are confirmed. The bench health check covers video, network and version information. Production validation must also cover boot signature and downgrade checks, actual vehicle interlocks, power, self-test failure and rollback after power loss.

1. Use 16 MiB flash. Each app slot (`ota_0` and `ota_1`) holds `0x7F0000` bytes. Back up the board and check the layout before replacing the factory layout. Flash the bootloader, partition table, initial OTA data and app together.
2. Provision a new `MOTOLIC2` license and pair again. The app stores these records under `license_v2` and `license_auth_v2`, leaving the old license intact. Keep the platform license verification key in the firmware.
3. On an isolated bench with stable power, enable `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` and `CONFIG_MOTO_BENCH_OTA` in `idf.py menuconfig` for both images. Bench OTA is off by default. Replace `allow` in `main/terminal_ota.c` with actual parking and power checks before vehicle use.
4. If the board runs `0.1.0`, build the next image with `idf.py -DPROJECT_VER=0.1.1 build`. Upload `build/moto_p4_example.bin` for hardware `JC1060-ESP32-P4-C6` and version `0.1.1`. Run a [single-vehicle update](https://oou.net/en/docs/ota) over the primary Wi-Fi connection. After reboot, check the running version and the confirmed installation on the platform.

## Code guide

`main/` uses public session APIs of the hardware SDK for connection handoff, mirroring and video. See [architecture](docs/ARCHITECTURE.md) and the [feature map](docs/FEATURES.en.md).

## Validation and licensing

```sh
python3 tools/test_host.py
python3 tools/audit_public.py
```

See [validation](docs/VALIDATION.md). The public UI uses native LVGL widgets and redistributable fonts; original dashboard artwork and system-font derivatives are excluded. P4/C6 does not provide Classic Bluetooth HFP; call audio requires external hardware. Validate radio, rendering, storage and power-loss behavior on your board.

Application code is MIT; third-party files retain their licenses in [THIRD_PARTY.md](THIRD_PARTY.md). The license does not grant redistribution rights to Infinite Ride hardware SDK headers or binaries.

Measure throughput, frame rate and reconnection on the target hardware. See [validation](docs/VALIDATION.md).

## Resources, storage and service

This application stores a 67-byte `license_auth_v2` record. See [persistence](https://oou.net/en/docs/persistence), [resources](https://oou.net/en/docs/resources-and-porting) and [operations](https://oou.net/en/operations).

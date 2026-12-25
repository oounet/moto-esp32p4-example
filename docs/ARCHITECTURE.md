# Architecture / 架构

## 完整 P4 应用 / Full board application

`app_main` 初始化 LCD 和 LVGL 所有者任务，再运行 `p4_terminal_start`。`terminal.c` 由 NimBLE host 串行调用 SDK 的公开 `moto_sdk/moto_tls` 接口；Wi-Fi 主实例负责车况、手动控车、HUD 和投屏控制。BLE 辅助实例负责配对、通知和感应解锁。候选连接完成认证和接管后才能替代原 BLE 实例。SDK 的实现来自 `libmoto_sdk.a`，不在应用目录中。

`terminal_board.c` 复制回调数据到有界状态/队列。LVGL 所有者任务独占所有 UI 调用；车辆任务的 DEMO 结果由 host 回报。`terminal_video.c` 独占重组、解码和视频代次；UDP 来源必须对应热点关联手机。LCD 实际显示后才回报帧呈现。ANCS 的完整 NimBLE 适配位于 `ancs_adapter.c`，解析实现来自 SDK 库。

The full application serializes public core/TLS APIs on the NimBLE host. UI and decoder tasks own their resources and receive copied values. The primary Wi-Fi instance handles vehicle state, manual commands, HUD and projection control. The BLE companion handles pairing, notifications and proximity unlock. A candidate must authenticate and complete handoff before taking over the BLE role. Decoder completion is distinct from LCD presentation. Do not call core APIs concurrently or retain callback pointers.

## 生命周期 / Lifetime

端口上下文保留至销毁完成。回调内复制业务数据和原连接、会话及请求编号。执行前再次检查时效和会话，只重试尚未提交的结果。退出时先停止输入和调用者，再销毁连接资源。

Keep port contexts alive through teardown. Copy event data and connection, session and request IDs. Recheck the deadline and session before acting. Retry only pending results. Stop producers before releasing resources.

## SDK 与发布边界 / Distribution

`vendor/moto-sdk` 由导入脚本建立，始终被 Git 忽略。公开目录只包含应用、板级适配、示例、测试和许可证。字体为 Noto CJK 的 OFL 派生位图，LVGL 自带字体保持上游许可；未复制原项目系统字体或来源图片。

Only application, BSP, examples, tests and notices are public. Proprietary SDK headers/archives stay in ignored vendor storage. Never copy SDK src/ports or device-specific provisioning data into the repository.

## 无线通道 / Wireless channels

AP 在启动时提供 DHCP，UDP 5000 用于发现、TCP 5004 承载主业务 TLS。BLE 辅助 SDK/TLS 实例通过 `moto_connect_gatt` 登记实际的 LE 连接，负责配对引导、感应解锁和通知。iOS ANCS 由 `ancs_adapter.c` 单独订阅；两个实例在同一 owner 线程串行执行，共享持久化 owner 快照。蓝牙断开不终止主导航，业务断开不主动清理通知会话。UI 的 Wi-Fi / 蓝牙图标分别读取真实认证状态。两枚图标使用相同的 24 px 几何尺寸、2 px 线宽与状态色；未连接显示灰色斜线。公开参考仪表不内置无线图标，由 framebuffer 叠加层统一绘制一组；自定义仪表若自行绘制，仅在全屏视频/HUD 页面启用叠加层，首页小地图预览不重复叠加。

The AP starts at boot. UDP 5000 provides discovery; TCP 5004 carries authenticated business traffic. The BLE companion registers its LE connection with `moto_connect_gatt` for pairing, proximity unlock and notifications. `ancs_adapter.c` subscribes to iOS ANCS separately. One owner thread serializes both instances and shared durable owner records. Each radio icon reflects its own authenticated connection. Both use 24 px geometry, a 2 px stroke and the same state colors; disconnected radios are gray with a slash. The public reference instrument has no embedded radio glyphs, so the framebuffer draws one pair. If a custom instrument draws its own pair, enable the overlay only for fullscreen video/HUD, not for an inset home preview. Video or bulk cleanup preserves the AP and primary listener.

## iOS 镜像续期 / iOS mirror lease

完整 P4 应用在 TCP 5005 提供独立镜像 TLS 实例，配置 `mirror_auxiliary=true` 并通过 `moto_connect_mirror` 绑定主实例。广播扩展使用主连接授予的本流随机授权续期，只能保活或停止该流；显式断开、流切换、撤权或租期到期后授权失效。该端点与主业务在同一 owner 线程串行执行，辅助 CLOSED 不清理主显示/热点。JPEG 引擎和输出缓冲在启动时分配并保留到重启，视频 worker 独占使用。

The full P4 app serves a separate TLS mirror lease on TCP 5005 using `mirror_auxiliary=true` and `moto_connect_mirror`. The capture extension may renew or stop only its granted stream. Explicit disconnect, stream replacement, revocation or lease expiry revokes the grant. Both instances run on the same owner thread; auxiliary closure must not tear down the primary display or hotspot. One JPEG engine/output buffer is reserved at boot and reused exclusively by the video worker.

TLS 动态缓冲使用 PSRAM（`CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC=y`），为 SDIO/JPEG 保留内部 DMA 内存。连接和认证日志不记录凭据。

TLS dynamic buffers use PSRAM (`CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC=y`) to leave internal DMA memory for SDIO/JPEG. Connection/authentication diagnostics do not record credentials.

主 TCP 意外丢失时，只有已委派的镜像可调用 `moto_detach_mirror` 保留；无主 socket 时仍在 owner 线程 poll 主实例。新主连接按 PROFILE39 使用全新 TLS、当前 owner 与本流授权恢复原 session，不重放控车；不能复用旧 connectionId。辅助停止、20秒无续期或撤权后释放。显式用户断开仍使用 `moto_disconnect`。

On unexpected primary TCP loss, only an already delegated mirror can use `moto_detach_mirror`. Continue polling the primary on its owner thread without a socket. A replacement primary uses PROFILE39, fresh TLS, the current owner and stream grant to recover the original session without replaying controls; the old connection ID cannot be reused. Extension stop, twenty seconds without renewal, or revocation releases the session. Explicit user disconnection still uses `moto_disconnect`.

单客户端 AP 收到手机离线或热点停止事件时，网络任务只递增原子代次，SDK 所有者队列在接受新连接前关闭旧业务/镜像 socket 并清除认证。即使快速重连复用同一 DHCP 地址也不能保留旧会话。无线链路实际断开时撤销镜像租期；仅主 TCP 意外重置而无线仍可用时保留上述扩展续期。通过平台网络状态、App 的 TCP ready、`TLS_READY` 和 `OWNER_AUTHENTICATED` 分别测量各阶段。

When the single-client AP loses its station or stops, the network task only advances an atomic generation. The SDK owner closes old business/mirror sockets and authentication before accepting a replacement, even when a quick reconnect reuses the DHCP address. Actual radio loss revokes the mirror lease; an unexpected primary TCP reset with usable Wi-Fi still preserves delegated renewal as described above. Use platform link state, APP TCP-ready timing, TLS_READY and OWNER_AUTHENTICATED to distinguish the stages.

TCP listener 使用4个待握手位置，避免 lwIP 的单槽 backlog 被手机入网期间取消的 SYN 握手占满。应用层仍只允许一个主业务客户端和一个镜像扩展。

Each TCP listener allows four pending handshakes so an incomplete SYN from an attempt cancelled during network setup does not occupy the only backlog slot. Application admission remains limited to one business client and one mirror extension.

## 网络所有权 / Network ownership

根工程通过硬件 SDK 的 `moto_network` 管理主会话、镜像和 UDP 发现。驱动提供就绪状态、网络代次和接口地址。在同一端口只保留一个监听者。

The application uses `moto_network` for the primary session, mirror and UDP discovery. Drivers supply readiness, generation and interface address. Keep one listener per port.

## 感应解锁 / Proximity unlock

BLE 辅助实例配置 proximity.load/save，在相同 SDK 所有者任务每 500 ms 读取对应连接 RSSI。校准按 owner 与安装标识的哈希持久化。控制队列保留来源槽、连接代次、会话与截止时间；完成回到原实例，断连只取消该来源。BLE 本地事件 56 显式映射到锁执行器，参考锁状态为 DEMO。详见 [感应解锁](PROXIMITY_UNLOCK.md)。

The BLE companion supplies proximity persistence and samples its own RSSI every 500 ms on the SDK owner task. Calibration is scoped by an owner/installation hash. Queued controls retain origin, connection generation, session and deadline; completion returns to that instance and disconnect cancels only that origin. Local event 56 explicitly maps to the lock actuator; reference lock state is DEMO. See [proximity unlock](PROXIMITY_UNLOCK.en.md).

## 车辆开关机 / Vehicle power

Wi-Fi 主实例的命令 55 显式映射到电源执行器。DEMO 只改变背光，通信保持；真实车辆需替换执行器和状态采集。详见 [车辆开关机](VEHICLE_POWER.md)。

Primary Wi-Fi command 55 explicitly maps to the power actuator. DEMO power changes backlight while communication stays alive; real products require actuators and observed telemetry. See [vehicle power](VEHICLE_POWER.en.md).

## 通知快照 / Notification snapshots

Android 通知在回调中用 `moto_event_get_notification` 复制成 `moto_notification`，UI 不再自行解析 CBOR；显示上限为 4 秒，断连/撤回仍清理。ANCS 使用独立解析器。代码入口见 [功能索引](FEATURES.md)。

Android callbacks copy `moto_notification` through `moto_event_get_notification` before borrowed data expires. The UI no longer parses CBOR; the four-second display limit and disconnect/removal cleanup remain. ANCS uses its own parser. See [feature entry points](FEATURES.en.md).

### 任务与存储 / Task and storage

每个 BLE 槽有 8 KiB 发送环。两条 Wi-Fi 连接直接使用网络端口，不分配 BLE 环。首次启动读一次 NVS 中的 35 或 67 字节记录，提交成功后更新共享快照。连接代次变化、会话关闭或截止时间已到时，丢弃旧回执。队列满时保留原结果，下一轮仅重试提交。

Each BLE slot has an 8 KiB TX ring. The two Wi-Fi channels write directly to the network port. Boot reads the 35- or 67-byte record once. Only a committed write updates the shared snapshot. Discard receipts on generation change, closure or expiry. Retry only the saved result on backpressure.

## 台架升级 / Bench OTA

`terminal_ota.c` 只向 Wi-Fi 主会话注册升级端口。SDK 校验签名、保存断点并按长度校验镜像。适配层用 NVS 保存进度，只擦写备用分区。试启动检查授权、车主记录、视频和无线模块，核对运行镜像后才确认启动。如果确认后写入进度前断电，下次开机按引导程序状态和镜像重新确认结果。

Only the primary Wi-Fi session owns the update port. The SDK verifies the manifest, tracks progress and hashes the exact image length. The adapter journals to NVS and writes only to the inactive slot. A trial checks credentials, the owner record, video, wireless firmware and the running image before committing. If power fails between boot confirmation and the journal write, the next boot reconciles the image and bootloader state.

# Architecture / 架构

## 完整 P4 应用 / Full board application

`app_main` 初始化 LCD 和 LVGL 所有者任务，再运行 `p4_terminal_start`。`terminal.c` 由 NimBLE host 串行调用 SDK 的公开 `moto_sdk/moto_tls` 接口；TCP 主实例负责业务，BLE 候选只认证并接管通知辅助连接。SDK 的实现来自 `libmoto_sdk.a`，不在应用目录中。

`terminal_board.c` 复制回调数据到有界状态/队列。LVGL 所有者任务独占所有 UI 调用；车辆任务的 DEMO 结果由 host 回报。`terminal_video.c` 独占重组、解码和视频代次；UDP 来源必须对应热点关联手机。LCD 实际显示后才回报帧呈现。ANCS 的完整 NimBLE 适配位于 `ancs_adapter.c`，解析实现来自 SDK 库。

The full application serializes public core/TLS APIs on the NimBLE host. UI and decoder tasks own their resources and receive copied values. The TCP instance owns business traffic; BLE candidates authenticate only for notification companion handoff. Decoder completion is distinct from LCD presentation. Do not call core APIs concurrently or retain callback pointers.

## 简单标准入口 / Managed interface

`examples/managed-terminal` 独立使用 `moto_freertos/terminal.h`，由闭源库管理 SDK 任务、认证、事件复制和 bulk TLS。客户只实现 board_driver 的端口。它用于只需要已开放主业务功能的新板移植。需要当前 App 通知、感应解锁、底图时，应采用 Core 结构；Managed 可在 start 前配置 `set_mirror` / `set_audio`，镜像要求 `config.network` 和真实视频能力，音频要求真实 sink；不在 P4 主工程中再次启动完整 managed 终端。

The separate managed example owns one primary session through the ABI 8 facade. Use it for new BSPs needing its exposed primary-session features. Current APP notifications, proximity and basemaps require Core integration. Managed mirror/audio can be configured before start using `set_mirror` / `set_audio`; mirror requires `config.network` and real video capability, and audio requires a real sink. Do not start a second complete managed terminal inside the full board firmware. Compiled snippets illustrate API contracts; they do not establish additional transports.

`moto_terminal_post` 可在托管所有者任务上调用当前实例已配置的 Core 功能，但不提供新增实例或共享 owner 的完整接线。两种入口共用 Core；当前 Managed 只管理自己的主实例，多 Core 实例由应用按 Core/`moto_network` 契约统一编排，不提供 Managed 主实例与外部 Core 实例直接组合的接入方案。

`moto_terminal_post` runs configured Core operations on the managed owner task; it is not a complete extra-instance or shared-owner integration. Both paths share Core. Managed currently owns its primary instance; applications coordinate multiple Core instances under the Core/`moto_network` contracts. There is no supported recipe for directly combining a managed primary with external Core instances.

## 生命周期 / Lifetime

端口上下文存活到销毁结束。事件按值复制，保存原 connection/session/request；执行前再核对过期和会话。只重试未被 SDK 接收的提交，不能重复执行车辆操作。退出时先停止输入和调用者，stop 返回 AGAIN 时保留句柄，成功后 destroy。底层 send/close 回调必须能完成 SDK 清理。

Keep contexts alive through destruction; copy events and preserve original session identifiers. Retry only unaccepted submissions, never repeat physical actions. Quiesce callers before stop/destroy, retaining the instance while stop returns AGAIN.

## SDK 与发布边界 / Distribution

`vendor/moto-sdk` 由导入脚本建立，始终被 Git 忽略。公开目录只包含应用、板级适配、示例、测试和许可证。字体为 Noto CJK 的 OFL 派生位图，LVGL 自带字体保持上游许可；未复制原项目系统字体或来源图片。

Only application, BSP, examples, tests and notices are public. Proprietary SDK headers/archives stay in ignored vendor storage. Never copy SDK src/ports or device-specific provisioning data into the repository.

## 地图数据 / Map data

根工程由 SDK owner 线程接收认证 TCP 地图包；完整校验后，在互斥量内替换显示数据。显示任务持锁读取，回调复制 Wi-Fi 路线与位置；导航结束清理内存。地图不包含 SDK 私有实现。

The SDK owner receives authenticated map transfers. Validated maps replace display state under a mutex; Wi-Fi route and position events are copied. Navigation end clears temporary memory. See [integration](OFFLINE_MAPS.en.md).

## 无线通道 / Wireless channels

AP 在启动时提供 DHCP，UDP 5000 用于发现、TCP 5004 承载主业务 TLS。BLE 配对引导与 Android 通知 / iOS ANCS 使用独立辅助 SDK/TLS 实例；两个实例在同一 owner 线程串行执行，共享持久化 owner 快照。蓝牙断开不终止主导航，业务断开不主动清理通知会话。UI 的 Wi-Fi / 蓝牙图标分别读取真实认证状态。两枚图标使用相同的 24 px 几何尺寸、2 px 线宽与状态色；未连接显示灰色斜线。公开参考仪表不内置无线图标，由 framebuffer 叠加层统一绘制一组；自定义仪表若自行绘制，仅在全屏视频/HUD 页面启用叠加层，首页小地图预览不重复叠加。

The AP starts at boot. UDP 5000 provides discovery; TCP 5004 carries authenticated business traffic. Optional BLE bootstrap and Android notifications / iOS ANCS use a separate SDK/TLS instance. One owner thread serializes both instances and shared durable owner records. Each radio icon reflects its own authenticated connection. Both use 24 px geometry, a 2 px stroke and the same state colors; disconnected radios are gray with a slash. The public reference instrument has no embedded radio glyphs, so the framebuffer draws one pair. If a custom instrument draws its own pair, enable the overlay only for fullscreen video/HUD, not for an inset home preview. Video or bulk cleanup preserves the AP and primary listener.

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

## SDK 网络所有权 / SDK network ownership

1.0.0 / revision 28 / ABI 8：根工程用 `moto_network` 的核心绑定管理主业务、独立镜像和 UDP 发现；managed 工程用 `config.network` 管理主业务。板端只提供网络就绪/代次快照与接口地址，BSD/lwIP 原语来自闭源 SDK 包，不复制其实现。其他芯片/网络栈实现同一公开原语，静态库仍需匹配目标 ABI。地图和 bulk 仍是独立任务通道。

1.0.0 / revision 28 / ABI 8 uses SDK-owned networking in both examples: core primary/mirror binding in the full app and config.network in the managed app. The BSP supplies readiness/generation and interface address; the binary SDK supplies optional BSD/lwIP primitives. Other chips/stacks implement the same public port with matching target binaries. Maps and bulk retain separate task channels.

## 感应解锁 / Proximity unlock

BLE 辅助实例配置 proximity.load/save，在相同 SDK 所有者任务每 500 ms 读取对应连接 RSSI。校准按 owner 与安装标识的哈希持久化。控制队列保留来源槽、连接代次、会话与截止时间；完成回到原实例，断连只取消该来源。BLE 本地事件 56 显式映射到锁执行器，参考锁状态为 DEMO。详见 [感应解锁](PROXIMITY_UNLOCK.md)。

The BLE companion supplies proximity persistence and samples its own RSSI every 500 ms on the SDK owner task. Calibration is scoped by an owner/installation hash. Queued controls retain origin, connection generation, session and deadline; completion returns to that instance and disconnect cancels only that origin. Local event 56 explicitly maps to the lock actuator; reference lock state is DEMO. See [proximity unlock](PROXIMITY_UNLOCK.en.md).

## 车辆开关机 / Vehicle power

Wi-Fi 主实例的命令 55 显式映射到电源执行器。DEMO 只改变背光，通信保持；真实车辆需替换执行器和状态采集。详见 [车辆开关机](VEHICLE_POWER.md)。

Primary Wi-Fi command 55 explicitly maps to the power actuator. DEMO power changes backlight while communication stays alive; real products require actuators and observed telemetry. See [vehicle power](VEHICLE_POWER.en.md).

## 通知快照 / Notification snapshots

Android 通知在回调中用 `moto_event_get_notification` 复制成 `moto_notification`，UI 不再自行解析 CBOR；显示上限为 4 秒，断连/撤回仍清理。ANCS 使用独立解析器。代码入口见 [功能索引](FEATURES.md)。

Android callbacks copy `moto_notification` through `moto_event_get_notification` before borrowed data expires. The UI no longer parses CBOR; the four-second display limit and disconnect/removal cleanup remain. ANCS uses its own parser. See [feature entry points](FEATURES.en.md).

### r28 任务与存储 / Task and storage

每个 BLE 槽有 8 KiB 发送环。两条 Wi-Fi 连接直接使用网络端口，不分配 BLE 环。首次启动读一次 NVS 中的 35 或 67 字节记录，提交成功后更新共享快照。连接代次变化、会话关闭或截止时间已到时，丢弃旧回执。队列满时保留原结果，下一轮仅重试提交。矢量板使用 `commit_vector`，保留通道版本 25 和矢量能力 38。

Each BLE slot has an 8 KiB TX ring. The two Wi-Fi channels write directly to the network port. Boot reads the 35- or 67-byte record once. Only a committed write updates the shared snapshot. Discard receipts on generation change, closure or expiry. Retry only the saved result on backpressure. Vector-only maps use `commit_vector` with transport key 25 and vector capabilities at 38.

# 广告回执 / Advertising receipts

根工程默认关闭广告。硬件 SDK 包内 `examples/device/advertising.c` 演示 PNG 接收和校验。本仓库的 [NVS 回执存储](../examples/receipts/ad_receipts.c) 提供按广告 ID 查询、提交和消费的接口。使用前实现安全空闲判断、解码和显示，确认失败时停止播放。参阅[广告指南](https://oou.net/zh/docs/advertising)。

Advertising is disabled by default. The hardware SDK includes the PNG receiver `examples/device/advertising.c`. The [NVS example](../examples/receipts/ad_receipts.c) handles receipt lookup, commit and consumption. Provide safe-idle checks, decoding and display before enabling playback. Stop on failure. See [advertising](https://oou.net/en/docs/advertising).

NVS 示例的每条 blob 同时保存广告 UUID、哈希和消费位；commit 成功才返回成功。消费位在播放前写入；掉电后可能漏播，但不会重复播放。写入失败状态不明确时停止播放，重启/重开存储再读取结果。64 条容量满时明确失败，不自动驱逐旧回执。量产需要约定有效期/保留策略、容量和存储耐久性；不要解绑时清除回执。

Each NVS blob contains UUID, hash and consumed bit. Success requires commit; consumption precedes playback, allowing a missed play on power loss but preventing replay. Ambiguous failures stop playback until reopening storage. The sample refuses new entries at 64 receipts. Production needs retention, capacity and endurance design. Never clear receipts on unbind.

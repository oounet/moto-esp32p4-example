# Proximity unlock

[中文](PROXIMITY_UNLOCK.md)

The full application uses ABI 14 core APIs. Model authorization grants `vehicle.proximity.unlock` (bit 11) through verified signed configuration. Local support bits cannot grant cloud permissions.

## Proximity unlock

`main/terminal.c` registers `moto_proximity_port` on the separate BLE companion. Every 500 ms it reads RSSI from that NimBLE connection and calls `moto_proximity_sample`. Failed reads supply an invalid sample to interrupt the approach decision. The SDK owns filtering, calibration messages and timeouts; the application does not estimate distance itself.

The user starts stable sampling at about two metres through the APP. Activation succeeds only after the terminal confirms durable storage. `proximity_load/save` stores an NVS record scoped by a hash of the owner and APP installation identity. Read/commit failures return errors. Body obstruction, orientation and surroundings affect RSSI; it is not precise two-metre ranging. Test approach, departure, lingering, disconnect and manual locking on the target board.

The SDK-local `MOTO_PROXIMITY_UNLOCK_TRIGGER` event (56) enters the control queue; it is not a phone-sendable unlock command. Jobs retain origin, connection generation, session and deadline, and complete on their original SDK instance. Wi-Fi disconnect does not cancel BLE-origin work. Disconnecting that BLE connection prevents stale work from entering a new session. Successful manual locking calls `moto_proximity_reset` to require departure before another approach.

## Entry points and acceptance

The BLE companion in this application handles pairing, notifications and proximity unlock. Complete proximity actions on their original BLE instance. The primary Wi-Fi connection reports vehicle state. With only the companion connected, the phone cannot subscribe to lock readings. For a Bluetooth-only instrument, start with the [single Bluetooth example](https://oou.net/en/docs/bluetooth-only).

On an authenticated, authorized vehicle data connection, either manual lock control (bit 3) or proximity unlock (bit 11) permits subscribing to lock state (field 3). Proximity alone does not permit manual control. The reference uses DEMO values. In production, connect the actuator and wait for the controller to confirm the result. Report the observed lock state as 0 for unlocked, 1 for locked, or unknown if unavailable.

See [validation](VALIDATION.md) for builds and host checks. Test calibration persistence, stale-session isolation, actual execution failures, timeouts, duplicate actions and phone background reconnection on hardware. Compilation does not establish physical unlocking. See [vehicle power](VEHICLE_POWER.en.md) for power commands.

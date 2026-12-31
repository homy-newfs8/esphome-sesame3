# Changelog

## [v0.32.0] 2026-12-31
- Support ESPHome 2026.12
- Stability update
- sesame_ble is back. But cannot co-exists in one config file. Please use separate configs.
  - Example file splitted to sesame.yaml and scan.yaml

## [v0.31.3] 2026-12-05
- Link failure on ESP32C6 with native esp-idf toolchain fixed

## [v0.31.2] 2026-11-29
- ESPHome 2026.11 warning fix

## [v0.31.1] 2026-11-07
- Move mandatory build options to component setup script, removed from example and README.

## [v0.31.0] 2026-08-23
- Bump libsesame3bt to 0.50.0

## [v0.30.0] 2026-08-15
- Bump libsesame3bt version.

## [v0.29.1] 2026-08-12
- If a new lock state is not received for 3 seconds while in the LOCK_STATE_LOCKING or LOCK_STATE_UNLOCKING state, the last lock state is republished.

## [v0.29.0] 2026-08-10
- When sending a command to the SESAME lock device, the lock state is set to "LOCKING" or "UNLOCKING" until the actual state is received.

## [v0.28.3] 2026-08-08
- Fix Bot2/3, Bike2 status handling.

## [v0.28.2] 2026-07-23
- Fix `sesame_bot_3` support.
- Compilation problem of `sesame_ble` fixed (still cannot use with `esp-idf`).

## [v0.28.1] 2026-06-30
- Bump libsesame3bt version (improve connection stability when using the history feature).

## [v0.28.0] 2026-05-31
- Add `history_scaled_voltage2`, `history_battery_pct2`, `history_extra` to lock.
- Add `all_history_*` params to lock.
- Add model types: `sesame_5_us`, `sesame_6`, `sesame_6_pro`, `open_sensor_2`, `sesame_touch_2`, `sesame_touch_2_pro`, `sesame_face_2`, `sesame_face_2_pro`, `sesame_face_2_ai`, `sesame_face_2_pro_ai`, `sesame_bot_3`
- Reduced unnecessary history request messages (improving connection stability).

## [v0.27.1] 2026-04-12
- More ESPHome 2026.4.0 compatibility

## [v0.27.0] 2026-04-11
- Bump dependend libraries
- Align bot run() parameter type to libsesame3bt

## [v0.26.2] 2026-03-22
- API added for compatibility with ESPHome 2026.3

## [v0.26.1] 2026-02-15
- Improved connectivity when used with esphome-sesame_server
- Do not use deprecated CORE.using_esp_idf
- Set the state to disconnected if an asynchronous connection cannot be started.

## [v0.26.0] 2026-01-03
- Add `history_scaled_voltage` and `history_battery_pct` to `lock:` object.

## [v0.25.1] 2025-12-13
- Fix UUID history_tag not retrieved for operation by updated devices (Touch / Remote / Face).
- Add `sesame_face_pro_ai`, `sesame_face_ai` symbols.

## [v0.25.0] 2025-11-05
- Support esp-idf framework
- Rename `trigger_type` to `history_tag_type`.
- Add `lock/unlock` method overloads.

## [v0.24.0] 2025-10-25
- Update README for ESPHome 2025.10.0 or later.
- Deprecate `unknown_state_alternative` option for lock.
- Bump libsesame3bt libraries

## [v0.23.0] 2025-09-19
- In case of a connection error or unexpected disconnection, battery-related sensors will immediately be issued with an `UNKNOWN` status.
- When a lock becomes "UNKNOWN", the "UNKNOWN" state is issued to history-related sensors.

## [v0.22.1] 2025-09-16
- Bump sesame_ble dependency version aligned to sesame component.

## [v0.22.0] 2025-09-15
- For SESAME OS3 devices, it is no longer necessary to specify the Bluetooth address, you can specify the UUID instead.
- Fix Remote, Bot 2 battery voltage (was doubled).
- SESAME bike 2 supported.
- Support Aug 2025 version of SESAME bot 2 and bike 2

## [v0.21.0] 2025-09-10
- Fix insufficient dependent library declaration in `sesame_ble`

## [v0.20.0] 2025-09-07
- Add `battery_critical` binary_sensor to sesame component
- `is_critical` status of SESAME 5 / PRO is reflected to lock status `JAMMED`

## [v0.19.0] 2025-08-10
- Support ESPHome 2025.7.0 (Arduino ESP32 3.x)
	(fixes #9)

## [v0.18.1] 2025-06-14
- Add ESPHome minimum version validation

## [v0.18.0] 2025-06-08
- Support SESAME Face / PRO
- Support new History TAG format for SESAME May 2025 update

## [v0.17.0] 2025-05-31
- Make `update()` callable from lambda (was mistakenly made private).
- Improved compatibility with [esphome-sesame_server](https://github.com/homy-newfs8/esphome-sesame_server).
	You can now connect to SESAME Touch/Remote devices registered on the server.
- When using dual-role, use [esphome-sesame_server](https://github.com/homy-newfs8/esphome-sesame_server) v0.2.0 or later.

## [v0.16.1] 2025-05-10

- Fix connection instability.

## [v0.16.0] 2025-05-05

- Add `fast_notify` option to `lock` devices.

## [v0.15.0] 2025-04-05

- Use NimBLE-Arduino async connection functionality, connecting operation stability improved
- Incorporate SESAME 4 history retrieval patches (#6)

## [v0.14.1] 2025-03-20

- Fix boot loop on ESP32 S3

## [v0.14.0] 2025-03-01

- SESAME Locks history retrieval sequence changed
- SESAME bot (not Bot2) history and status handling improved
- Properly handle JAM detection timeout (SESAME 3/4)
- Documentation modification to README History type table
	- DRIVE_LOCKED/DRIVE_UNLOCKED was observed on SESAME 4
	- Added BLE_CLICK

## [v0.13.0] 2024-12-30

- Auto import libsesamebt3 library

## [v0.12.0] 2024-12-30

- Bump NimBLE-Arduino version to 2.1.2
- Bump libsesame3bt version to 0.21.0
- Change timeout setting (`connection_timeout`, `unknown_state_timeout`) precision to milliseconds (was seconds)

## [v0.11.0] 2024-09-14

- Support SESAME Bot 2.
- Add bot keyword for Bot devices.

## [v0.10.0] 2024-04-29

- Big YAML schema change (see README).
- Support SESAME Touch / Touch PRO / Bike 2 / Open Sensor (Tested only on Touch. Please report other devices).
- Add option
	- always_connect
	- update_interval

## [v0.9.0] 2024-04-04

- Update libsesame3bt library to 0.16.0
- Added some options (see README)
	- timeout
	- connection_sensor
	- unknown_state_alternative
	- unknown_state_timeout
	- connect_retry_limit
- action `lock`, `unlock`, `open` can accept `string` directory (no need to `c_str()`).

## [v0.8.0] 2024-03-03

- Start BLE connection according to `setup_priority` (was start connecton too early).
- Strictly check conflicts with other BLE modules.

## [v0.7.2] 2024-02-07

- Enhance YAML validation.

## [v0.7.1] 2024-02-06

- Make setup_priority customizable by yaml.
- Update README slightly.

## [v0.7.0] 2023-12-02

- Add history TAG / type sensors.

## [v0.6.0] 2023-11-22

- Embed the battery sensor functionality into the sesame_lock component itself (no need to define the sensor externally).

## [v0.5.0] 2023-11-11

- Add battery reporting functions. See README for usage.

## [v0.4.0] 2023-09-30

- Add `sesame_ble` module. See README for usage.

## [v0.3.0] 2023-09-18

### Major changes

- Add `tag` configuration parameter, specifying tag string recorded in SESAME history (default: "ESPHome").
- Add `lock(const char*)` / `unlock(const char *)` / `open(const char *)` functions (which can be called from lambdas).

## [v0.2.0] 2023-09-14

### Major changes

- SESAME 5 / SESAME 5 PRO / SESAME bot / SESAME bike support

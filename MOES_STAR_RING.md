# Moes Star Ring 1G & 2G Dimmer Firmware (`_TZE204_hlx9tnzb` & `_TZE204_zenj4lxv`)

Custom Zigbee router firmware for **Moes Star Ring** 1-gang (`_TZE204_hlx9tnzb` / `ZS-SR-EUD-1`) and 2-gang (`_TZE204_zenj4lxv` / `ZS-SR-EUD-2`) wall dimmers built around the Telink **ZT2S (`TLSR8258`)** Zigbee module paired with the closed-source **Tuya secondary MCU (`3.0.10`)** (`SWQ-XH-03TB` PCB, 9600 baud UART on `B1`/`B7`).

Built on **[romasku/tuya-zigbee-switch](https://github.com/romasku/tuya-zigbee-switch)** and **[@patapovich's PR #558](https://github.com/romasku/tuya-zigbee-switch/pull/558)** (`secondary-mcu-dimmer`).

> **Warning — Check Your Zigbee Manufacturer ID First**
>
> Moes sells multiple hardware revisions under the same Star Ring product name. Confirm in Zigbee2MQTT (`About` / `Manufacturer`) that your switch reports **`_TZE204_hlx9tnzb`** (1-gang) or **`_TZE204_zenj4lxv`** (2-gang) before flashing. Flashing an incompatible device can soft-brick it (wired Telink SWS recovery required).

---

## Why Use This Firmware (Honest Expectations)

Compared to stock Tuya firmware, this custom firmware:

- **Eliminates Zigbee mesh flooding** caused by stock Tuya reporting/traffic.
- **Uses native Zigbee clusters** (`genOnOff`, `genLevelCtrl`, min/max level, and mains power-loss recovery `power_on_behavior`) in Zigbee2MQTT / ZHA instead of proprietary Tuya DP converters.
- **Adds reliability fixes for Telink + Tuya Secondary MCU `3.0.10`:**
  - Fixes a 268.4 s `hal_millis()` wraparound bug in `src/telink/hal/timer.c` and recovers stalled UART RX via `drv_uart_exceptionProcess()` polling (`src/telink/hal/uart.c`).
  - Adds a 1000 ms ACK timeout on `TUYA_DP_TYPE_VALUE` writes and cancels pending level writes when switched off locally (`src/zigbee/tuya_secondary_mcu.c`).
  - Reorders `first_contact()` (`0x0B` -> `0x28` -> `0x02`) to query MCU state and push network status on connect (`src/zigbee/tuya_mcu_app.c`).
  - Tracks MCU-confirmed ON state, re-applies cold-on brightness writes after ~1600 ms (past MCU `3.0.10`'s short fade-in window), retries unacked level changes, and reconciles state via `dp_attr_query_all()` after holdoff (`src/zigbee/dimmer_cluster.c`).
  - Coalesces rapid slider drags / command bursts (`v1.1.4`): tracks in-flight/queued DP writes (`tuya_secondary_mcu_dp_pending()`) and retries stale held reports (`level_stale_risk`) so rapid brightness bursts settle at the final requested value instead of stalling.

**Caveat:** This is dramatically more reliable than stock firmware and gives these dimmers a second life, though it cannot override hardware/firmware bugs inside the closed-source secondary triac MCU (`3.0.10`). See [Important Settings & Known Quirks](#important-settings--known-quirks) below.

---

## Supported Models

| Device | Stock Zigbee ID | Custom `zigbeeModel` | Exposed Model | Custom `imageType` | `device_config` |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Moes Star Ring 1-gang dimmer | `TS0601` / `_TZE204_hlx9tnzb` | `Moes-SR-Dim1` | `ZS-SR-EUD-1` | `47122` (`0xB812`) | `hlx9tnzb;Moes-SR-Dim1;Y9600;DM1;M;` |
| Moes Star Ring 2-gang dimmer | `TS0601` / `_TZE204_zenj4lxv` | `Moes-SR-Dim2` | `ZS-SR-EUD-2` | `47123` (`0xB813`) | `zenj4lxv;Moes-SR-Dim2;Y9600;DM2;M;` |

Stock Tuya `manufacturerCode` / `imageType`: `4417` / `54179`.

---

## Flashing via Zigbee2MQTT OTA (Stock Tuya -> Custom)

> **Back up / note:** Flashing custom firmware overwrites the factory Telink image. Restoring factory firmware requires a wired dump/flash via SWS (see [docs/flashing/telink.md](./docs/flashing/telink.md)).

### 1. Add External Converters
Ensure external converters are enabled in Zigbee2MQTT, and place both files into Z2M's `external_converters` directory (or add them via the Z2M UI):

- **[`tuya_with_ota.js`](https://raw.githubusercontent.com/fixing-what-works/tuya-zigbee-switch/moes-star-ring/zigbee2mqtt/converters/tuya_with_ota.js)** — exposes OTA on the stock Tuya `TS0601_dimmer_1_gang_1` / `TS0601_dimmer_2` devices *(only needed while converting from stock Tuya)*.
- **[`switch_custom.js`](https://raw.githubusercontent.com/fixing-what-works/tuya-zigbee-switch/moes-star-ring/zigbee2mqtt/converters/switch_custom.js)** — supports the converted `Moes-SR-Dim1` (`ZS-SR-EUD-1`) and `Moes-SR-Dim2` (`ZS-SR-EUD-2`) firmware.

*(If you are running Zigbee2MQTT v1.x, use the `zigbee2mqtt/converters_v1/` variants instead.)*

### 2. Set the OTA Index Override in Z2M UI
In the Zigbee2MQTT web UI go to **Settings -> OTA updates -> OTA index override file name** and set:

```text
https://raw.githubusercontent.com/fixing-what-works/tuya-zigbee-switch/moes-star-ring/zigbee2mqtt/ota/index_moes_star_ring.json
```

> **Also running regular `romasku/tuya-zigbee-switch` router switches?** Use the auto-merged router index instead to receive OTA updates for both upstream router switches and these Moes dimmers from one URL:
> `https://raw.githubusercontent.com/fixing-what-works/tuya-zigbee-switch/ota-merged/index_router_merged.json`

> **Tip:** Set this in the Z2M UI rather than editing `configuration.yaml` while Z2M is running (Z2M overwrites runtime changes to `configuration.yaml` on shutdown/restart).

### 3. Restart Zigbee2MQTT
Restart Zigbee2MQTT so both external converters and the custom OTA index are loaded.

### 4. Check & Flash One Switch at a Time
1. Open the **OTA** tab in Zigbee2MQTT and click **Check for updates**.
2. Start the update **on one dimmer at a time** — do not run concurrent OTA transfers on the same Zigbee coordinator.
3. Wait for the OTA transfer and reboot to complete.
4. If the switch does not automatically rejoin, enable **Permit join** in Z2M.
5. Once online as `ZS-SR-EUD-1` / `ZS-SR-EUD-2`, click **Interview (`i`)** and **Reconfigure** in Z2M so endpoints and `genOnOff`/`genLevelCtrl` reporting bind cleanly.

> **Tip — Faster OTA transfers:** Setting `ota.image_block_response_delay` to `100` in Zigbee2MQTT's OTA settings noticeably speeds up firmware uploads.

### Force Re-flashing / Updating Existing Custom Firmware / Wired Recovery
- **Force re-flash (custom -> custom):** Temporarily point Z2M's OTA index override to:
  ```text
  https://raw.githubusercontent.com/fixing-what-works/tuya-zigbee-switch/moes-star-ring/zigbee2mqtt/ota/index_moes_star_ring-FORCE.json
  ```
- **Wired Telink flashing / recovery:** Download the `.bin` image for your model from the **[GitHub Releases](https://github.com/fixing-what-works/tuya-zigbee-switch/releases/latest)** and follow [docs/flashing/telink.md](./docs/flashing/telink.md).
- **Cleanup after migration:** Once all dimmers are converted, you can remove `tuya_with_ota.js` and clear the custom OTA index override if you want to return to stock Z2M OTA behavior (keep `switch_custom.js` installed).

---

## Important Settings & Known Quirks

1. **Leave Z2M `Transition` blank**
   In Z2M device settings/exposes, leaving `Transition` blank lets Z2M send `genOnOff.on` (which honors `on_level`). Setting `Transition` to `0` or `1` makes Z2M send `moveToLevelWithOnOff(last_level)` instead, which bypasses `on_level`.
2. **Keep `switch_type` set to `toggle` (`0`)**
   On these Moes dimmers, Tuya DP 4 controls `light_type` (`0=LED`, `1=incandescent`, `2=halogen`) rather than an external mechanical switch type. Leave `switch_type` on `toggle`.
3. **Closed-source secondary MCU (`3.0.10`) behavior**
   - The secondary dimming MCU is separate from the Telink ZT2S chip and cannot be flashed over Zigbee OTA.
   - `MCU 3.0.10` executes a hardcoded, constant-speed linear fade-in/out (~5–6 s for `0% ↔ 100%`). While fading in from `OFF`, it **ignores incoming `DP 2` brightness writes** — up to **~6.5 s** when waking from `100%` (intermittent at `2–4 s`, consistently reliable at `6.5 s`).
   - Because Home Assistant optimistically updates the UI brightness slider immediately, the UI can show the requested level even while the physical LED remains stuck at the previous brightness.
   - The Telink firmware intentionally keeps its internal cold-on retry short (~1600 ms) rather than hiding a blind `6.5 s` timer inside the switch, which could fight manual wall-switch presses or collide with user input bursts.
   - Because MCU `3.0.10` ignores brightness writes while OFF and always wakes up at its last remembered brightness first, instant flash-free `on_level` is not possible (fixed `on_level` values `1..254` are not verified on hardware; leaving `on_level` on `previous` / `255` is recommended).
   - If a unit's physical touch ring ever stops responding, cycling mains power at the breaker resets the secondary MCU.
4. **Ring LED keeps flashing after OTA / join**
   Even with network status pushed on startup, the ring LED often keeps flashing after an OTA update or rejoin. A quick mains power cycle (at the breaker) clears the flashing LED.
5. **Re-pairing / Zigbee rejoin sequence**
   The upstream `romasku/tuya-zigbee-switch` 10-press rejoin sequence does **not** work on these dimmers because the touch buttons are handled by the secondary Tuya MCU (`3.0.10`), not directly by the Telink chip. Use the original Moes/Tuya sequence instead: **press any button 5 times, then press and hold on the 6th press** until the LED flashes to enter pairing mode.

### Recommended Automation Patterns (Home Assistant / Node-RED)

- **Pre-park before auto-off:** Before an automated turn-off (e.g. motion or presence timeout), dim any bright light down to a low level safely above your LED's turn-on floor (such as `15–16%`), wait **`~5 s`** for the ramp-down to finish and be saved by the MCU, then send `OFF`. On the next turn-on the dimmer wakes at that low level with no `100%` flash and finishes its short fade-in in `~1–2 s`.
  - *(Note: In Home Assistant scripts, snapshot whether a light is `ON` and bright **before** sending the park dim command — HA immediately updates the entity's `brightness` attribute when the service is called.)*
- **Staged retries on cold-ON when dimming down:** For dim scenes (evening/night), send the target brightness on turn-on, re-apply at **`+2 s`** (fast catch after a parked `15–16%` off), and re-apply again at **`+6.5–7 s`** (guaranteed safety net if the switch was previously turned off manually at `100%`). When ramping **UP** to `100%`, a single **`2 s`** retry is usually sufficient.
- **2-gang dimmers:** Stagger commands between L1 and L2 by **`~500 ms`** because both channels share one secondary MCU.

---

## Credits

- Upstream firmware framework: **[romasku/tuya-zigbee-switch](https://github.com/romasku/tuya-zigbee-switch)**
- Secondary Tuya MCU dimmer support: **[@patapovich — PR #558](https://github.com/romasku/tuya-zigbee-switch/pull/558)**

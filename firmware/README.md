<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# AI Passport Mic Firmware

This firmware turns a FoloToy AI Passport into a **wireless microphone for a Mac**. On the
Mac, the [AI Passport Mic app](https://github.com/zhouhao4221/aipassportmic) receives live Opus
audio over BLE, decodes it, and feeds its built-in virtual microphone, `AI Passport Mic`. Any dictation
tool or meeting app that selects `AI Passport Mic` can then use it, even with the MacBook lid
closed. No separate BlackHole install is needed.

The Mac app derives from BeanMic, which was written for the Anker soundcore Work (D3200)
recorder. This firmware advertises as a D3200 and speaks the same BLE protocol and encryption,
so the app needs no device-specific changes.

## Usage

1. Flash the firmware (see **Flashing** below). On the Mac, install and start the AI Passport Mic app, enter
   your administrator password once when it offers to install the virtual microphone, then
   select `AI Passport Mic` as the input in System Settings or your dictation tool.
2. The app scans for and connects to **soundcore Work**. The top-left status turns blue
   (已连接, "connected").
3. Press **OK** to open the mic: the disk turns red, its outer ring follows the input level,
   and the screen shows a timer and whether audio is reaching the Mac. If a button shortcut
   is configured in the app, it also triggers the dictation tool.
4. Press **OK** again to close the mic. The app deletes the temporary recording.

The app's menu bar item or the keyboard `fn` key can also open/close the mic from the Mac;
the screen follows.

| Key | Action |
| --- | --- |
| OK click | Open / close the mic (works with the screen off); confirm a pairing request |
| Home, tap ▼ | Send Return to the focused Mac app after stopping capture. Requires the updated client, a shortcut binding and Accessibility permission. |
| Home, hold ▼ / tap ▲ | Device status / power settings |
| On the settings page ▲ / ▼ / OK | Select / change; long-press OK returns to the mic page |

While the screen is off or dimmed, ▲/▼ only wake it.

## Battery and BLE standby

The firmware checks two consecutive charge readings against cell voltage. Missing, unstable or contradictory samples show as `--`. The USB icon indicates a host connection. Check charge and voltage on the status screen after unplugging. Low-charge protection runs separately from the display filter.

The device requests a 15 ms interval and permission to skip up to four idle connection events. It keeps suitable parameters across capture starts and stops. If a live stream averages fewer than 20 frames per second with at least 30 retries over a window of at least 500 ms, the firmware requests a peripheral latency change between 0 and 4 to prompt rescheduling. It makes at most three recovery requests per stream. The host may reject them. Saved sleep timers remain unchanged. Measure screen-off current, wake-up charge and first-frame delay separately.

### Live audio diagnostics

With ATT MTU 179 or higher, each 20 ms audio frame fits in a single 176-byte notification. A busy sender releases the transmit lock before retrying so stop and status replies can proceed. If unsent audio falls more than 1.5 seconds behind, the sender keeps the latest 200 ms. This can leave a gap in speech during sustained congestion.

At 115200 baud, compare the five-second `live sent=` reports against the Mac log. The counters track frames accepted by the BLE stack, retries and skipped frames in the current stream. A healthy stream averages 250 frames per five seconds. Check the Mac frame count separately to confirm delivery.

### Sleep diagnostics

Read the USB serial console at 115200 baud and filter for `sleep_diag`. The device prints the last eight attempts at boot, on USB attachment and once per minute while attached. Unplug USB for automatic standby tests. Use **Sleep now** for a manual test with USB attached. After waking, reconnect and compare the sequence numbers. Records live in the `mic_sleep` NVS namespace. Polling does not write to flash.

- `attempts` counts uncancelled requests. `confirmed` counts subsequent deep-sleep resets. `reason` values 1–4 mean disconnected, connected idle, low battery and manual.
- `stage` values 0–3 mean preparation started, button cleanup failed, display lock failed and ready to call deep sleep. Only `deep=1` confirms wake from deep sleep. `elapsed_ms` estimates time from the final checkpoint to the next boot, including flash write and transition overhead. A negative value means unavailable.
- `reset` is the ESP-IDF reset reason and `wake` is the wake cause bitmask. `gpio` is GPIO0 after button cleanup. Error bits 0–5 cover GPIO wake setup, gauge, codec, I2S, I2C and display. `up_s`, `soc`, `mv` and `usb` describe the device before sleep. Power loss may interrupt logging. These records cannot measure current.

## Screens

The UI is dark and shows one thing per page. Every page has Bluetooth status at the top left
and battery at the top right (with a bolt when powered over USB). UI text is Chinese.

- **Mic page**: the large disk is the microphone — grey when closed, red with a timer while
  live, amber when paused — and its outer ring moves with the sound. Below it is the delivery
  status; the bottom line shows key hints, replaced by short amber notices.
- **Device status**: link, encryption and MTU, RSSI and connection interval, battery and
  voltage, power source, total mic time since boot, MAC, firmware version.
- **Power settings**: screen-on time, sleep when disconnected, sleep when connected but idle,
  sleep now; the footer shows when the device will sleep. Settings persist in NVS.
- **Pairing request** and **sleep notice** overlays. A key press during the two-second sleep
  window cancels sleep (except for an empty battery). If the screen is already off, it stays off during disconnected or idle sleep transitions. Only a button wakes the device from deep sleep.

Other pages return to the mic page after 20 s without input.

## Battery life and low power

| State | Behaviour |
| --- | --- |
| Screen on | Stays bright while the mic is open. Closing the mic restarts the screen timer (15 s by default), followed by 10 s dimmed before the screen turns off. |
| Screen off | Backlight off; panel Sleep In; LVGL paused; keys polled every 100 ms instead of 5 ms; with the mic closed no PM lock is held, so the CPU scales down and light-sleeps automatically; BLE modem sleep, 15 ms connection interval requested when idle, advertising slowed to 500–700 ms after 60 s disconnected |
| Mic live | ES8311 and the Opus encoder run only now, with the CPU locked to maximum frequency; 15 ms connection interval requested; audio stays in a few seconds of RAM and is never written to flash |
| Deep sleep | After 5 min disconnected, 30 min connected but idle (15/30/60 min or never), or at ≤2 % battery; any key wakes it, and that key press does not open the mic |

It never deep-sleeps while the mic is live, while a pairing confirmation is pending, or while
connected to a computer's USB port. If the mic is open but no Mac is receiving it, it closes
automatically after 60 s.

Connection and advertising intervals are requests; macOS makes the final choice. After waking
from deep sleep the device advertises again and the app reconnects (its retry back-off is at
most 15 s).

## Protocol behaviour expected by the Mac app

- OK opens the mic: push `18 82 01` and `1A 06 <fileId>`; the app requests a `1A 07`
  realtime stream.
- OK closes the mic: end the recording, push `18 82 00` with its duration, and send `1A 0A`
  after the remaining frames. The app then reads device info (no longer recording) and deletes
  the temporary file with `1A 10`.
- `18 82 01 / 02 / 00` from the Mac start, pause, and end.
- If a realtime request starts more than 1.5 s behind the newest audio (taking over a live
  session after reconnecting), only the newest 200 ms are sent, so stale audio never reaches
  the Mac.
- Audio is 16 kHz mono Opus (SILK wideband, 20 ms frames, 16 kbps), AES-CTR encrypted per
  frame when an ECDH session exists — the same as the reference firmware.
- Not supported: OTA, Wi-Fi bulk export (`1A 05` fails because nothing is stored), and offline
  download of finished recordings.

## Layout

| File | Role |
| --- | --- |
| `main/main.c` | Boot, key routing, screen on/dim/off state machine, PM locks, deep sleep, settings persistence |
| `main/mic_core.*` | D3200 command dispatch, mic state machine, realtime streaming task, link-parameter switching, orphan auto-close |
| `main/mic_store.*` | RAM-only recording table and realtime start policy (plain C, host-tested) |
| `main/mic_policy.*` | Screen and sleep policy plus setting options (plain C, host-tested) |
| `main/mic_ui.*` | LVGL UI |
| `main/sc_*` | D3200 protocol, crypto, BLE peripheral and Opus capture from the reference firmware |
| `components/bsp` | Adds `bsp_button_set_idle_poll()` (slow key polling while the screen is off) and `bsp_display_set_sleep()` (recoverable panel sleep) |
| `assets/fonts/mic_font_*.c` | Alibaba PuHuiTi 3.0 UI subsets generated by `tools/gen_mic_fonts.py` |

## Flashing

For an 8 MB ESP32-C3 with the original bootloader, Up-key recovery entry and a compatible partition table, verify the 3 MiB factory slot at `0x10000`, cardid at `0x356000` and Recovery at `0x700000`. Stop if the layout differs or is unknown. This application update cannot provision recovery on a blank board.

Activate ESP-IDF 5.5.3 in this directory and replace PORT with the verified port. Use app-flash to preserve the bootloader, partition table, NVS and recovery partition. Avoid full erase and merged-image flashing.

```bash
idf.py build
idf.py -p PORT app-flash
```

Follow the [Doubao guide](../docs/firmwares/ai-passport-mic/README.md) to test both start and stop. Battery life still requires measurement.

## Verification status

Use `./tools/validate.sh --static` for source checks and host tests and `./tools/validate.sh --firmware` for build validation. Earlier hardware tests used a release app image with modified connection parameters. Retest a fresh build separately. Use only on hardware you own for interoperability. This project is independent of soundcore and Anker.

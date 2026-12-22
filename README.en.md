# AI Passport Mic

[简体中文](README.md) · [Builds](https://github.com/zhouhao4221/aipassportmic/actions/workflows/build.yml) · [Doubao setup](docs/firmwares/ai-passport-mic/README.md) · [Firmware](firmware/README.md)

**Use a FoloToy AI Passport as a wireless Mac microphone.** Press OK once to start dictating in a text field and once more to finish. For calls, select `AI Passport Mic` in your meeting app.

With both components updated and a button shortcut enabled, press OK to stop dictation. Wait for the text, check focus, then tap ▼ on the mic page to send Return to the active window. Hold ▼ for device status. When dimmed or off, the first tap only wakes the screen.

The AI Passport firmware, device integration and bundled virtual microphone driver come from Le Wang’s [lewangdev/aipassportmic](https://github.com/lewangdev/aipassportmic/tree/main). This repository is a direct fork of Jiayuan Zhang’s [forrestchang/beanmic](https://github.com/forrestchang/beanmic). The [merge](https://github.com/zhouhao4221/aipassportmic/commit/e5a275c) preserves both projects’ histories.

## Downloads

[Latest release](https://github.com/zhouhao4221/aipassportmic/releases/latest) · [v1.2.11 release notes](https://github.com/zhouhao4221/aipassportmic/releases/tag/v1.2.11) · [SHA256SUMS](https://github.com/zhouhao4221/aipassportmic/releases/download/v1.2.11/SHA256SUMS)

Update both components and wait for the client to report readiness before pressing OK.

| v1.2.11 download | Installation |
| --- | --- |
| [Mac client](https://github.com/zhouhao4221/aipassportmic/releases/download/v1.2.11/AI-Passport-Mic-macOS-arm64.zip) | Apple silicon, macOS 14 or later. Unzip and move `AI Passport Mic.app` to Applications. The archive includes the driver source. |
| [ESP32-C3 firmware](https://github.com/zhouhao4221/aipassportmic/releases/download/v1.2.11/AI-Passport-Mic-ESP32-C3.zip) | FoloToy AI Passport with 8 MB flash. Extract `AI-Passport-Mic.bin` and follow the partition checks below. Never flash a D3200 recorder. |

Run `shasum -a 256 -c SHA256SUMS` in the directory containing both archives and the checksum file. The Mac app is ad-hoc signed and has no Apple notarization. Verify the source before installation. If Doubao shortcuts stop working after an update, remove the old Accessibility entry and add the new app.

Code pushes to main build the app and firmware separately. Documentation-only updates are skipped. Maintainers can also choose **Run workflow**. Artifacts expire after 30 days.

## Set up the device

Skip flashing if your Passport already has microphone firmware or if you use a D3200 recorder. For an AI Passport update, first verify the [partition layout](firmware/docs/development/engineering/firmware-layout.md), existing recovery bootloader, 8 MB flash and 3 MiB factory slot at `0x10000`. Stop if any detail is unknown. With esptool 4.x installed, replace PORT with the verified USB port and run the following from the extracted firmware directory.

```bash
python3 -m serial.tools.list_ports -v
python3 -m esptool --chip esp32c3 --port PORT write_flash 0x10000 AI-Passport-Mic.bin
python3 -m esptool --chip esp32c3 --port PORT verify_flash 0x10000 AI-Passport-Mic.bin
```

Never write this app at zero or erase the chip. Keep the bootloader, partition table, NVS, device identity and Recovery intact. This image cannot provision a blank device.

## Start dictating

This firmware advertises over Bluetooth as `soundcore Work`. The Mac audio input is named `AI Passport Mic`. Let the client discover the device automatically and wait for its ready status. macOS can show a Bluetooth connection before service discovery finishes.

1. Quit competing clients, launch AI Passport Mic and approve the bundled driver installation. This needs administrator access and briefly restarts Mac audio. Allow Bluetooth and wait until the device is ready.
2. Choose **AI Passport Mic** in the target software. Use microphone-only mode for audio without a shortcut.
3. For Doubao, set the client button to single-tap fn and allow Accessibility. In macOS Keyboard settings set the Globe action to Do Nothing.
4. In Doubao, set hold to left Option, toggle to fn and the microphone to AI Passport Mic. Test OK twice in a blank document. See the [setup and troubleshooting guide](docs/firmwares/ai-passport-mic/README.md).

## v1.2.11 Bluetooth recovery and an awake screen during capture

**Update the device firmware** for both changes. Update the Mac client as well for Doubao shortcuts and the ▼ Return key.

- **Screen.** The screen stays bright while the mic is open. Closing the mic restarts the selected 15, 30 or 60 second timer, followed by 10 seconds of dimming before the display turns off. Low-battery protection still applies. The battery cost of extended capture has not been measured.
- **Bluetooth.** Queued audio could delay the stop notification. The firmware now releases the transmit lock before retrying congested live notifications and keeps working connection parameters. Sustained low throughput with repeated retries triggers up to three renegotiation requests per stream. The host may decline them. If the backlog exceeds 1.5 seconds, the sender jumps to the most recent 200 ms, so some words may be lost. See [live audio diagnostics](firmware/README.md#live-audio-diagnostics).
- **Doubao.** On macOS 14.2 or later with Doubao selected, the built-in virtual mic and the fn binding, OK reuses active dictation. On stop or disconnect, the client sends fn only if Doubao is still using that mic. Other bindings skip the shortcut on disconnect, so you may need to stop dictation manually.
- **Battery and buttons.** The device shows `--` for conflicting charge and voltage readings. The Mac displays the reported percentage. Hold ▼ on the mic page for device status. Tap ▼ after capture stops to send Return.

### Device tests

| Test on one AI Passport | First frame | Result |
| --- | ---: | --- |
| OK with the screen off, 55.7 seconds of capture | 120 ms | All 2,786 frames arrived. No screen-off event during capture. The display turned off about 40 seconds after stop. |
| Six more sessions of 2.1–9.2 seconds each | 88–90 ms | All six ended normally with no stalls or reconnects in the Mac log. |

Timing starts at the Mac start event and ends at the first frame in the virtual mic. An earlier congestion test skipped 396 frames (about 7.9 seconds) before recovery. Results can vary with radio conditions. Tests used local builds. The release packages use the same source from [Actions build 8bdc280](https://github.com/zhouhao4221/aipassportmic/actions/runs/51025780545).

## v1.2.3 reconnect changes and device tests

Earlier tests showed a roughly three-second delay during both handshake and first-frame delivery, even at a 15 ms connection interval.

- The firmware waits for initial link negotiation, then requests 15 ms and checks the actual interval. It backs off between attempts, with up to six requests per round.
- For idle devices reporting firmware `01.00`, a handshake taking at least two seconds triggers up to two retries before the client reports readiness. This may increase setup time.

We simulated a 3,106 ms handshake delay on one AI Passport and observed automatic reconnection. About seven minutes after readiness, we used OK for two Doubao dictation sessions.

| Session | First frame | Duration | Frames received by the Mac |
| --- | ---: | ---: | ---: |
| First after automatic reconnection | **103 ms** | 4.0 s | 200 |
| Next | **93 ms** | 2.5 s | 126 |

Both produced text. Doubao stopped listening after the test. Timing starts when the Mac receives the start event and ends at the first frame delivered to the virtual microphone. It excludes transcription and text insertion. Neither trial reproduced the three-second delay. Consistent recovery from naturally occurring slow links remains unverified.

Tests used firmware `f59615b` and a locally built client from `c871002`. Both [release builds](https://github.com/zhouhao4221/aipassportmic/actions/runs/50738613464) use `c871002`, with identical firmware source to the tested version.

## Changes in this fork

The device requests a 15 ms BLE interval both idle and live. In three trials per configuration before the merge, time from the Mac receiving the start event to the first virtual microphone frame fell from 830–959 ms to 75–120 ms. This excludes transcription. Standby power may increase and remains unmeasured. The client also checks file and session identity when recovering a missed stop notification. Audio reaches the Mac over BLE. Further processing depends on your dictation or meeting software.

## Build locally

Use full Xcode for the Mac build. The first build fetches pinned BlackHole sources. Stop recording first because packaging quits running clients and installs in your user Applications folder.

```bash
git clone https://github.com/zhouhao4221/aipassportmic.git
cd aipassportmic
swift test
./scripts/build-app.sh
open "$HOME/Applications/AI Passport Mic.app"
```

For the device, activate ESP-IDF 5.5.3 and run `idf.py build` in `firmware/`. See [firmware instructions](firmware/README.md) and the [build workflow](.github/workflows/build.yml).

## Firmware Requiring Binding-Key Auth (e.g. Feishu Edition `05.00`)

Newer auth-gated firmware (such as Feishu edition `05.00`) returns `0xFF` to `1A/07` (live stream) and `1B/0E` (file list) unless the host authenticates with `0B/8B` on each connection.

- **Unchanged legacy path**: If no credentials file is present, BeanMic sends no auth frames and behaves exactly as before on `04.82` / `04.92`.
- **External credentials only**: BeanMic intentionally does **not** perform bind/unbind (`0B/87`). You must obtain `d3200-auth.json` externally (for example, using the CLI in [imraywang/openbean#3](https://github.com/imraywang/openbean/pull/3)) and store it with `chmod 600`.
- **Search order** (first existing file wins):
  1. `$BEANMIC_AUTH_FILE` (if set)
  2. `~/.local/share/beanmic/d3200-auth.json`
  3. `~/Library/Application Support/openbean/d3200-auth.json`
- **Format**:
  ```json
  {"accountId": "<account-id>", "bindingKeyHex": "<64-hex-chars>"}
  ```
  (An optional `"email"` field triggers `0B/03` before `0B/8B` when present.)
- **Unbinding risks**: Only an unbound recorder accepts a new bind. Unbinding in the official soundcore / Feishu app can **erase existing recordings on the device**, and binding the recorder back to the official app later invalidates the Mac-side key.

## Known Limitations

- The device only streams live audio while capturing; otherwise the virtual microphone outputs silence.
- The recorder's physical button has ~0.5–1 s hardware startup latency (why Always-On Mic Mode is recommended when working at your desk).
- Installing, updating, or uninstalling the virtual microphone driver requires an administrator password (a macOS restriction).
- Recorder users: avoid updating official recorder firmware prematurely — newer firmware may alter BLE handshake/auth frames.

## Acknowledgements

- The app derives from [BeanMic](https://github.com/forrestchang/beanmic) by Jiayuan Zhang (Apache-2.0).
- Built on top of **OpenBeanKit** from [imraywang/openbean](https://github.com/imraywang/openbean) (Apache-2.0), with `0B/8B` binding-key authentication adapted from [@verkyyi](https://github.com/verkyyi)'s contribution in [imraywang/openbean#3](https://github.com/imraywang/openbean/pull/3).
- BLE protocol reverse-engineering community notes from [tacshi/Soundcore](https://github.com/tacshi/Soundcore).
- The virtual microphone driver is built from [ExistentialAudio/BlackHole](https://github.com/ExistentialAudio/BlackHole) (GPL-3.0), customized only through build-time constants with no source changes.
- The AI Passport firmware builds on the [FoloToy/ai-passport](https://github.com/FoloToy/ai-passport) BSP (MIT).

## License

The app source code is licensed under the [Apache License 2.0](LICENSE) — see [NOTICE](NOTICE) for third-party attributions and disclaimers. The AI Passport firmware in `firmware/` is licensed under the [MIT License](firmware/LICENSE) (FoloToy).

The bundled virtual microphone driver, `AIPassportMicAudio.driver`, is a separate program built from BlackHole and is licensed under **GPL-3.0**. The driver bundle includes BlackHole's license (`LICENSE-BlackHole.txt`) and its source reference (`SOURCE.txt`); the exact build steps are in [`scripts/build-driver.sh`](scripts/build-driver.sh).

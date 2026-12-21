# Dictate on a Mac with AI Passport and Doubao IME

[简体中文](README.zh_CN.md) · [Project home](../../../README.en.md)

With microphone firmware installed, **press OK once to dictate and once more to stop**. You can release the button while speaking.

## 1. Choose one Mac client

Run only one client to avoid competing for the same BLE connection. Doubao has its own microphone selector, so check it even if the macOS default is correct.

| Client | Input in Doubao | Setup |
| --- | --- | --- |
| [AI Passport Mic](https://github.com/zhouhao4221/aipassportmic) | `AI Passport Mic` | Install the bundled virtual microphone driver when prompted |
| [Original BeanMic](https://github.com/forrestchang/beanmic) | `BlackHole 2ch` | Follow its BlackHole setup instructions. This combination was not tested here. |

Allow Bluetooth and wait until the menu bar app reports the device is ready. Set **Button binding → fn (single tap)**. Microphone-only mode sends audio and requires separate dictation activation.

## 2. Configure macOS

1. In System Settings → Keyboard → Text Input → Edit, add Doubao IME if needed. Select it from the input menu. If switching windows changes the IME, turn off “Automatically switch to a document’s input source” under All Input Sources.
2. Set “Press 🌐 key to” to “Do Nothing” to prevent fn from switching input sources. This also disables the previous Globe-key action.
3. Under Privacy & Security, allow the client to use Bluetooth and Accessibility (called Device Control and Data Access on some versions). Only grant this shortcut permission to a client you trust. Allow microphone access for Doubao when prompted.

## 3. Configure Doubao

Open 豆包输入法 → 语音输入. Click each shortcut field, press the physical key and release it. Set the hold shortcut first.

| Setting | Value |
| --- | --- |
| 长按模式 (hold) | Left Option (⌥) |
| 免按模式 (toggle) | fn |
| 麦克风选择 (microphone) | The virtual input in the table above |
| 输入模式 (input mode) | 实时模式 for live text |

Keep Doubao selected for the initial test. Consider 全局唤起语音 only if you need dictation across input sources.

## 4. Test both start and stop

In a blank document, press OK. Wait for the recording indicator and Doubao panel, speak a sentence and check that text appears. Press OK again. Both the recording indicator and the panel should close. Wait ten seconds and repeat to check the first words after idle.

| Symptom | Check |
| --- | --- |
| Microphone starts but no panel appears | Select Doubao. Check that the button and toggle both use fn and that the client has Accessibility access. |
| Panel appears only when stopping | If Doubao is still listening, end dictation in the panel. Separate the hold and toggle keys. Retry with both sides idle. |
| Panel appears without text | Select the virtual input inside Doubao, check its level meter while speaking and check microphone permission. |
| Shortcuts fail after an update | Select the client row in Accessibility, click the minus button, add the installed app again with the plus button and enable it. |
| Bluetooth is connected but the handshake times out | Quit any competing client and relaunch the selected one. Wait for the ready state. |
| Missing words after idle or microphone stays on | Compare first-frame timing, frame counts and stop events. End dictation if Doubao is still listening. Check Control Center to identify other apps using the microphone. |

On-device tests used a locally modified AI Passport Mic client and firmware before the upstream merge. The client handles missed stop events and the device requests a 15 ms interval when idle and recording. Across three runs, first audio reached the virtual microphone 75–120 ms after the Mac received the start event. This excludes recognition and text display. Standby power may increase and has not been measured.

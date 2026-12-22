# AI Passport Mic

[![构建状态](https://github.com/zhouhao4221/aipassportmic/actions/workflows/build.yml/badge.svg)](https://github.com/zhouhao4221/aipassportmic/actions/workflows/build.yml) · [English](README.en.md) · [豆包设置指南](docs/firmwares/ai-passport-mic/README.zh_CN.md) · [固件说明](firmware/README.zh_CN.md)

**把 FoloToy AI Passport 当作 Mac 的无线麦克风。** 在输入框里按一下设备的 OK 键开始说话，再按一下结束。也可以在会议软件里选择 `AI Passport Mic`，用设备控制开关麦。

更新两端并启用按钮绑定后，按 OK 关麦，等文字出现，再在麦克风首页单击 ▼ 向当前窗口发送回车。请先确认输入框有焦点。长按 ▼ 可查看设备状态。暗屏时第一次按 ▼ 只唤醒。

本项目从 [lewangdev/aipassportmic](https://github.com/lewangdev/aipassportmic/tree/main) 合入了 **AI Passport 固件、macOS 客户端的设备适配和内置虚拟麦克风驱动**。感谢 Le Wang 的工作。GitHub 上的直接 fork 来源是 Jiayuan Zhang 的 [forrestchang/beanmic](https://github.com/forrestchang/beanmic)。[合并记录](https://github.com/zhouhao4221/aipassportmic/commit/e5a275c)保留了两边的提交历史。

## 下载与安装

[最新版本](https://github.com/zhouhao4221/aipassportmic/releases/latest) · [v1.2.11 更新说明](https://github.com/zhouhao4221/aipassportmic/releases/tag/v1.2.11) · [SHA256SUMS](https://github.com/zhouhao4221/aipassportmic/releases/download/v1.2.11/SHA256SUMS)

建议同时更新客户端和固件。等菜单栏显示「就绪」后再按 OK。

| v1.2.11 下载 | 适用设备 | 安装方法 |
| --- | --- | --- |
| [Mac 客户端](https://github.com/zhouhao4221/aipassportmic/releases/download/v1.2.11/AI-Passport-Mic-macOS-arm64.zip) | Apple 芯片，macOS 14 或更高版本 | 解压后将 `AI Passport Mic.app` 拖入「应用程序」。包内附带虚拟麦克风驱动源码 |
| [ESP32-C3 固件](https://github.com/zhouhao4221/aipassportmic/releases/download/v1.2.11/AI-Passport-Mic-ESP32-C3.zip) | FoloToy AI Passport，8 MB Flash | 解压后按下文核对分区，仅将 `AI-Passport-Mic.bin` 写入应用分区 |

将两个压缩包和校验文件放在同一目录，运行 `shasum -a 256 -c SHA256SUMS`。Mac 客户端采用临时签名，未经 Apple 公证。请确认来源可信后安装。更新后若无法触发豆包，请在系统设置里移除旧的辅助功能授权，再添加新版应用。

## 第一次使用

### 1. 准备设备

已装麦克风固件的 AI Passport 可以直接开机。使用 soundcore Work（D3200）录音豆的用户跳过刷机步骤，**不要给录音豆刷入 AI Passport 固件**。

需要更新 AI Passport 时，先核对[分区布局](firmware/docs/development/engineering/firmware-layout.zh_CN.md)。以下命令只适用于已有原厂引导程序和恢复入口、8 MB Flash、factory 分区从 `0x10000` 开始且容量为 3 MiB 的设备。布局不明时请停止。

在装有 esptool 4.x 的 Python 环境中，进入固件解压目录，确认 USB 串口并将 `PORT` 替换为实际路径。

```bash
python3 -m serial.tools.list_ports -v
python3 -m esptool --chip esp32c3 --port PORT write_flash 0x10000 AI-Passport-Mic.bin
python3 -m esptool --chip esp32c3 --port PORT verify_flash 0x10000 AI-Passport-Mic.bin
```

**不要从 0x0 写入此文件，也不要整片擦除。** 保留原有引导程序、分区表、NVS、设备身份和 Recovery。应用镜像不能用来初始化裸板。

### 2. 连接 Mac

本仓库固件的蓝牙广播名是 `soundcore Work`，Mac 上的虚拟麦克风名是 `AI Passport Mic`。请让客户端自动发现设备。判断连接是否成功，以客户端显示「就绪」为准，系统蓝牙页面显示「已连接」时，客户端可能还在发现服务。

1. 退出其他正在连接设备的客户端。打开 AI Passport Mic，按提示安装内置虚拟麦克风驱动。需要管理员授权，音频服务会短暂重启。
2. 允许蓝牙访问，等菜单栏显示设备就绪。在目标软件中选择输入设备 **AI Passport Mic**。无需单独安装 BlackHole。
3. 只想传声音时，将「按钮绑定」设为「仅麦克风」。需要用 OK 键触发豆包时，按下表配置。

### 3. 用 OK 键控制豆包语音输入

| 位置 | 设置 |
| --- | --- |
| AI Passport Mic 菜单栏 | 按钮绑定选 `fn（单击开关）`，按提示授予辅助功能权限 |
| macOS → 系统设置 → 键盘 | 「按 🌐 键以」选「不执行任何操作」，避免切换输入法 |
| 豆包输入法 → 语音输入 | 先把长按模式改为左侧 `⌥ Option`，再把免按模式设为 `fn` |
| 豆包输入法 → 麦克风选择 | 明确选择 `AI Passport Mic`，即使系统默认输入已选对也要检查 |

选中豆包输入法，点击空白文稿。按 OK，说一句话，确认文字出现后再按 OK。检查语音浮窗是否关闭，等十秒再试一次。遇到关麦时才出现浮窗、没有文字或授权失效，请看[豆包设置与排查](docs/firmwares/ai-passport-mic/README.zh_CN.md)。

## v1.2.11 蓝牙断流恢复与开麦常亮

**请更新设备固件。** 只更新 Mac 客户端不会改变蓝牙发送策略或屏幕行为。使用豆包快捷键或 ▼ 回车功能时，请同时更新客户端。

- **开麦常亮。** 按 OK 开麦后，屏幕保持正常亮度。关麦后重新计时，按设置亮屏 15、30 或 60 秒，再调暗 10 秒后息屏。低电保护仍然有效。长时间开麦的耗电变化尚未测量。
- **减少蓝牙断流和关麦延迟。** 以前音频积压时，关麦通知也可能被堵住。现在固件在发送拥塞时释放发送锁，保留工作正常的连接参数。若持续低速且反复重试，每次推流最多请求重新协商 3 次。主机可能拒绝请求。积压超过 1.5 秒时，设备会跳到最近 200 毫秒的音频，期间可能丢字。详见[实时音频诊断](firmware/README.zh_CN.md#实时音频诊断)。
- **减少豆包误唤起。** 在 macOS 14.2 及以上，选中豆包输入法、内置虚拟麦克风和 fn 绑定时，按 OK 开麦会沿用已开启的豆包收音。关麦或断线时，只有确认豆包仍在使用该麦克风才发送 fn。其他绑定断线时不补发快捷键，可能需要手动结束语音输入。
- **电量和按键。** 设备会核对电量与电压，读数矛盾时显示 `--`。Mac 显示设备上报的电量百分比。在麦克风首页长按 ▼ 查看状态，关麦后单击 ▼ 可发送回车。

### 真机测试

| 同一台 AI Passport 的测试 | 首帧延迟 | 结果 |
| --- | ---: | --- |
| 息屏后按 OK，持续开麦 55.7 秒 | 120 毫秒 | Mac 收齐 2,786 帧，期间无息屏记录，关麦约 40 秒后息屏 |
| 随后 6 次开关麦，每次 2.1–9.2 秒 | 88–90 毫秒 | Mac 日志均有正常结束事件，未见断流或重连 |

首帧延迟从 Mac 收到开麦事件算到首帧进入虚拟麦克风。此前一次拥塞测试中，连接恢复前跳过了 396 帧，约 7.9 秒音频。以上测试不能保证所有无线环境都不丢帧。实测使用本地构建，发布包来自相同源码的 [Actions 构建 8bdc280](https://github.com/zhouhao4221/aipassportmic/actions/runs/51025780545)。

## v1.2.3 重连优化与实测

此前，蓝牙握手和首次开麦都曾出现约 3 秒的延迟。即使连接间隔已降至 15 毫秒，音频仍可能积压。

- **固件**等初始连接参数交换完成后再请求 15 毫秒间隔，根据实际协商结果逐步延长重试间隔，每轮最多请求 6 次。
- **Mac 客户端**在设备报告版本为 `01.00`、未录音且握手耗时达到 2 秒时，先自动重连，最多两次。就绪前可能多等几秒。

在一台 AI Passport 上模拟 3106 毫秒的握手延迟，客户端自动重连成功。就绪约 7 分钟后，用设备 OK 键连续测试两次豆包语音输入。

| 测试 | 首帧延迟 | 收音时长 | Mac 收到的音频帧 |
| --- | ---: | ---: | ---: |
| 自动重连后首次开麦 | **103 毫秒** | 4.0 秒 | 200 |
| 再次开麦 | **93 毫秒** | 2.5 秒 | 126 |

两次输入均正常，结束后确认豆包停止收音。首帧延迟从 Mac 收到开麦事件算到首帧送入虚拟麦克风，不含识别和文字上屏时间。两次均未复现 3 秒延迟，尚未验证自然发生的慢连接能否每次恢复。

测试使用固件 `f59615b` 和本地编译的客户端 `c871002`。发布包来自 [Actions 构建](https://github.com/zhouhao4221/aipassportmic/actions/runs/50738613464)，两端均基于 `c871002`，固件源码与实测版相同。

## 这个分支改了什么

- **减少待机后开麦的等待。** AI Passport 在待机和推流时都请求 15 毫秒 BLE 连接间隔，实际间隔由双方协商。代价可能是待机耗电增加，尚未测量。
- **补处理漏收的关麦通知。** 客户端检查音频结束包对应的文件和会话。设备状态查询也能确认停录，避免客户端已空闲而输入法还在收音。
- **保护原机分区。** 应用限制为 3 MiB，保留 `cardid` 和 Recovery。Actions 只提供应用镜像。
- **自动编译。** 向 main 推送代码时分别构建客户端和固件，纯文档提交跳过。维护者可在 Actions 中选择 **Run workflow** 手动构建。产物保留 30 天。

同一台 AI Passport 在合并前的对照测试中，Mac 从收到开麦事件到把首帧送入虚拟麦克风的时间由 830–959 毫秒降至 **75–120 毫秒**，各测试三次。这个指标不含语音识别和文字上屏时间。音频经 BLE 传到 Mac，所选输入法或会议软件如何处理音频取决于其自身设置。

## 从源码构建

Mac 端需要完整 Xcode，首次编译会下载固定版本的 BlackHole 源码。打包脚本会退出正在运行的同名客户端并安装到用户的应用程序目录，请先结束收音。

```bash
git clone https://github.com/zhouhao4221/aipassportmic.git
cd aipassportmic
swift test
./scripts/build-app.sh
open "$HOME/Applications/AI Passport Mic.app"
```

固件使用 ESP-IDF 5.5.3。激活环境后进入 `firmware/`，运行 `idf.py build`。应用镜像位于 `build/AI-Passport-Mic.bin`。详见[固件构建和验证](firmware/README.zh_CN.md)及[自动构建配置](.github/workflows/build.yml)。

## 录音豆兼容性（仅 D3200）

部分要求连接认证的固件（如飞书版 `05.00`）在未完成 `0B/8B` 绑定密钥认证前，会对 `1A/07`（实时流）和 `1B/0E`（文件列表）返回 `0xFF`。

- **保留无凭据旧路径**：未放置凭据文件时，BeanMic 不发送任何认证帧，`04.82` / `04.92` 等无需认证的固件行为完全不变。
- **仅读取外部已有凭据**：BeanMic 刻意**不内置**绑定/解绑（`0B/87`）功能。需要通过外部工具（如 [imraywang/openbean#3](https://github.com/imraywang/openbean/pull/3) 提供的 CLI）生成 `d3200-auth.json`，并设置权限为 `chmod 600`。
- **查找顺序**（命中第一个存在的文件）：
  1. 环境变量 `BEANMIC_AUTH_FILE`（如已设置）
  2. `~/.local/share/beanmic/d3200-auth.json`
  3. `~/Library/Application Support/openbean/d3200-auth.json`
- **文件格式**：
  ```json
  {"accountId": "<账号ID>", "bindingKeyHex": "<64位十六进制密钥>"}
  ```
  （可选字段 `"email"` 仅在显式提供时会于 `0B/8B` 前发送 `0B/03`。）
- **解绑与重绑风险**：仅未绑定状态的录音豆可接受新绑定；在官方 App 中解绑**可能清空录音豆上的现有录音**，且之后重新绑回官方 App 会令 Mac 端密钥失效。

## 已知限制

- 设备仅在收音状态下推流，未收音时虚拟麦克风输出静音。
- 录音豆的物理按键本身存在约 0.5～1 秒的硬件起录延迟，因此桌面办公场景更推荐使用「常驻外置麦 + 键盘快捷键」模式。
- 安装 / 更新 / 卸载虚拟麦克风驱动需要管理员密码，这是 macOS 的限制。
- 录音豆用户建议暂不随意升级官方新固件，避免蓝牙认证协议变更影响连接。

## 致谢

- App 源自 Jiayuan Zhang 的 [BeanMic](https://github.com/forrestchang/beanmic)（Apache-2.0）。
- 底层设备协议库基于 [imraywang/openbean](https://github.com/imraywang/openbean) 的 `OpenBeanKit`（Apache-2.0），`0B/8B` 绑定密钥连接认证适配自 [@verkyyi](https://github.com/verkyyi) 在 [imraywang/openbean#3](https://github.com/imraywang/openbean/pull/3) 中的贡献。
- 协议逆向参考了 [tacshi/Soundcore](https://github.com/tacshi/Soundcore) 社区文档。
- 虚拟麦克风驱动由 [ExistentialAudio/BlackHole](https://github.com/ExistentialAudio/BlackHole)（GPL-3.0）编译而来，只通过编译期参数定制，未修改源码。
- AI Passport 固件基于 [FoloToy/ai-passport](https://github.com/FoloToy/ai-passport) 的 BSP（MIT）。

## 协议

App 源码采用 [Apache License 2.0](LICENSE)，详见 [NOTICE](NOTICE)。`firmware/` 目录下的 AI Passport 固件采用 [MIT License](firmware/LICENSE)（FoloToy）。

App 内打包的虚拟麦克风驱动 `AIPassportMicAudio.driver` 是基于 BlackHole 的独立程序，遵循 **GPL-3.0**；驱动包内附带了 BlackHole 的许可证（`LICENSE-BlackHole.txt`）和源码出处（`SOURCE.txt`），完整编译方法见 [`scripts/build-driver.sh`](scripts/build-driver.sh)。

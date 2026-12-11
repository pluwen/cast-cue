# CastCue

[English](README.md) | 简体中文

CastCue 是一款简洁、原生、开源的桌面音频播放器，一个应用干两件事：

- **日常听音乐。** 把文件或文件夹拖进来，按下播放。它保存播放列表、记住上次听到哪里，并提供经典播放模式：顺序播放、单曲循环、列表循环、随机。
- **现场伴奏播放。** 面向演出、学校活动、晚会和小剧场，按“节目”逐个触发背景音乐：大大的 GO 按钮、每个节目独立淡入淡出、紧急全停、键盘快捷键、MIDI 控制，以及防止误触的锁定模式。

CastCue 刻意不做歌词、皮肤、在线曲库、媒体库和音效插件。它只播放本地文件，不打扰你，在舞台上稳定工作。

## 状态

CastCue 正在积极开发中。0.3.0 版本让演出模式成为主角：Cue 表支持试听、改名、拖拽排序、文件夹导入与拖放，键盘快捷键（Space/Esc/1-9/P）驱动演出传输，每条 cue 带音量/淡入淡出编辑与可点击跳转的波形。日常播放（播放列表、播放控制、无缝衔接、输出设备选择、电平表）在 Windows 与 macOS 上同步提供。MIDI 控制是接下来的里程碑。

- 平台：Windows 10（1809+）/ Windows 11（x64）；macOS 11 Big Sur 及以上（Apple 芯片与 Intel）。
- 技术栈：C++20、[JUCE 9](https://github.com/juce-framework/JUCE)、CMake 3.24+。

## 从源码编译

需要 git、CMake 3.24 及以上、C++20 工具链：

- **Windows：** Visual Studio 2019 或 2022，安装“使用 C++ 的桌面开发”工作负载。
- **macOS：** Xcode 12.4 及以上（或 Command Line Tools）。

```bash
git clone https://github.com/pluwen/cast-cue.git
cd CastCue
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release          # Windows 加 -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

首次配置会下载固定版本的 JUCE 与 Catch2 发布包。产物位于 `build/src/app/CastCue_artefacts/<Config>/`——macOS 是 `CastCue.app`，Windows 是 `CastCue.exe`。完整说明（含 macOS 通用二进制构建）见 [docs/development/building.md](docs/development/building.md)。

## 文档

- [架构概览](docs/architecture/overview.md)
- [编译方法](docs/development/building.md)
- [测试](docs/development/testing.md)
- [许可证说明](docs/development/licensing.md)

## 许可证

CastCue 自身代码以 MIT 许可证发布，见 [LICENSE](LICENSE)。

官方二进制链接了 JUCE 9。JUCE 以 GNU AGPLv3 与商业 JUCE 许可证双授权，CastCue 选择按 AGPLv3 使用，因此由本仓库构建的二进制整体按 **GNU AGPLv3** 分发。源码层面，CastCue 自写的代码保持 MIT。详细说明与完整第三方清单见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

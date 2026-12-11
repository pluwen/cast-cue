# Changelog

All notable changes to CastCue are documented in this file.

## [Unreleased]

### English
- (nothing yet)

### 中文
- （暂无）

## [0.2.0] - 2026-12-11

### English
- Added: show mode basics — a Show/Cue data model with undo/redo, JSON project-file serialisation, a standby/GO/stop/panic transport state machine and a multi-voice show player with per-cue fades. Unplayable cues are skipped without interrupting the show.
- Added: show mode interface — cue list with standby and playing indicators, Add Files/Remove/Clear editing, and GO/Stop/Panic transport; a lock button disables accidental edits during a show.
- Added: application icon for the macOS bundle and the in-app header logo.
- Added: header volume fader and mute button; transport controls and lock/mute now use consistent stroke icons.
- Fixed: toggling play on a paused track did not resume playback in everyday mode.
- Changed: default window size reduced to 800×600.

### 中文
- 新增：演出模式基础 —— Show/Cue 数据模型（含撤销/重做）、JSON 工程文件序列化、待机/GO/停止/急停传输状态机、多 voice 演出播放器与 per-cue 淡入淡出；不可播放的 cue 自动跳过，不中断演出。
- 新增：演出模式界面 —— Cue 列表（待机/播放状态指示）、添加文件/移除/清空编辑、GO/停止/急停传输；演出中可用锁定按钮防止误操作。
- 新增：macOS 应用图标与应用内头部标志。
- 新增：头部音量推子与静音按钮；播放控制、锁定、静音改用统一的描边图标。
- 修复：日常模式下，暂停状态按播放键无法恢复播放。
- 变更：默认窗口尺寸调整为 800×600。

## [0.1.0] - 2026-12-10

### English
- Added: everyday playback — playlist with add-files, add-folder (recursive, natural-sorted), drag-and-drop from Finder/Explorer, drag-to-reorder, delete-key removal, double-click to play.
- Added: transport controls with play/pause/stop/previous/next, seek bar, play modes (in order, repeat all, repeat one, shuffle), volume slider and mute.
- Added: gapless track transitions with click-free gain ramps; a short cross-fade covers every start, stop, pause and volume change.
- Added: audio output management — follow the system default device, or pick driver, device and channel pair in the audio settings; a stereo peak meter with clip indicator is always visible.
- Added: playback of WAV, AIFF, FLAC, MP3 and Ogg Vorbis through JUCE's decoders; M4A/AAC (and WMA on Windows) through the system codecs. Undecodable files are listed in red with the reason.
- Added: tags and durations read with TagLib on background threads; files without tags fall back to their file names.
- Added: everyday playlist auto-saved to the system app-data directory, restored on the next start (optional position resume).
- Added: settings dialog with audio and general pages; interface language switching (English and 简体中文) without a restart.
- Added: dark interface theme with amber accents, applied across the header, transport, playlist and output bar.

### 中文
- 新增：日常播放 —— 播放列表支持添加文件、添加文件夹（递归、自然排序）、从访达/资源管理器拖入、拖拽调整顺序、Delete 键删除、双击播放。
- 新增：播放控制 —— 播放/暂停/停止/上一首/下一首、进度条拖动定位、播放模式（顺序、列表循环、单曲循环、随机）、音量滑块与静音。
- 新增：曲目之间无缝衔接，所有起停、暂停、音量变化都经过防爆音增益斜坡。
- 新增：输出设备管理 —— 跟随系统默认设备，或在音频设置中指定驱动、设备与通道对；界面常显立体声峰值电平表与削波指示。
- 新增：WAV、AIFF、FLAC、MP3、OGG Vorbis 由 JUCE 内置解码；M4A/AAC（Windows 另含 WMA）走系统解码器。无法解码的文件在列表中标红并显示原因。
- 新增：标签与时长由 TagLib 在后台线程读取；无标签文件回退为文件名。
- 新增：日常列表自动保存在系统应用数据目录，下次启动恢复（可选恢复播放位置）。
- 新增：设置窗口（音频、通用两页）；界面语言可即时切换（英文与简体中文）。
- 新增：琥珀色点缀的深色界面主题，覆盖头部、播放控制、播放列表与输出栏。

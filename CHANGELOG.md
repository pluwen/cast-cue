# Changelog

All notable changes to CastCue are documented in this file.

## [Unreleased]

### English
- (nothing yet)

### 中文
- （暂无）

## [0.3.0] - 2026-12-11

### English
- Added: show mode is now the app's single screen. The cue table supports double-click/Return audition, a right-click menu (audition, rename, move up/down, remove), drag reordering and folder import; audio files and folders can be dropped from Finder onto the list.
- Added: media transport icons (previous / play-pause / stop / next) in the cue-actions row; the play icon doubles as pause while voices are sounding.
- Added: keyboard shortcuts for shows — Space fires GO, Esc stops, 1-9 arm cues, P panics; shortcuts are disabled while the app is locked or a dialog is open.
- Added: per-cue editors below the waveform with numeric readouts — volume in dB, fade in/out in seconds.
- Added: waveform click-to-seek on the sounding voice, a live playhead, and progressive peak rendering so long files appear while they are scanned.
- Fixed: the stop button fades out every sounding voice and re-arms the cue that fired last; previously it targeted the cue after GO had advanced the pointer and did nothing.
- Fixed: the header level meter follows show playback, and the master volume fader and mute button now apply to show voices.
- Fixed: a stale saved output-device setup (device unplugged or renamed) falls back to the system default output instead of leaving the app silently deaf.

### 中文
- 新增：演出模式成为应用唯一界面。Cue 表支持双击/回车试听、右键菜单（试听、改名、上移/下移、删除）、拖拽排序与文件夹导入；可直接从 Finder 拖入音频文件和文件夹。
- 新增：cue 操作行左侧的媒体图标（上一条 / 播放-暂停 / 停止 / 下一条）；有声音时播放图标切换为暂停。
- 新增：演出键盘快捷键 —— Space 触发 GO、Esc 停止、1-9 预置对应 cue、P 急停；锁定状态或对话框打开时不响应快捷键。
- 新增：波形下方的 per-cue 编辑器，并显示具体数值 —— 音量（dB）、淡入/淡出（秒）。
- 新增：波形点击跳转到正在发声的声音的位置、实时播放头，以及渐进式峰值渲染 —— 长文件在扫描过程中逐步显示。
- 修复：停止按钮现在淡出所有正在发声的声音并重新预置最后触发的 cue；此前 GO 会把指针推进到下一条，导致停止无效。
- 修复：头部电平表跟随演出播放，主音量推子与静音按钮同样作用于演出声音。
- 修复：存档的输出设备失效（被拔出或改名）时自动回退系统默认设备，应用不再静默聋掉。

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

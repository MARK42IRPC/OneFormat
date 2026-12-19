# 一键格式 · OneFormat

在 Windows 资源管理器里转换图片、视频和音频。不必把文件传到云端，结果保存在原目录，重名自动编号。

**[下载 Windows x64 离线安装包](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.4.0/OneFormat-0.4.0-x64-Offline.exe)** · [发行说明](https://github.com/MARK42IRPC/OneFormat/releases/tag/v0.4.0)

**0.4.0** 使用精简版 FFmpeg 8.1.4，离线安装包约 10.3 MB。高级面板根据输出格式显示适用参数，支持静音和提取音频。保留 AVIF 输入和文件内容识别。

![高级转换面板](panel-video.png)

## 源文件处理

右键转换时可选择保留原件或在成功后移入回收站。高级面板默认保留，切换格式会重置该选项。提取音频时，回收对象是整段源视频。批量转换逐个处理，取消任务不会恢复之前已回收的文件。无法安全回收时保留原件。

## 使用

1. 安装当前用户版，或从开始菜单打开「一键格式」。
2. 在资源管理器里右键同类媒体文件，选择「一键格式」。Windows 11 若未允许未签名的现代菜单，请从「显示更多选项」进入。
3. 选择目标格式和质量，或进入「高级」调整宽度、帧率、编码、采样率和声道。短任务不显示进度窗口，成功后自动关闭。

| 类型 | 输出 |
| --- | --- |
| 图片 | JPG、PNG、WebP、BMP |
| 视频 | MP4、MKV、MOV、WebM |
| 音频及视频提取音频 | MP3、M4A、WAV、FLAC、Opus |

**试用版限制：** 安装包未签名。质量百分比不是体积保证。视频按 8 位 SDR 路径处理，仅取第一条主视频和第一条音轨，不保留字幕；音频提取会重新编码。请先用副本试用。支持同目录原位升级，可从 Windows 已安装的应用卸载。

## 构建

使用 VS 2022 Community、Windows SDK、PowerShell 7 和 Inno Setup 6.7.4。先按 [构建说明](core/README.md) 编译并暂存引擎，再运行 ./build-release.ps1 -Compiler <ISCC路径>，输出至 dist。运行 ./test-release.ps1 检查载荷、覆盖更新及离线转换。

## 第三方组件

安装器内含自行编译的 FFmpeg 8.1.4 与 FFprobe，使用 CPU 软件编码，仅启用 file、pipe 协议。[对应源码和构建脚本](third-party/SOURCES.md) · [组件配置](third-party/FFmpeg-build.txt) · [GPL v3](third-party/FFmpeg-LICENSE.txt)。

## 一分钟演示

[宣传片 MP4](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.3.0/OneFormat-Promo.mp4) · [HTML 动画源码](promo/index.html)（下载后离线打开）。演示为动画示意，非系统录屏。

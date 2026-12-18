# 一键格式 · OneFormat

在 Windows 资源管理器里转换图片、视频和音频。不必把文件传到云端，结果保存在原目录，重名自动编号。

**[下载 Windows x64 离线安装包](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.3.1/OneFormat-0.3.1-x64-Offline.exe)** · [发行说明](https://github.com/MARK42IRPC/OneFormat/releases/tag/v0.3.1)

**0.3.1** 新增 AVIF 输入，支持多重后缀、错误后缀和无扩展名的常见图片。优先判断本地文件签名，再参考扩展名；转换前由 FFprobe 验证媒体流，图片须有有效尺寸。HEIC/HEIF 解码能力取决于具体文件，不能保证所有编码可用。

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

Windows x64、VS 2022 Community（C++ 桌面开发）、Windows SDK、PowerShell 7、Inno Setup 6.7.4。构建机需准备简体中文语言文件或联网获取，以及同目录的 FFmpeg / FFprobe 和上级目录的 LICENSE。运行 `./build-release.ps1 -Compiler <ISCC路径> -EngineDir <引擎目录>`，输出至 `dist`。`test-release.ps1` 可隔离检查载荷、覆盖更新及图片转换。

## 第三方组件

安装器包含来自 [gyan.dev](https://www.gyan.dev/ffmpeg/builds/) 的未修改 FFmpeg、FFprobe（2026-05-25-git-34dfa8bf2b-full_build，GPL v3）。[FFmpeg 对应提交](https://github.com/FFmpeg/FFmpeg/commit/34dfa8bf2b) · [该提交源码下载](https://github.com/FFmpeg/FFmpeg/archive/34dfa8bf2b.tar.gz) · [构建信息及外部组件列表](third-party/FFmpeg-build.txt) · [GPL v3](third-party/FFmpeg-LICENSE.txt)。

## 一分钟演示

[宣传片 MP4](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.3.0/OneFormat-Promo.mp4) · [HTML 动画源码](promo/index.html)（下载后离线打开）。演示为动画示意，非系统录屏。

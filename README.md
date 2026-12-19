# 一键格式 · OneFormat

在 Windows 资源管理器里转换图片、视频和音频。不必把文件传到云端，结果保存在原目录，重名自动编号。

**[下载 Windows x64 离线安装包](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.5.0/OneFormat-0.5.0-x64-Offline.exe)** · [发行说明](https://github.com/MARK42IRPC/OneFormat/releases/tag/v0.5.0)

## 0.5.0 · 更多格式、动图与截图

识别 63 种输入后缀，提供 45 个输出选项。包含同一封装的不同后缀，以及共用 M4A 后缀的 AAC 和 ALAC。能识别后缀不保证能解码文件里的所有编码。

| 类型 | 常用输出 | 更多格式 |
| --- | --- | --- |
| 图片 | JPG、PNG、WebP、BMP | GIF、AVIF、ICO、TIFF、HEIC、APNG、TGA、DDS、JXL、JFIF、HEIF |
| 视频 | MP4、MKV、MOV、WebM | AVI、FLV、WMV、MPG、M4V、TS、M2TS、3GP、VOB、MPEG、MTS |
| 音频 / 提取音频 | MP3、M4A、WAV、FLAC、Opus | AAC、OGG、WMA、AIFF、ALAC、AMR、AC3、M4B、APE、AIF |

- 视频右键「动图与截图」可导出整段 GIF、APNG 或首帧 PNG。长视频请优先使用「高级」，选择 GIF 或 APNG 后设置开始时间、时长、宽度和帧率。时长默认 5 秒，0 表示直到结尾。选 JPG、PNG 或 WebP 时可指定截图时间。这几种操作均保留原视频。
- GIF、APNG 可转 MP4。普通静态图片输出仅取第一帧。SVG 支持独立矢量文件转位图，不提供矢量化导出。ICO 生成 16、32、48、64、128、256 像素六层。DDS 输出未压缩 RGBA8，HEIC / HEIF 使用 HEVC 单图。
- M4A 默认 AAC，选择 ALAC 时生成 .m4a。AMR 输出为 8 kHz 单声道 AMR-NB。WAV、AIFF 和 APE 经过 16 位 PCM，不能保留高位深源文件的全部精度。OGG 使用 Vorbis 质量模式。VOB 仅输出单个媒体文件，不生成 DVD 菜单。视频仅处理主画面和首条音轨，不保留字幕或章节。建议保留原件。

![视频制作动图](panel-gif.png)

## 源文件处理

右键转换时可选择保留原件或在成功后移入回收站。高级面板默认保留，切换格式会重置该选项。提取音频时，回收对象是整段源视频。批量转换逐个处理，取消任务不会恢复之前已回收的文件。无法安全回收时保留原件。

## 使用

1. 安装当前用户版，或从开始菜单打开「一键格式」。
2. 在资源管理器里右键同类媒体文件，选择「一键格式」。Windows 11 若未允许未签名的现代菜单，请从「显示更多选项」进入。
3. 选择目标格式和质量，或进入「高级」调整宽度、帧率、编码、采样率和声道。短任务不显示进度窗口，成功后自动关闭。

**试用版限制：** 安装包及 OneFormat 自有组件使用 OneFormat 自签名证书和 DigiCert 时间戳。Windows 默认不信任此证书，可能显示未知发布者。安装器不修改系统信任设置，无需导入证书。质量百分比不是体积保证。视频按 8 位 SDR 路径处理，仅取第一条主视频和第一条音轨，不保留字幕；音频提取会重新编码。请先用副本试用。支持同目录原位升级，可从 Windows 已安装的应用卸载。

## 构建

使用 VS 2022 Community、Windows SDK、PowerShell 7 和 Inno Setup 6.7.4。先按 [构建说明](core/README.md) 编译并暂存引擎，再运行 ./build-release.ps1 -Compiler <ISCC路径>，输出至 dist。运行 ./test-release.ps1 检查载荷、覆盖更新及离线转换。

## 第三方组件

安装器内含自行编译的 FFmpeg 8.1.4 与 FFprobe，使用 CPU 软件编码，仅启用 file、pipe 协议。[对应源码和构建脚本](third-party/SOURCES.md) · [组件配置](third-party/FFmpeg-build.txt) · [GPL v3](third-party/FFmpeg-LICENSE.txt)。

## Windows 操作演示（0.4.0）

[宣传片 MP4](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.5.0/OneFormat-Promo.mp4) · [HTML 动画源码](promo/index.html)（下载后离线打开）。演示使用实际面板截图和模拟菜单，片中包体大小为旧版数据。

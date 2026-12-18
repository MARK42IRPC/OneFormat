**[下载 Windows x64 单文件离线安装包](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.3.1/OneFormat-0.3.1-x64-Offline.exe)** · [宣传片 MP4](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.3.1/OneFormat-Promo.mp4) · [交互式 HTML](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.3.1/OneFormat-Promo.html)

### 这次修复了什么？

- 支持 AVIF 图片输入，包括 `photo.jpg@1192w.avif` 这样的多重后缀。无需手动重命名。
- 右键菜单和主程序优先识别常见文件头及容器品牌；无法判定时再参考后缀。FFprobe 在转换前确认媒体流和图像尺寸。
- 文件选择器可选择全部文件。测试覆盖 33 张 AVIF、5 张 JPEG、1 张 PNG 和 5 个故意改错或去掉后缀的副本。HEIC/HEIF 是否能解码仍取决于实际编码。

升级前退出转换任务，运行安装包原位更新。若旧菜单仍被 Explorer 缓存，请保存工作后注销重登。安装包未签名，Windows 11 若不允许现代菜单注册，请从「显示更多选项」进入。视频演示采用模拟界面。

内含未修改的 gyan.dev FFmpeg 2026-05-25-git-34dfa8bf2b-full_build（GPL v3）。[源码](https://github.com/FFmpeg/FFmpeg/commit/34dfa8bf2b) · [构建信息和许可](https://github.com/MARK42IRPC/OneFormat/tree/v0.3.1/third-party)。

安装包 SHA-256：`5b669577739d707cf459a0bebae9d931a21dee0bf261c562a10e76ebfdf25219`

# OneFormat Core · Windows x64

构建工具只在开发机使用。离线安装器不会下载 MSYS2，也不会安装编译器。`Engine/bin` 是本地输出目录，不提交到 Git。不要把本机通用 FFmpeg 的目录作为精简版输出目录。

## 构建步骤

1. 在不含空格和中文的工作目录（如 `C:\OFBuild`）准备独立的 MSYS2 UCRT64 环境。下载 [FFmpeg 8.1.4](https://ffmpeg.org/releases/ffmpeg-8.1.4.tar.xz)，SHA-256 `8155bdaf6640bfcec206d543a152832d1737a225eb64edf7d9e4f912f0f04bac`，解压为 `ffmpeg-8.1.4`。MSYS2 目录为 `msys64`。
2. 在 UCRT64 终端中安装依赖，使用 libx264 开发库，不需要 x264 的命令行程序。将 `core/build.sh` 复制到工作目录（LF 换行）。

```sh
pacman -S --needed make diffutils mingw-w64-ucrt-x86_64-{gcc,nasm,pkgconf,libx264,x265,libvpx,libwebp,opus,lame,dav1d,zlib,aom,libjxl,libvorbis,opencore-amr,resvg,libpng,libde265}
cd /c/OFBuild
bash build.sh /c/OFBuild/ffmpeg-8.1.4 /c/OFBuild/build
```

3. 从 [MSYS2 libheif 源包](https://repo.msys2.org/mingw/sources/mingw-w64-libheif-1.23.7-3.src.tar.zst) 解出 libheif-1.23.7.tar.gz（SHA-256 为 f7483e818503ea6224c8863e4a56ac02c7089021a98472c811c12aa19faf2475），展开到 C:\OFBuild\mingw-w64-libheif\libheif-1.23.7。下载 [Monkey's Audio SDK 13.72](https://monkeysaudio.com/files/MAC_1372_SDK.zip) 至 C:\OFBuild\mac1372.zip。分别以独立 PowerShell 7 进程运行 core/heif.ps1 和 core/mac.ps1，使用 VS 2022 的 CMake、Ninja 和 UCRT64 GCC。
4. 运行 `core/stage.ps1`，从自编译输出收集运行时依赖及许可文件。只用引擎实际导入的非系统 DLL。使用全新输出目录避免带入过期 DLL。若更换 libavcodec 主版本，需要同步修订安装器检查。不同 MSYS2 包快照会影响二进制结果。
5. 运行 `build-release.ps1`，再运行 `test-release.ps1`。`core/test.ps1 -Samples <样本目录>` 需要一张 BMP、一段 WAV 和一个名为 tone.mp4 的 H.264 + AAC 样本。测试使用独立副本，使用 1 秒以上的样本，验证 45 个输出选项、回读、动图帧数、图标尺寸、提取、HEVC、缩放、静音与帧率。`test-detect.ps1 -Samples <图像目录>` 验证 AVIF、JPEG、PNG 与异常后缀。

## 组件边界

- 保留 `ffmpeg`、`ffprobe`，共用五个 FFmpeg DLL。解码保留 H.264、HEVC、dav1d/AV1、VP8/9、常用音频及静态图片。编码新增 AV1 静态图、JPEG XL、GIF、APNG、Vorbis、AMR-NB 等。resvg.exe 栅格化独立 SVG，still.exe 处理 HEIC、HEIF 和 DDS，MAC.exe 压缩 APE。
- 仅启用 file 和 pipe，关闭 FFplay、联网、采集、硬件加速、自动发现外部组件和调试符号。保留 CPU 指令集优化。当前是软件编码，不宣称支持原通用引擎的所有冷门编码和滤镜。
- 安装包内 `Engine/licenses/components.txt` 为实际配置摘要，`packages.txt` 为本次外部运行库清单。配置启用 GPL v3 或更高版本。公开再分发前应核对外部依赖及其许可证，并按许可证准备完整对应源码、构建材料与可用的源码获取方式；仅附许可证不等于已完成全部分发义务。

## 签名构建

发布时可给 build-release.ps1 传入 -SigningThumbprint 指定当前用户个人证书库中代码签名证书的指纹。Windows SDK SignTool 使用 SHA-256 签署程序、菜单组件、图片助手和 Inno 安装及卸载程序，时间戳来自 DigiCert。使用独立引擎副本，签名会更新 still.exe。运行 test-release.ps1 时传入同一个 -EngineDir。私钥留在本机，不提交到仓库。

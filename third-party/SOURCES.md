# OneFormat 0.5.0 · 对应源码

[FFmpeg 8.1.4 原始源码包](https://github.com/MARK42IRPC/OneFormat/releases/download/v0.5.0/ffmpeg-8.1.4.tar.xz) · [上游镜像](https://ffmpeg.org/releases/ffmpeg-8.1.4.tar.xz)

源码未修改。参照[构建说明](../core/README.md)、[配置及编译脚本](../core/build.sh)、[运行库收集脚本](../core/stage.ps1) 与[实际配置](FFmpeg-build.txt) 构建。安装包中的 Engine/licenses 目录包含第三方许可及组件清单。

[libheif 源码](https://repo.msys2.org/mingw/sources/mingw-w64-libheif-1.23.7-3.src.tar.zst) · [图片助手构建](../core/heif.ps1) · [Monkey’s Audio SDK](https://monkeysaudio.com/files/MAC_1372_SDK.zip) · [APE 编码器构建](../core/mac.ps1)

## MSYS2 UCRT64

以下源码包对应[本次运行库版本](packages.txt)，包括构建配方。libgcc 和 libstdc++ 来自 gcc，libsharpyuv 来自 libwebp。可在 MSYS2 UCRT64 中解包并在 PKGBUILD 所在目录执行 makepkg-mingw -s。

- [mingw-w64-aom-3.15.3-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-aom-3.15.3-1.src.tar.zst)
- [mingw-w64-brotli-1.2.1-2.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-brotli-1.2.1-2.src.tar.zst)
- [mingw-w64-dav1d-1.5.5-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-dav1d-1.5.5-1.src.tar.zst)
- [mingw-w64-gcc-16.2.0-7.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-gcc-16.2.0-7.src.tar.zst)
- [mingw-w64-highway-1.4.0-3.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-highway-1.4.0-3.src.tar.zst)
- [mingw-w64-lame-4.1-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-lame-4.1-1.src.tar.zst)
- [mingw-w64-lcms2-2.20-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-lcms2-2.20-1.src.tar.zst)
- [mingw-w64-libde265-1.1.3-2.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-libde265-1.1.3-2.src.tar.zst)
- [mingw-w64-libjxl-0.13.0-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-libjxl-0.13.0-1.src.tar.zst)
- [mingw-w64-libogg-1.3.6-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-libogg-1.3.6-1.src.tar.zst)
- [mingw-w64-libpng-1.6.59-2.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-libpng-1.6.59-2.src.tar.zst)
- [mingw-w64-libvorbis-1.3.7-3.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-libvorbis-1.3.7-3.src.tar.zst)
- [mingw-w64-libvpx-1.17.0-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-libvpx-1.17.0-1.src.tar.zst)
- [mingw-w64-libwebp-1.6.0-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-libwebp-1.6.0-1.src.tar.zst)
- [mingw-w64-mpg123-1.34.1-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-mpg123-1.34.1-1.src.tar.zst)
- [mingw-w64-opencore-amr-0.1.6-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-opencore-amr-0.1.6-1.src.tar.zst)
- [mingw-w64-opus-1.6.1-2.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-opus-1.6.1-2.src.tar.zst)
- [mingw-w64-resvg-0.51.0-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-resvg-0.51.0-1.src.tar.zst)
- [mingw-w64-winpthreads-14.0.0.r777.g38da246f8-2.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-winpthreads-14.0.0.r777.g38da246f8-2.src.tar.zst)
- [mingw-w64-x264-0.165.r3222.b35605a-3.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-x264-0.165.r3222.b35605a-3.src.tar.zst)
- [mingw-w64-x265-4.4-1.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-x265-4.4-1.src.tar.zst)
- [mingw-w64-zlib-1.4-3.src.tar.zst](https://repo.msys2.org/mingw/sources/mingw-w64-zlib-1.4-3.src.tar.zst)

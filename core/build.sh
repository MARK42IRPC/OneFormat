#!/usr/bin/env bash
set -euo pipefail
# Run in UCRT64 MSYS2. Pass source and build directories in MSYS syntax.
src=$(realpath "${1:?path to ffmpeg-8.1.4}")
mkdir -p "${2:?build directory}"
cd "$2"
export LC_ALL=C
export PATH=/ucrt64/bin:/usr/bin
"$src/configure" --prefix="$PWD/install" --arch=x86_64 --target-os=mingw32 \
 --disable-everything --disable-autodetect --disable-network --disable-avdevice --disable-ffplay \
 --disable-doc --disable-debug --disable-static --enable-shared --enable-small --enable-gpl --enable-version3 \
 --enable-ffmpeg --enable-ffprobe --enable-swscale --enable-swresample --enable-zlib \
 --enable-libx264 --enable-libx265 --enable-libmp3lame --enable-libopus --enable-libvpx --enable-libdav1d --enable-libwebp \
 --enable-libaom --enable-libjxl --enable-libvorbis --enable-libopencore-amrnb --enable-protocol=file,pipe \
 --enable-demuxer=gif,ico,image_dds_pipe,image_jpegxl_pipe,amr,mov,matroska,avi,flv,asf,mpegts,mpegps,mpegvideo,h264,hevc,mp3,aac,wav,flac,ogg,ape,aiff,ac3,image_png_pipe,image_jpeg_pipe,image_bmp_pipe,image_tiff_pipe,image_webp_pipe,image2,image2pipe,apng \
 --enable-muxer=gif,apng,ico,avif,avi,flv,asf,mpeg1system,mpeg2vob,mpegts,tgp,adts,aiff,amr,ac3,image2,mp4,mov,ipod,matroska,webm,mp3,wav,flac,opus,ogg \
 --enable-decoder=gif,dds,targa,libjxl,amrnb,amrwb,mjpeg,png,bmp,tiff,webp,apng,h264,hevc,libdav1d,vp8,vp9,mpeg1video,mpeg2video,mpeg4,h263,flv,wmv1,wmv2,wmv3,vc1,msmpeg4v2,msmpeg4v3,prores,rawvideo,dvvideo,ffv1 \
 --enable-decoder=aac,aac_latm,mp3,mp3float,mp2,mp2float,vorbis,opus,flac,ape,alac,ac3,eac3,dca,truehd,wmav1,wmav2,wmapro,wmalossless,pcm_s16le,pcm_s16be,pcm_s24le,pcm_s24be,pcm_s32le,pcm_s32be,pcm_u8,pcm_f32le,pcm_f64le,pcm_alaw,pcm_mulaw,adpcm_ima_wav,adpcm_ms \
 --enable-encoder=gif,tiff,targa,apng,libaom_av1,libjxl,mpeg4,mpeg1video,mpeg2video,wmv2,wmav2,mp2,pcm_s16be,ac3,alac,libvorbis,libopencore_amrnb,mjpeg,png,bmp,libwebp,libx264,libx265,libvpx_vp9,aac,libmp3lame,libopus,pcm_s16le,flac \
 --enable-parser=amr,gif,jpegxl,aac,aac_latm,ac3,av1,bmp,dca,flac,h264,hevc,mjpeg,mpeg4video,mpegaudio,mpegvideo,opus,png,vorbis,vp8,vp9,webp,vc1 \
 --enable-bsf=aac_adtstoasc,extract_extradata,h264_mp4toannexb,hevc_mp4toannexb,vp9_superframe,av1_frame_merge \
 --enable-filter=asetpts,split,palettegen,paletteuse,setsar,scale,format,pad,crop,fps,transpose,hflip,vflip,rotate,aresample,aformat,pan,anull,null,trim,atrim,buffer,buffersink,abuffer,abuffersink \
 --extra-cflags='-ffunction-sections -fdata-sections' --extra-ldflags='-Wl,--gc-sections' > configure-summary.txt
make -j"${JOBS:-12}" >make.log 2>&1
make install-progs install-libs >>make.log 2>&1
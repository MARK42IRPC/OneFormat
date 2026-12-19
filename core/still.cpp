// Small Windows helper for HEIC and uncompressed DDS. PNG bridges FFmpeg and libheif.
#include <cstdio>
#include <cwchar>
#include <cstdint>
#include <vector>
#include <png.h>
#include <libheif/heif.h>
#include <memory>
#include <cstring>
using Bytes=std::vector<unsigned char>;
using Stream=std::unique_ptr<FILE,decltype(&fclose)>;
static bool fits(uint32_t w,uint32_t h){return w&&h&&uint64_t(w)*h<=100000000;}
static bool dds(FILE* file,const Bytes& pixels,uint32_t w,uint32_t h){
    uint32_t header[32]={0x20534444,124,0x100f,h,w,w*4};
    header[19]=32;header[20]=0x41;header[22]=32;
    header[23]=255;header[24]=0xff00;header[25]=0xff0000;header[26]=0xff000000;header[27]=0x1000;
    return fwrite(header,1,sizeof(header),file)==sizeof(header)&&fwrite(pixels.data(),1,pixels.size(),file)==pixels.size();
}
static heif_error writeChunk(heif_context*,const void* data,size_t n,void* stream){
    return fwrite(data,1,n,(FILE*)stream)==n?heif_error{heif_error_Ok,heif_suberror_Unspecified,"OK"}:
        heif_error{heif_error_Encoding_error,heif_suberror_Unspecified,"Write failed"};
}
#define CHECK(expr) do{auto e=(expr);if(e.code){fprintf(stderr,"%s\n",e.message);return 2;}}while(0)
int wmain(int argc,wchar_t** argv)try{
    if(argc!=5)return 1;
    Stream in(_wfopen(argv[2],L"rb"),fclose),out(_wfopen(argv[3],L"wb"),fclose);
    if(!in||!out)return 1;
    std::unique_ptr<heif_context,decltype(&heif_context_free)> ctx(heif_context_alloc(),heif_context_free);
    if(!ctx)return 1;
    png_image png{};png.version=PNG_IMAGE_VERSION;
    heif_image* img=nullptr;
    if(!wcscmp(argv[1],L"decode")){
        _fseeki64(in.get(),0,SEEK_END);auto n=_ftelli64(in.get());rewind(in.get());
        if(n<=0||n>512*1024*1024)return 2;
        Bytes data(n);if(fread(data.data(),1,n,in.get())!=size_t(n))return 2;
        CHECK(heif_context_read_from_memory(ctx.get(),data.data(),data.size(),nullptr));
        heif_image_handle* handle=nullptr;
        CHECK(heif_context_get_primary_image_handle(ctx.get(),&handle));
        png.width=heif_image_handle_get_width(handle);png.height=heif_image_handle_get_height(handle);
        if(!fits(png.width,png.height))return 2;
        CHECK(heif_decode_image(handle,&img,heif_colorspace_RGB,heif_chroma_interleaved_RGBA,nullptr));
        heif_image_handle_release(handle);
        int stride=0;auto pixels=heif_image_get_plane_readonly(img,heif_channel_interleaved,&stride);
        png.format=PNG_FORMAT_RGBA;
        if(!pixels||stride<int(png.width*4)||heif_image_get_primary_height(img)!=int(png.height)||
           !png_image_write_to_stdio(&png,out.get(),0,pixels,stride,nullptr))return 3;
    }else{
        if(!png_image_begin_read_from_stdio(&png,in.get())||!fits(png.width,png.height))return 3;
        png.format=PNG_FORMAT_RGBA;Bytes data(PNG_IMAGE_SIZE(png));
        if(!png_image_finish_read(&png,nullptr,data.data(),0,nullptr))return 3;
        if(!wcscmp(argv[1],L"dds"))return dds(out.get(),data,png.width,png.height)&&!fflush(out.get())?0:4;
        CHECK(heif_image_create(png.width,png.height,heif_colorspace_RGB,heif_chroma_interleaved_RGBA,&img));
        CHECK(heif_image_add_plane(img,heif_channel_interleaved,png.width,png.height,8));
        int stride=0;auto dest=heif_image_get_plane(img,heif_channel_interleaved,&stride);
        if(!dest||stride<int(png.width*4))return 3;
        for(unsigned y=0;y<png.height;++y)memcpy(dest+size_t(y)*stride,data.data()+size_t(y)*png.width*4,png.width*4);
        heif_encoder* enc=nullptr;
        CHECK(heif_context_get_encoder_for_format(ctx.get(),heif_compression_HEVC,&enc));
        CHECK(heif_encoder_set_lossy_quality(enc,_wtoi(argv[4])));
        CHECK(heif_context_encode_image(ctx.get(),img,enc,nullptr,nullptr));
        heif_encoder_release(enc);
        heif_writer writer{1,writeChunk};
        CHECK(heif_context_write(ctx.get(),&writer,out.get()));
    }
    heif_image_release(img);
    return fflush(out.get())?4:0;
}catch(...){return 5;}

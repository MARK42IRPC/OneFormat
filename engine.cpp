#include "api.h"
#include "media.h"
#include <algorithm>
#include <filesystem>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <objbase.h>
#pragma comment(lib,"ole32.lib")

namespace {
namespace fs = std::filesystem;
using std::to_wstring;
struct Handle {
    HANDLE h = nullptr;
    ~Handle(){ if(h && h!=INVALID_HANDLE_VALUE) CloseHandle(h); }
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    explicit Handle(HANDLE value=nullptr):h(value){}
};
S tool(const wchar_t* name){
    wchar_t exe[32768];
    DWORD n=GetModuleFileNameW(nullptr,exe,32768);
    if(n && n<32768){
        auto dir=fs::path(exe).parent_path()/L"Engine";
        auto development=dir/L"bin"/name;
        if(fs::is_regular_file(development))return development.native();
        return (dir/name).native();
    }
    throw std::runtime_error("Application path unavailable");
}
S utf8(const std::string& s){
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0);
    S result(n,0);
    if(n) MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),result.data(),n);
    return result;
}
const S cancelled=L"已取消";
// No shell. Only the pipe writer and NUL input are inherited by the child.
S run(const S& exe,const S& args,std::atomic_bool& stop,std::string& text,
      std::function<void(const std::string&)> line={}){
    if(stop) return cancelled;
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    Handle rd,wr,in(CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr));
    if(in.h==INVALID_HANDLE_VALUE || !CreatePipe(&rd.h,&wr.h,&sa,0) || !SetHandleInformation(rd.h,HANDLE_FLAG_INHERIT,0)) return L"无法创建进程管道";
    STARTUPINFOEXW si{};
    si.StartupInfo.cb=sizeof(si);
    si.StartupInfo.dwFlags=STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput=in.h;
    si.StartupInfo.hStdOutput=si.StartupInfo.hStdError=wr.h;
    SIZE_T size=0;
    InitializeProcThreadAttributeList(nullptr,1,0,&size);
    std::vector<char> buf(size);
    si.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(buf.data());
    if(!InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&size)) return L"无法初始化进程属性";
    HANDLE handles[]={in.h,wr.h};
    PROCESS_INFORMATION pi{};
    S cmd=L"\""+exe+L"\" "+args;
    BOOL ok=UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,handles,sizeof(handles),nullptr,nullptr) &&
        CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT,nullptr,nullptr,&si.StartupInfo,&pi);
    DWORD error=GetLastError();
    DeleteProcThreadAttributeList(si.lpAttributeList);
    if(!ok) return L"无法启动 "+exe+L"，系统错误 "+to_wstring(error);
    Handle process(pi.hProcess),thread(pi.hThread);
    CloseHandle(wr.h); wr.h=nullptr;
    struct Guard {
        HANDLE h;
        ~Guard(){ if(WaitForSingleObject(h,0)==WAIT_TIMEOUT){ TerminateProcess(h,1); WaitForSingleObject(h,INFINITE); } }
    } guard{process.h};
    std::string pending;
    bool done=false;
    for(;;){
        if(stop) return cancelled;
        DWORD available=0,got=0;
        char bytes[4096];
        if(PeekNamedPipe(rd.h,nullptr,0,nullptr,&available,nullptr) && available){
            if(!ReadFile(rd.h,bytes,std::min<DWORD>(available,sizeof(bytes)),&got,nullptr)) return L"读取转换进程失败";
            pending.append(bytes,got);
            size_t pos;
            while((pos=pending.find('\n'))!=std::string::npos){
                auto row=pending.substr(0,pos);
                if(!row.empty() && row.back()=='\r') row.pop_back();
                if(line) line(row);
                if(!line || row.find('=')==std::string::npos) text+=row+"\n";
                pending.erase(0,pos+1);
            }
            if(text.size()>32768) text.erase(0,text.size()-32768);
            if(pending.size()>32768) pending.clear();
        } else if(done) break;
        else done=WaitForSingleObject(process.h,30)==WAIT_OBJECT_0;
    }
    text+=pending;
    DWORD code=1;
    if(!GetExitCodeProcess(process.h,&code) || code) return L"媒体处理失败："+(text.empty()?to_wstring(code):utf8(text.substr(0,800)));
    return {};
}
// Exclude playlists, concat scripts and network protocols for both passes.
const S inputFlags=L" -protocol_whitelist file -format_whitelist mov,matroska,avi,flv,asf,mpegts,mpeg,mpegvideo,h264,hevc,mp3,aac,wav,flac,ogg,ape,aiff,ac3,opus,png_pipe,jpeg_pipe,bmp_pipe,webp_pipe,tiff_pipe,gif,ico,amr,dds_pipe,jpegxl_pipe,image2,image2pipe,apng";
S optionsFor(const S& path){
    auto hint=media::inspect(path.c_str());
    if(!hint.type && !_wcsicmp(fs::path(path).extension().c_str(),L".tga"))return inputFlags+L" -f image2 -pattern_type none";
    return hint.demux?inputFlags+L" -f "+hint.demux:inputFlags;
}
struct Media { bool video=false,audio=false; double seconds=0; };
S probe(const S& path,std::atomic_bool& stop,Media& media){
    std::string out;
    S err=run(tool(L"ffprobe.exe"),L"-v error"+optionsFor(path)+L" -show_entries stream=codec_type,width,height:format=duration -of default=nw=1 -i \""+path+L"\"",stop,out);
    if(!err.empty()) return err;
    auto positive=[&](const char* field){
        size_t pos=0;
        while((pos=out.find(field,pos))!=std::string::npos){
            pos+=std::strlen(field);
            if(std::strtol(out.c_str()+pos,nullptr,10)>0)return true;
        }
        return false;
    };
    media.video=out.find("codec_type=video")!=std::string::npos&&positive("width=")&&positive("height=");
    media.audio=out.find("codec_type=audio")!=std::string::npos;
    auto pos=out.find("duration=");
    if(pos!=std::string::npos) media.seconds=std::strtod(out.c_str()+pos+9,nullptr);
    return {};
}
struct Temp {
    fs::path dir,file;
    ~Temp(){
        DeleteFileW(file.c_str());
        for(auto name:{L"source.png",L"pixels.png",L"check.png",L"audio.wav"})DeleteFileW((dir/name).c_str());
        RemoveDirectoryW(dir.c_str());
    }
};
}

S convert(const S& path,const Options& o,std::atomic_bool& cancel,std::function<void(int)> progress,S* published) try {
    if(published)published->clear();
    if(cancel) return cancelled;
    if(path.empty() || path.find_first_of(L"\"*?")!=S::npos || path.find(L'\0')!=S::npos) return L"无效的文件路径";
    auto src=fs::absolute(path);
    const auto& p=src.native();
    if(p.size()<3 || p[1]!=L':' || p.find(L':',2)!=S::npos || GetDriveTypeW(src.root_path().c_str())==DRIVE_REMOTE || !fs::is_regular_file(src)) return L"请选择本地媒体文件";
    const S& targetFormat=o.format;
    const S f=targetFormat==L"heif"?L"heic":targetFormat==L"mpeg"?L"mpg":
              targetFormat==L"mts"?L"m2ts":targetFormat==L"aif"?L"aiff":targetFormat;
    bool image=formats::picture(f),video=formats::movie(f),audio=formats::sound(f);
    if(!image && !video && !audio) return L"目标格式不支持";
    if(video && !o.codec.empty() && (!formats::canChooseCodec(f) || (o.codec!=L"h264" && o.codec!=L"hevc"))) return L"视频编码与封装不兼容";
    if(progress) progress(0);
    GUID id{}; wchar_t token[40];
    if(FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id,token,40)) return L"无法创建临时文件名";
    auto dir=src.parent_path()/(S(L".OneFormat-")+token);
    const S extension=f==L"alac"?L"m4a":targetFormat;
    if(!CreateDirectoryW(dir.c_str(),nullptr)) return L"不能写入源文件目录";
    Temp tmp{dir,dir/(L"output."+extension)};
    SetFileAttributesW(dir.c_str(),FILE_ATTRIBUTE_HIDDEN);
    std::string log;
    auto quote=[](const fs::path& path){return L"\""+path.native()+L"\"";};
    auto still=[&](const S& mode,const fs::path& input,const fs::path& output){
        return run(tool(L"still.exe"),mode+L" "+quote(input)+L" "+quote(output)+L" "+to_wstring(std::clamp(o.quality,1,100)),cancel,log);
    };
    S input=p,ext=src.extension().native();
    for(auto& c:ext)c=towlower(c);
    const auto hint=media::inspect(p.c_str());
    if(ext==L".svg" && !hint.type){
        // Only standalone vector files. Avoid resolving local or remote image references.
        if(fs::file_size(src)>32*1024*1024)return L"SVG 文件过大";
        std::ifstream stream(src,std::ios::binary);
        std::string svg((std::istreambuf_iterator<char>(stream)),{});
        if(svg.find('\0')!=std::string::npos||svg.find("<svg")==std::string::npos||
           svg.find("<!ENTITY")!=std::string::npos||svg.find("<image")!=std::string::npos||
           svg.find(":image")!=std::string::npos||svg.find("feImage")!=std::string::npos)
            return L"仅支持不含外部图片的独立 SVG";
        input=(dir/L"source.png").native();
        S size=o.width>0?L"--width "+to_wstring(o.width)+L" ":L"";
        if(auto e=run(tool(L"resvg.exe"),size+quote(src)+L" "+quote(input),cancel,log);!e.empty())return e;
    }else if(hint.heic || (!hint.type&&(ext==L".heic"||ext==L".heif"))){
        input=(dir/L"source.png").native();
        if(auto e=still(L"decode",src,input);!e.empty())return e;
    }
    Media source;
    if(auto e=probe(input,cancel,source); !e.empty()) return e;
    if(audio && !source.audio) return L"源文件没有音轨";
    if(!audio && !source.video) return L"没有可用画面";
    int q=o.quality>=100?0:o.quality>=90?1:o.quality>=75?2:o.quality>=50?3:4;
    constexpr int crf[]={16,19,23,28,35},kbps[]={320,256,192,128,64},jpeg[]={2,3,5,10,18};
    S args=L"-v error -xerror -nostdin -n -nostats -progress pipe:1"+optionsFor(input);
    if(image&&o.start>0)args+=L" -ss "+to_wstring(o.start);
    args+=L" -i "+quote(input)+L" -sn -dn";
    bool bridge=f==L"dds"||f==L"heic";
    auto destination=f==L"ape"?dir/L"audio.wav":bridge?dir/L"pixels.png":tmp.file;
    if(image){
        args+=L" -an";
        S resize=o.width>0?L"scale="+to_wstring(o.width)+L":-1":L"";
        if(f==L"ico"){
            int stream=0;
            for(int side:{256,128,64,48,32,16}){
                auto index=to_wstring(stream++);
                S dims=to_wstring(side)+L":"+to_wstring(side);
                args+=L" -map 0:v:0 -frames:v:"+index+L" 1 -filter:v:"+index+
                      L" format=rgba,scale="+dims+L":force_original_aspect_ratio=decrease,pad="+dims+L":(ow-iw)/2:(oh-ih)/2:color=black@0";
            }
            args+=L" -c:v png -pix_fmt rgba -f ico";
        }else if(formats::animated(f)){
            const bool movieInput=media::classifyPath(p.c_str())==media::video;
            if(o.duration>0)args+=L" -t "+to_wstring(o.duration);
            S filter=movieInput&&o.fps>0?L"fps="+to_wstring(o.fps):L"";
            if(!resize.empty())filter+=(filter.empty()?L"":L",")+resize;
            if(f==L"gif"){
                if(!filter.empty())filter+=L",";
                filter+=L"split[a][b];[a]palettegen=stats_mode=single[p];[b][p]paletteuse=new=1";
                args+=L" -map 0:v:0 -vf \""+filter+L"\" -c:v gif -loop 0 -f gif";
            }else{
                args+=L" -map 0:v:0 -c:v apng -plays 0 -f apng";
                if(!filter.empty())args+=L" -vf "+filter;
            }
        }else{
            args+=L" -map 0:v:0 -frames:v 1";
            if(f==L"avif")args+=L" -c:v libaom-av1 -still-picture 1 -cpu-used 6 -crf "+to_wstring(crf[q]+6)+L" -f avif";
            else args+=L" -f image2 -update 1";
            if(f==L"jpg"||f==L"jfif") args+=L" -c:v mjpeg -q:v "+to_wstring(jpeg[q]);
            if(f==L"webp") args+=L" -c:v libwebp -quality "+to_wstring(std::clamp(o.quality,1,100));
            if(f==L"jfif")resize+=resize.empty()?L"setsar=1":L",setsar=1";
            if(f==L"tga")args+=L" -c:v targa";
            if(f==L"jxl")args+=L" -c:v libjxl -distance "+to_wstring((100-std::clamp(o.quality,1,100))/15.);
            if(!resize.empty())args+=L" -vf "+resize;
        }
    }
    bool disc=f==L"mpg"||f==L"vob";
    if(video){
        args+=L" -map 0:V:0 -pix_fmt yuv420p";
        if(f==L"webm") args+=L" -c:v libvpx-vp9 -row-mt 1 -cpu-used 4 -b:v 0 -crf "+to_wstring(crf[q]+8);
        else if(f==L"avi"||f==L"wmv"||disc){
            args+=f==L"avi"?L" -c:v mpeg4":f==L"wmv"?L" -c:v wmv2":L" -c:v mpeg2video";
            args+=L" -q:v "+to_wstring(jpeg[q]);
            if(disc)args+=f==L"vob"?L" -f vob":L" -f mpeg";
        }else{
            args+=o.codec==L"hevc"?L" -c:v libx265":L" -c:v libx264";
            args+=L" -preset fast -crf "+to_wstring(crf[q]);
            if(o.codec==L"hevc" && f!=L"mkv"&&f!=L"ts"&&f!=L"m2ts")args+=L" -tag:v hvc1";
            if(f==L"m4v")args+=L" -f mp4";
            if(f==L"m2ts")args+=L" -f mpegts -mpegts_m2ts_mode 1";
        }
        args+=o.width>0?L" -vf scale="+to_wstring(std::max(2,o.width/2*2))+L":-2":L" -vf pad=ceil(iw/2)*2:ceil(ih/2)*2";
        if(o.fps>0)args+=L" -r "+to_wstring(o.fps);
        else if(disc)args+=L" -r 25";
        if(o.mute || !source.audio)args+=L" -an";
    }
    if(audio || (video && !o.mute && source.audio)){
        args+=L" -map 0:a:0";
        bool ac3=f==L"ac3"||f==L"m2ts"||f==L"vob";
        if(f==L"wav")args+=L" -c:a pcm_s16le";
        else if(f==L"ape")args+=L" -c:a pcm_s16le -f wav";
        else if(f==L"aiff")args+=L" -c:a pcm_s16be";
        else if(f==L"flac")args+=L" -c:a flac";
        else if(f==L"alac")args+=L" -c:a alac -f ipod";
        else if(f==L"amr")args+=L" -c:a libopencore_amrnb -ar 8000 -ac 1 -b:a 12200 -f amr";
        else{
            int rate=o.bitrate>0?o.bitrate:kbps[q];
            if(f==L"mp3"||f==L"avi")args+=L" -c:a libmp3lame";
            else if(f==L"opus"||f==L"webm")args+=L" -c:a libopus";
            else if(f==L"ogg"){
                constexpr int vorbis[]={10,8,5,3,0};
                args+=L" -c:a libvorbis -q:a "+to_wstring(vorbis[q]);
            }
            else if(f==L"wmv"||f==L"wma")args+=L" -c:a wmav2";
            else if(ac3)args+=L" -c:a ac3";
            else if(f==L"mpg")args+=L" -c:a mp2";
            else args+=L" -c:a aac";
            if(f==L"aac")args+=L" -f adts";
            if(f==L"m4b")args+=L" -f ipod";
            if(f!=L"ogg")args+=L" -b:a "+to_wstring(rate)+L"k";
        }
        if(ac3||disc)args+=L" -ar 48000";
        else if(o.rate>0)args+=L" -ar "+to_wstring(o.rate);
        if(o.channels>0)args+=L" -ac "+to_wstring(o.channels);
    }
    int last=0;
    auto onLine=[&](const std::string& row){
        if(!row.starts_with("out_time_us=") || !(source.seconds>0)) return;
        double percent=std::strtod(row.c_str()+12,nullptr)/source.seconds/10000.;
        if(!std::isfinite(percent)) return;
        int value=(int)std::clamp(percent,0.,99.);
        if(value>last && progress) progress(last=value);
    };
    if(auto e=run(tool(L"ffmpeg.exe"),args+L" "+quote(destination),cancel,log,onLine); !e.empty()) return e;
    if(f==L"ape"){
        if(auto e=run(tool(L"MAC.exe"),quote(destination)+L" "+quote(tmp.file)+L" -c2000",cancel,log);!e.empty())return e;
    }
    if(bridge){
        if(auto e=still(f==L"dds"?L"dds":L"encode",destination,tmp.file);!e.empty())return e;
    }
    if(!fs::file_size(tmp.file)) return L"生成的文件为空";
    Media result;
    auto check=tmp.file;
    if(f==L"heic"){
        check=dir/L"check.png";
        if(auto e=still(L"decode",tmp.file,check);!e.empty())return e;
    }
    if(auto e=probe(check.native(),cancel,result); !e.empty()) return e;
    if((!audio && !result.video) || ((audio || (video && source.audio && !o.mute)) && !result.audio)) return L"输出流验证失败";
    for(int i=0;i<10000;++i){
        S suffix=i?L" ("+to_wstring(i)+L")":L"";
        auto target=src.parent_path()/(src.stem().native()+suffix+L"."+extension);
        if(cancel) return cancelled;
        if(MoveFileW(tmp.file.c_str(),target.c_str())){
            if(published)*published=target.native();
            if(progress) progress(100);
            return {};
        }
        DWORD error=GetLastError();
        if(error!=ERROR_ALREADY_EXISTS && error!=ERROR_FILE_EXISTS) return L"保存文件失败，系统错误 "+to_wstring(error);
    }
    return L"同名文件过多";
} catch(const fs::filesystem_error& e){ return L"文件访问失败："+to_wstring(e.code().value()); }
catch(...){ return L"转换异常"; }

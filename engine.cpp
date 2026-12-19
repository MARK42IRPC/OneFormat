#include "api.h"
#include "media.h"
#include <algorithm>
#include <filesystem>
#include <cmath>
#include <cstdlib>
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
const S inputFlags=L" -protocol_whitelist file -format_whitelist mov,matroska,avi,flv,asf,mpegts,mpeg,mpegvideo,h264,hevc,mp3,aac,wav,flac,ogg,ape,aiff,ac3,opus,png_pipe,jpeg_pipe,bmp_pipe,webp_pipe,tiff_pipe,gif,ico,image2,image2pipe,apng";
S optionsFor(const S& path){
    auto hint=media::inspect(path.c_str());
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
    ~Temp(){ DeleteFileW(file.c_str()); RemoveDirectoryW(dir.c_str()); }
};
}

S convert(const S& path,const Options& o,std::atomic_bool& cancel,std::function<void(int)> progress,S* published) try {
    if(published)published->clear();
    if(cancel) return cancelled;
    if(path.empty() || path.find_first_of(L"\"*?")!=S::npos || path.find(L'\0')!=S::npos) return L"无效的文件路径";
    auto src=fs::absolute(path);
    const auto& p=src.native();
    if(p.size()<3 || p[1]!=L':' || p.find(L':',2)!=S::npos || GetDriveTypeW(src.root_path().c_str())==DRIVE_REMOTE || !fs::is_regular_file(src)) return L"请选择本地媒体文件";
    const S& f=o.format;
    bool image=f==L"jpg"||f==L"png"||f==L"webp"||f==L"bmp";
    bool video=f==L"mp4"||f==L"mkv"||f==L"mov"||f==L"webm";
    bool audio=f==L"mp3"||f==L"m4a"||f==L"wav"||f==L"flac"||f==L"opus";
    if(!image && !video && !audio) return L"目标格式不支持";
    if(video && !o.codec.empty() && (f==L"webm" || (o.codec!=L"h264" && o.codec!=L"hevc"))) return L"视频编码与封装不兼容";
    if(progress) progress(0);
    Media source;
    if(auto e=probe(p,cancel,source); !e.empty()) return e;
    if(audio && !source.audio) return L"源文件没有音轨";
    if(!audio && !source.video) return L"没有可用画面";
    int q=o.quality>=100?0:o.quality>=90?1:o.quality>=75?2:o.quality>=50?3:4;
    constexpr int crf[]={16,19,23,28,35},kbps[]={320,256,192,128,64},jpeg[]={2,3,5,10,18};
    S args=L"-v error -xerror -nostdin -n -nostats -progress pipe:1"+optionsFor(p)+L" -i \""+p+L"\" -sn -dn";
    if(image){
        args+=L" -map 0:v:0 -frames:v 1 -an -f image2 -update 1";
        if(f==L"jpg") args+=L" -c:v mjpeg -q:v "+to_wstring(jpeg[q]);
        if(f==L"webp") args+=L" -c:v libwebp -quality "+to_wstring(std::clamp(o.quality,1,100));
        if(o.width>0) args+=L" -vf scale="+to_wstring(o.width)+L":-1";
    }
    if(video){
        args+=L" -map 0:V:0 -pix_fmt yuv420p";
        if(f==L"webm") args+=L" -c:v libvpx-vp9 -row-mt 1 -cpu-used 4 -b:v 0 -crf "+to_wstring(crf[q]+8);
        else {
            args+=o.codec==L"hevc"?L" -c:v libx265":L" -c:v libx264";
            args+=L" -preset fast -crf "+to_wstring(crf[q]);
            if(o.codec==L"hevc" && f!=L"mkv") args+=L" -tag:v hvc1";
        }
        args+=o.width>0?L" -vf scale="+to_wstring(std::max(2,o.width/2*2))+L":-2":L" -vf pad=ceil(iw/2)*2:ceil(ih/2)*2";
        if(o.fps>0) args+=L" -r "+to_wstring(o.fps);
        if(o.mute || !source.audio) args+=L" -an";
    }
    if(audio || (video && !o.mute && source.audio)){
        args+=L" -map 0:a:0";
        if(f==L"wav") args+=L" -c:a pcm_s16le";
        else if(f==L"flac") args+=L" -c:a flac";
        else {
            args+=f==L"mp3"?L" -c:a libmp3lame":(f==L"opus"||f==L"webm")?L" -c:a libopus":L" -c:a aac";
            args+=L" -b:a "+to_wstring(o.bitrate>0?o.bitrate:kbps[q])+L"k";
        }
        if(o.rate>0) args+=L" -ar "+to_wstring(o.rate);
        if(o.channels>0) args+=L" -ac "+to_wstring(o.channels);
    }
    GUID id{}; wchar_t token[40];
    if(FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id,token,40)) return L"无法创建临时文件名";
    auto dir=src.parent_path()/(S(L".OneFormat-")+token);
    auto file=dir/(L"output."+f);
    if(!CreateDirectoryW(dir.c_str(),nullptr)) return L"不能写入源文件目录";
    Temp tmp{std::move(dir),std::move(file)};
    SetFileAttributesW(tmp.dir.c_str(),FILE_ATTRIBUTE_HIDDEN);
    std::string log;
    int last=0;
    auto onLine=[&](const std::string& row){
        if(!row.starts_with("out_time_us=") || !(source.seconds>0)) return;
        double percent=std::strtod(row.c_str()+12,nullptr)/source.seconds/10000.;
        if(!std::isfinite(percent)) return;
        int value=(int)std::clamp(percent,0.,99.);
        if(value>last && progress) progress(last=value);
    };
    if(auto e=run(tool(L"ffmpeg.exe"),args+L" \""+tmp.file.native()+L"\"",cancel,log,onLine); !e.empty()) return e;
    if(!fs::file_size(tmp.file)) return L"生成的文件为空";
    Media result;
    if(auto e=probe(tmp.file.native(),cancel,result); !e.empty()) return e;
    if((!audio && !result.video) || ((audio || (video && source.audio && !o.mute)) && !result.audio)) return L"输出流验证失败";
    for(int i=0;i<10000;++i){
        S suffix=i?L" ("+to_wstring(i)+L")":L"";
        auto target=src.parent_path()/(src.stem().native()+suffix+L"."+f);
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

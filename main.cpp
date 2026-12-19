#include "api.h"
#include <commctrl.h>
#include <shellapi.h>
#include <commdlg.h>
#include <filesystem>
#include <thread>
#include <algorithm>
#include <cwctype>
namespace fs=std::filesystem;
using std::to_wstring;
using Files=std::vector<S>;
#include <cmath>
#include "media.h"
int kind(const S& ext){return media::extension(L"."+ext);}
#include "recycle.h"
#include "panel.h"
struct Job {
 ConversionPanel panel;
 int sourceType=0; bool recycleSource=false; int kept=0; S warnings;
 Files paths,targets; Options o; std::atomic_bool cancel=false; std::thread worker;
 S errors; int failed=0;
};
void choices(HWND h,int id,const Files& labels,int initial=0){
 for(auto& s:labels)SendDlgItemMessage(h,id,CB_ADDSTRING,0,(LPARAM)s.c_str());
 SendDlgItemMessage(h,id,CB_SETCURSEL,initial,0);
}
int indexOf(HWND h,int id){return (int)SendDlgItemMessage(h,id,CB_GETCURSEL,0,0);}
INT_PTR CALLBACK advanced(HWND h,UINT msg,WPARAM w,LPARAM l){
 auto* j=(Job*)GetWindowLongPtr(h,DWLP_USER);
 RECT* suggested=nullptr;
 if(j){
  auto& panel=j->panel;
  if(msg==WM_ERASEBKGND){panel.paint((HDC)w);return TRUE;}
  if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORBTN)return panel.color((HWND)l,(HDC)w);
  if(msg==WM_NOTIFY&&panel.button((NMCUSTOMDRAW*)l)){
   SetWindowLongPtr(h,DWLP_MSGRESULT,CDRF_SKIPDEFAULT);return TRUE;
  }
  if(msg==WM_DPICHANGED){suggested=(RECT*)l;panel.init(h,HIWORD(w));}
 }
 if(msg==WM_INITDIALOG){
  j=(Job*)l; SetWindowLongPtr(h,DWLP_USER,l);
  j->panel.init(h,GetDpiForWindow(h));
  S title=j->paths.size()==1?fs::path(j->paths.front()).filename().wstring():L"批量转换 · "+to_wstring(j->paths.size())+L" 个文件";
  SetDlgItemText(h,10,title.c_str());
  Files labels=j->targets;
  for(auto& s:labels){for(auto& c:s)c=towupper(c);if(s==L"ALAC")s+=L" (M4A)";
   else if(s==L"AMR")s+=L" (8 kHz 单声道)";
   else if(s==L"ICO")s+=L" (16–256 px)";
   else if(kind(s)==3 && j->sourceType==media::video)s+=L"  ·  提取音频";
   else if(kind(s)==1 && j->sourceType==media::video)s+=(s==L"GIF"||s==L"APNG")?L"  ·  动图":L"  ·  截图";}
  SetDlgItemText(h,30,L"0");SetDlgItemText(h,31,L"5");
  for(int id:{30,31})SendDlgItemMessage(h,id,EM_SETLIMITTEXT,12,0);
  choices(h,20,labels);choices(h,21,{L"感知无损",L"90%   高质量",L"75%   均衡",L"50%   小体积",L"25%   极限压缩"},2);
  choices(h,22,{L"自动",L"H.264",L"H.265 / HEVC"});
  choices(h,23,{L"保持原始",L"640 px",L"1280 px",L"1920 px",L"2560 px",L"3840 px"});
  choices(h,24,{L"保持原始",L"10 fps",L"12 fps",L"15 fps",L"24 fps",L"25 fps",L"30 fps",L"50 fps",L"60 fps"});
  SendDlgItemMessage(h,24,CB_SETMINVISIBLE,9,0);
  choices(h,25,{L"跟随质量",L"64 kbps",L"128 kbps",L"192 kbps",L"256 kbps",L"320 kbps"});
  choices(h,26,{L"自动",L"44100 Hz",L"48000 Hz"});choices(h,27,{L"自动",L"单声道",L"立体声"});
 }else if(!suggested&&(msg!=WM_COMMAND||!j))return FALSE;
 if(msg==WM_COMMAND&&LOWORD(w)==IDCANCEL){EndDialog(h,0);return TRUE;}
 if(msg==WM_COMMAND&&LOWORD(w)!=IDOK&&LOWORD(w)!=28&&!(LOWORD(w)==20&&HIWORD(w)==CBN_SELCHANGE))return FALSE;
 auto& o=j->o; o.format=j->targets.at(indexOf(h,20));
 bool video=kind(o.format)==2,image=kind(o.format)==1;
 bool lossless=formats::fixed(o.format);
 bool fromVideo=j->sourceType==media::video;
 bool capture=image&&fromVideo, animation=capture&&formats::animated(o.format);
 bool haveSound=j->sourceType!=media::image && !image && o.format!=L"amr";
 o.mute=video&&(!haveSound||IsDlgButtonChecked(h,28)==BST_CHECKED);
 bool sound=haveSound&&!o.mute;
 bool enabled[]={true,!lossless,video&&formats::canChooseCodec(o.format),(image&&o.format!=L"ico")||video,video||animation,
    sound&&!lossless&&o.format!=L"ogg",sound&&!formats::in(o.format,{L"opus",L"webm",L"mpg",L"mpeg",L"vob",L"m2ts",L"mts",L"ac3"}),sound,video&&haveSound};
 j->panel.target=o.format;
 for(auto& c:j->panel.target)c=towupper(c);
 j->panel.layout(enabled,video,image,!video&&!image&&j->sourceType==media::video,o.mute,capture,animation,suggested);
 if(msg==WM_COMMAND&&LOWORD(w)==20&&HIWORD(w)==CBN_SELCHANGE)CheckDlgButton(h,29,BST_UNCHECKED);
 ShowWindow(GetDlgItem(h,29),capture?SW_HIDE:SW_SHOW);
 if(capture)CheckDlgButton(h,29,BST_UNCHECKED);
 SetDlgItemText(h,29,!video&&!image&&j->sourceType==media::video?L"提取成功后将源视频移入回收站":L"转换成功后将源文件移入回收站");
 if(msg==WM_COMMAND&&LOWORD(w)==IDOK){
  if(capture){
   auto seconds=[&](int id){
    wchar_t v[32]{},*end=nullptr;GetDlgItemText(h,id,v,32);
    double n=wcstod(v,&end);
    return end!=v&&!*end&&std::isfinite(n)&&n>=0&&n<=864000?n:-1.;
   };
   o.start=seconds(30);o.duration=animation?seconds(31):0;
   if(o.start<0||o.duration<0){MessageBox(h,L"请输入有效的秒数，可使用小数。",L"一键格式",MB_ICONWARNING);return TRUE;}
  }
  j->recycleSource=IsDlgButtonChecked(h,29)==BST_CHECKED;
  auto value=[&](int id,Files values){return enabled[id-20]?values.at(indexOf(h,id)):S{};};
  auto num=[&](int id){wchar_t text[64]{};GetDlgItemText(h,id,text,64);return enabled[id-20]?_wtoi(text):0;};
  o.quality=_wtoi(value(21,{L"100",L"90",L"75",L"50",L"25"}).c_str());if(!o.quality)o.quality=75;
  o.codec=value(22,{L"",L"h264",L"hevc"});o.width=num(23);o.fps=num(24);o.bitrate=num(25);o.rate=num(26);o.channels=enabled[7]?indexOf(h,27):0;
  EndDialog(h,1);
 }
 return TRUE;
}
constexpr UINT Update=WM_APP+1,Done=WM_APP+2;
INT_PTR CALLBACK progressDlg(HWND h,UINT msg,WPARAM w,LPARAM l){
 auto* j=(Job*)GetWindowLongPtr(h,DWLP_USER);
 if(msg==WM_INITDIALOG){
  j=(Job*)l;SetWindowLongPtr(h,DWLP_USER,l);
  j->worker=std::thread([j,h]{
   const bool comReady=j->recycleSource&&SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED));
   for(size_t i=0;i<j->paths.size()&&!j->cancel;i++){
    auto tick=[=](int p){PostMessage(h,Update,i,std::clamp(p,0,100));};tick(0);S err;
    try{
     recycle::Source source;S published;
     if(comReady)source.capture(j->paths[i]);
     err=convert(j->paths[i],j->o,j->cancel,tick,&published);
     if(j->recycleSource&&err.empty()&&!j->cancel){
      recycle::File output;LARGE_INTEGER size{};
      bool done=comReady&&!published.empty()&&output.open(published.c_str(),FILE_SHARE_READ)&&
          GetFileSizeEx(output.h,&size)&&size.QuadPart>0&&recycle::send(source,j->cancel);
      if(!done&&!j->cancel&&++j->kept<=4)j->warnings+=L"\n"+fs::path(j->paths[i]).filename().wstring();
     }
    }catch(...){err=L"无法处理此文件";}
    if(!err.empty()&&!j->cancel && ++j->failed<=4)j->errors+=L"\n\n"+fs::path(j->paths[i]).filename().wstring()+L"："+err.substr(0,400);
   }
   if(comReady)CoUninitialize();
   PostMessage(h,Done,0,0);
  });return TRUE;
 }
 if(msg==Update){
  int p=int((w*100+l)/j->paths.size());SendDlgItemMessage(h,11,PBM_SETPOS,p,0);
  SetDlgItemText(h,10,j->paths[w].c_str());
  S s=to_wstring(w+1)+L" / "+to_wstring(j->paths.size())+L"     ·     总进度 "+to_wstring(p)+L"%";
  SetDlgItemText(h,12,s.c_str());return TRUE;
 }
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(w)==IDCANCEL)){
  j->cancel=true;EnableWindow(GetDlgItem(h,IDCANCEL),FALSE);SetDlgItemText(h,IDCANCEL,L"取消中…");return TRUE;
 }
 if(msg==Done){j->worker.join();DestroyWindow(h);return TRUE;}return FALSE;
}
int error(const S& text){MessageBox(nullptr,text.c_str(),L"一键格式",MB_ICONERROR);return 1;}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int){
 INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_PROGRESS_CLASS};InitCommonControlsEx(&ic);
 int n;auto args=CommandLineToArgvW(GetCommandLine(),&n);Job j;S target=L"advanced";
 if(n==1){
  std::vector<wchar_t> buf(65536);OPENFILENAME of{sizeof(of)};of.lpstrFilter=L"自动识别格式（所有文件）\0*.*\0图片、视频或音频\0*.avif;*.heic;*.heif;*.jpg;*.jpeg;*.png;*.webp;*.bmp;*.tif;*.tiff;*.gif;*.ico;*.svg;*.apng;*.tga;*.dds;*.jxl;*.jfif;*.jpe;*.mp4;*.mkv;*.mov;*.avi;*.webm;*.flv;*.wmv;*.ts;*.m4v;*.mpeg;*.mpg;*.mts;*.m2ts;*.3gp;*.3g2;*.vob;*.m2v;*.h264;*.h265;*.hevc;*.avc;*.mpe;*.m2t;*.asf;*.mp3;*.wav;*.flac;*.opus;*.aac;*.ogg;*.m4a;*.ape;*.wma;*.alac;*.aiff;*.aif;*.aifc;*.amr;*.ac3;*.m4b;*.oga;*.mp2;*.mka;*.awb\0";
  of.lpstrFile=buf.data();of.nMaxFile=(DWORD)buf.size();of.Flags=OFN_EXPLORER|OFN_ALLOWMULTISELECT|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
  if(!GetOpenFileName(&of))return 0;S base=buf.data();auto p=buf.data()+base.size()+1;
  if(!*p)j.paths.push_back(base);else while(*p){j.paths.push_back((fs::path(base)/p).wstring());p+=wcslen(p)+1;}
 }else if(n>=4 && (S(args[1])==L"advanced"||kind(args[1])) && wcsspn(args[2],L"0123456789")==wcslen(args[2])){target=args[1];j.o.quality=_wtoi(args[2]);
   j.recycleSource=n>=5&&target!=L"advanced"&&S(args[3])==L"--recycle-source";
   for(int i=j.recycleSource?4:3;i<n;i++)j.paths.emplace_back(args[i]);}
 else for(int i=1;i<n;i++)j.paths.emplace_back(args[i]);
 LocalFree(args);
 int type=0;for(auto& path:j.paths){std::error_code ec;auto full=fs::absolute(path,ec);
  if(ec)return error(L"无法解析文件路径："+path);
  int k=media::classifyPath(full.c_str());
  if(!k)return error(L"未能确认媒体类型，请检查文件内容是否完整："+path);
  if(type&&type!=k){if(type==1||k==1)return error(L"请将图片与音视频分开选择。");type=3;}else type=k;
 }
 j.sourceType=type;
 auto append=[&](formats::List list){j.targets.insert(j.targets.end(),list.begin(),list.end());};
 if(type==1){
  append(formats::images);append(formats::moreImages);j.targets.push_back(L"mp4");
 }else{
  if(type==2)append(formats::videos);
  append(formats::audio);append(formats::moreAudio);
  if(type==2){append(formats::moreVideos);append(formats::frames);}
 }
 if(type==2&&formats::picture(target))j.recycleSource=false;
 if(target==L"advanced"){
  auto previous=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  INT_PTR result=DialogBoxParam(inst,MAKEINTRESOURCE(101),nullptr,advanced,(LPARAM)&j);
  if(previous)SetThreadDpiAwarenessContext(previous);
  if(result!=1)return result<0?error(L"无法打开高级转换"):0;
 }else{
  if(std::find(j.targets.begin(),j.targets.end(),target)==j.targets.end())return error(L"不支持的目标格式");j.o.format=target;
 }
 HWND h=CreateDialogParam(inst,MAKEINTRESOURCE(102),nullptr,progressDlg,(LPARAM)&j);if(!h)return error(L"无法打开进度窗口");
 auto timer=SetTimer(h,1,400,nullptr);if(!timer)ShowWindow(h,SW_SHOWNORMAL);
 MSG m;while(IsWindow(h)&&GetMessage(&m,nullptr,0,0)>0){
  if(m.message==WM_TIMER&&m.hwnd==h){KillTimer(h,timer);ShowWindow(h,SW_SHOWNOACTIVATE);continue;}
  if(!IsDialogMessage(h,&m)){TranslateMessage(&m);DispatchMessage(&m);}
 }
 if(j.worker.joinable()){j.cancel=true;j.worker.join();}
 if(j.kept)MessageBox(nullptr,(to_wstring(j.kept)+L" 个文件已转换，但无法确认源文件已移入回收站。请检查原目录和回收站。"+j.warnings).c_str(),L"一键格式",MB_ICONWARNING);
 if(j.failed)return error(to_wstring(j.failed)+L" 个文件转换失败"+j.errors);return j.cancel?2:(j.kept?3:0);
}

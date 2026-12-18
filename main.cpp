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
const Files images{L"jpg",L"png",L"webp",L"bmp"}, videos{L"mp4",L"mkv",L"mov",L"webm"}, audio{L"mp3",L"m4a",L"wav",L"flac",L"opus"};
int kind(S ext){
 for(auto& c:ext)c=towlower(c);
 for(auto [list,k]:{std::pair{L" jpg jpeg png webp bmp tif tiff ",1},{L" mp4 mkv mov webm avi flv wmv ts m4v ",2},{L" mp3 m4a wav flac opus ogg aac wma ape ",3}})
  if(!ext.empty() && S(list).find(L" "+ext+L" ")!=S::npos)return k;
 return 0;
}
struct Job {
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
 if(msg==WM_INITDIALOG){
  j=(Job*)l; SetWindowLongPtr(h,DWLP_USER,l);
  S title=j->paths.size()==1?j->paths.front():L"批量转换 · "+to_wstring(j->paths.size())+L" 个文件";
  SetDlgItemText(h,10,title.c_str());
  Files labels=j->targets;
  for(auto& s:labels){for(auto& c:s)c=towupper(c);if(kind(s)==3 && j->targets.front()==L"mp4")s+=L"  ·  提取音频";}
  choices(h,20,labels);choices(h,21,{L"感知无损",L"90%   高质量",L"75%   均衡",L"50%   小体积",L"25%   极限压缩"},2);
  choices(h,22,{L"自动",L"H.264",L"H.265 / HEVC"});
  choices(h,23,{L"保持原始",L"640 px",L"1280 px",L"1920 px",L"2560 px",L"3840 px"});
  choices(h,24,{L"保持原始",L"24 fps",L"25 fps",L"30 fps",L"50 fps",L"60 fps"});
  choices(h,25,{L"跟随质量",L"64 kbps",L"128 kbps",L"192 kbps",L"256 kbps",L"320 kbps"});
  choices(h,26,{L"自动",L"44100 Hz",L"48000 Hz"});choices(h,27,{L"自动",L"单声道",L"立体声"});
 }else if(msg!=WM_COMMAND)return FALSE;
 if(LOWORD(w)==IDCANCEL && msg==WM_COMMAND){EndDialog(h,0);return TRUE;}
 auto& o=j->o; o.format=j->targets.at(indexOf(h,20));
 bool video=kind(o.format)==2,image=kind(o.format)==1;
 bool lossless=o.format==L"wav"||o.format==L"flac"||o.format==L"bmp"||o.format==L"png";
 o.mute=video&&IsDlgButtonChecked(h,28)==BST_CHECKED;
 bool sound=!image&&!o.mute;
 bool enabled[]={true,!lossless,video&&o.format!=L"webm",image||video,video,sound&&!lossless,sound&&o.format!=L"opus"&&o.format!=L"webm",sound,video};
 for(int i=1;i<=8;i++)EnableWindow(GetDlgItem(h,20+i),enabled[i]);
 if(msg==WM_COMMAND&&LOWORD(w)==IDOK){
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
   for(size_t i=0;i<j->paths.size()&&!j->cancel;i++){
    auto tick=[=](int p){PostMessage(h,Update,i,std::clamp(p,0,100));};tick(0);S err;
    try{err=convert(j->paths[i],j->o,j->cancel,tick);}catch(...){err=L"无法处理此文件";}
    if(!err.empty()&&!j->cancel && ++j->failed<=4)j->errors+=L"\n\n"+fs::path(j->paths[i]).filename().wstring()+L"："+err.substr(0,400);
   }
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
  std::vector<wchar_t> buf(65536);OPENFILENAME of{sizeof(of)};of.lpstrFilter=L"图片、视频或音频\0*.jpg;*.jpeg;*.png;*.webp;*.bmp;*.tif;*.tiff;*.mp4;*.mkv;*.mov;*.avi;*.webm;*.flv;*.wmv;*.ts;*.m4v;*.mp3;*.wav;*.flac;*.opus;*.aac;*.ogg;*.m4a;*.ape;*.wma\0";
  of.lpstrFile=buf.data();of.nMaxFile=(DWORD)buf.size();of.Flags=OFN_EXPLORER|OFN_ALLOWMULTISELECT|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
  if(!GetOpenFileName(&of))return 0;S base=buf.data();auto p=buf.data()+base.size()+1;
  if(!*p)j.paths.push_back(base);else while(*p){j.paths.push_back((fs::path(base)/p).wstring());p+=wcslen(p)+1;}
 }else if(n>=4){target=args[1];j.o.quality=_wtoi(args[2]);for(int i=3;i<n;i++)j.paths.emplace_back(args[i]);}
 else for(int i=1;i<n;i++)j.paths.emplace_back(args[i]);
 LocalFree(args);
 int type=0;for(auto& path:j.paths){S e=fs::path(path).extension().wstring();int k=e.empty()?0:kind(e.substr(1));
  if(!k)return error(L"不支持的文件："+path);
  if(type&&type!=k){if(type==1||k==1)return error(L"请将图片与音视频分开选择。");type=3;}else type=k;
 }
 if(type==1)j.targets=images;else{if(type==2)j.targets=videos;j.targets.insert(j.targets.end(),audio.begin(),audio.end());}
 if(target==L"advanced"){
  INT_PTR result=DialogBoxParam(inst,MAKEINTRESOURCE(101),nullptr,advanced,(LPARAM)&j);if(result!=1)return result<0?error(L"无法打开高级转换"):0;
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
 if(j.failed)return error(to_wstring(j.failed)+L" 个文件转换失败"+j.errors);return j.cancel?2:0;
}

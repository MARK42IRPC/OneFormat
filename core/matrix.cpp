#include "api.h"
#include <filesystem>
#include <iostream>
#include <fstream>
namespace fs=std::filesystem;
int wmain(int argc,wchar_t** argv){
 if(argc!=4)return 2;
 SetConsoleOutputCP(CP_UTF8);
 int failed=0,count=0;
 auto test=[&](const S& input,S fmt,int width=0,S codec=L"",bool mute=false){
  Options o;o.format=fmt;o.width=width;o.codec=codec;o.mute=mute;
  if(!codec.empty()){o.fps=24;o.channels=2;}
  std::atomic_bool cancel=false; S out;
  auto err=convert(input,o,cancel,{},&out);count++;
  if(!err.empty()||out.empty()||!fs::file_size(out)){
   failed++;std::wcerr<<L"FAIL "<<fs::path(input).filename().wstring()<<L" -> "<<fmt<<L" "<<err<<std::endl;
   std::wofstream log(L"core-error.txt",std::ios::app);for(auto c:err)log<<wchar_t(c>127?' ':c);log<<L'\n';
  }else std::wcout<<L"PASS "<<fmt<<L" "<<fs::file_size(out)<<std::endl;
  return out;
 };
 for(auto f:{L"jpg",L"png",L"bmp",L"webp"}){auto out=test(argv[1],f,128);if(!out.empty())test(out,L"png");}
 for(auto f:{L"wav",L"mp3",L"flac",L"m4a",L"opus"}){auto out=test(argv[2],f);if(!out.empty())test(out,L"wav");}
 for(auto f:{L"mp4",L"mkv",L"mov",L"webm"}){auto out=test(argv[3],f);if(!out.empty())test(out,L"mp3");}
 auto hevc=test(argv[3],L"mp4",160,L"hevc");if(!hevc.empty())test(hevc,L"mp4",320,L"h264",true);
 std::cout<<"RUN "<<count<<" FAILED "<<failed<<std::endl;return failed?1:0;
}

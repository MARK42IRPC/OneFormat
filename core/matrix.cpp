#include "api.h"
#include "formats.h"
#include <filesystem>
#include <iostream>
#include <fstream>
namespace fs=std::filesystem;
int wmain(int argc,wchar_t** argv){
 if(argc!=4)return 2;
 SetConsoleOutputCP(CP_UTF8);
 int failed=0,count=0;
 std::ofstream manifest("outputs.tsv");
 auto test=[&](const S& input,S fmt,int width=0,S codec=L"",bool mute=false){
  std::cout<<"TEST ";for(auto c:fmt)std::cout<<char(c);std::cout<<std::endl;
  Options o;o.format=fmt;o.width=width;if(fmt==L"ogg")o.quality=100;o.codec=codec;o.mute=mute;
  if(input==argv[3]&&formats::picture(fmt)){o.start=0.1;o.duration=0.5;o.fps=10;}
  if(!codec.empty()){o.fps=24;o.channels=2;}
  std::atomic_bool cancel=false; S out;
  auto err=convert(input,o,cancel,{},&out);count++;
  if(!err.empty()||out.empty()||!fs::file_size(out)){
   failed++;std::cout<<"FAILED ";for(auto c:err)std::cout<<char(c>127?' ':c);std::cout<<std::endl;std::wcerr<<L"FAIL "<<fs::path(input).filename().wstring()<<L" -> "<<fmt<<L" "<<err<<std::endl;
   std::wofstream log(L"core-error.txt",std::ios::app);for(auto c:err)log<<wchar_t(c>127?' ':c);log<<L'\n';
  }else std::wcout<<L"PASS "<<fmt<<L" "<<fs::file_size(out)<<std::endl;
  if(!out.empty()){
   auto name=fs::path(out).filename().u8string();
   for(auto c:fmt)manifest<<char(c);
   manifest<<"\t"<<reinterpret_cast<const char*>(name.c_str())<<"\n";
  }
  return out;
 };
 for(auto list:{formats::images,formats::moreImages})for(auto f:list){auto out=test(argv[1],f,128);if(!out.empty())test(out,L"png");}
 for(auto list:{formats::audio,formats::moreAudio})for(auto f:list){auto out=test(argv[2],f);if(!out.empty())test(out,L"wav");}
 for(auto list:{formats::videos,formats::moreVideos})for(auto f:list){auto out=test(argv[3],f);if(!out.empty()){test(out,L"mp3");test(out,L"png");}}
 for(auto f:formats::frames){auto out=test(argv[3],f,160);if(!out.empty()&&formats::animated(f))test(out,L"mp4");}
 {std::ofstream svg("vector.svg");svg<<R"(<svg xmlns="http://www.w3.org/2000/svg" width="200" height="100"><circle cx="60" cy="40" r="32" fill="blue"/></svg>)";}
 test(fs::absolute("vector.svg").native(),L"png",128);
 test(fs::absolute("vector.svg").native(),L"jpg",128);
 auto hevc=test(argv[3],L"mp4",160,L"hevc");if(!hevc.empty())test(hevc,L"mp4",320,L"h264",true);
 std::cout<<"RUN "<<count<<" FAILED "<<failed<<std::endl;return failed?1:0;
}

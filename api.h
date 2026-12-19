#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <vector>
#include <functional>
#include <atomic>
using S=std::wstring;
struct Options { S format,codec; int quality=75,width=0,fps=0,bitrate=0,rate=0,channels=0; double start=0,duration=0; bool mute=false; };
S convert(const S& path,const Options& o,std::atomic_bool& cancel,std::function<void(int)> progress,S* published=nullptr);

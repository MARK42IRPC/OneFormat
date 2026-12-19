#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <atomic>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <initializer_list>
#include "media.h"
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"uuid.lib")
#pragma comment(lib,"user32.lib")

namespace {
#ifdef MODERN
constexpr GUID clsid{0x129e0e34,0x59b7,0x41a3,{0xab,0x14,0xaf,0x29,0x31,0x6e,0x02,0xc3}};
#else
constexpr GUID clsid{0x88165993,0x9d64,0x4788,{0x9c,0x8e,0xaf,0x29,0x31,0x6e,0x02,0xc3}};
#endif
HMODULE module;
std::atomic<long> objects{};
struct Lifetime { Lifetime(){++objects;} ~Lifetime(){--objects;} };
struct Medium : STGMEDIUM { Medium():STGMEDIUM{}{} ~Medium(){ReleaseStgMedium(this);} };
using namespace std;
using Popup=unique_ptr<remove_pointer_t<HMENU>,decltype(&DestroyMenu)>;
Popup popup(){return Popup(CreatePopupMenu(),DestroyMenu);}
bool attach(HMENU parent,Popup& child,const wchar_t* title){
    if(!child || !AppendMenuW(parent,MF_POPUP,reinterpret_cast<UINT_PTR>(child.get()),title)) return false;
    child.release(); return true;
}
using Kind=media::Type;
constexpr auto none=media::unknown,image=media::image,video=media::video,audio=media::audio;
Kind classify(const std::wstring& file){return media::classifyPath(file.c_str());}
struct Handler final:IShellExtInit,IContextMenu,Lifetime {
    atomic<ULONG> refs{1};
    Kind type=none;
    wstring args;
    vector<wstring> verbs;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p) override {
        if(!p)return E_POINTER;
        *p=nullptr;
        if(id==IID_IUnknown || id==IID_IShellExtInit)*p=static_cast<IShellExtInit*>(this);
        else if(id==IID_IContextMenu)*p=static_cast<IContextMenu*>(this);
        else return E_NOINTERFACE;
        AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override{auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE Initialize(PCIDLIST_ABSOLUTE,IDataObject* data,HKEY) override try {
        type=none;args.clear();verbs.clear();
        if(!data)return E_INVALIDARG;
        FORMATETC fmt{CF_HDROP,nullptr,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};
        Medium medium;
        if(FAILED(data->GetData(&fmt,&medium)) || medium.tymed!=TYMED_HGLOBAL || !medium.hGlobal)return E_INVALIDARG;
        auto drop=static_cast<HDROP>(medium.hGlobal);
        UINT count=DragQueryFileW(drop,0xffffffff,nullptr,0);
        if(!count || count>4096)return E_INVALIDARG;
        Kind kind=none;
        for(UINT i=0;i<count;++i){
            UINT len=DragQueryFileW(drop,i,nullptr,0);
            if(!len || len>32766 || args.size()+len+3>32766)return E_INVALIDARG;
            wstring path(len+1,0);
            if(DragQueryFileW(drop,i,path.data(),len+1)!=len)return E_INVALIDARG;
            path.resize(len);
            if(path.find(L'"')!=path.npos)return E_INVALIDARG;
            auto k=classify(path);
            if(!k || (kind && kind!=k))return E_INVALIDARG;
            kind=k;args+=L" \""+path+L"\"";
        }
        type=kind;return S_OK;
    } catch(...){return E_OUTOFMEMORY;}
    HRESULT STDMETHODCALLTYPE QueryContextMenu(HMENU parent,UINT at,UINT first,UINT last,UINT flags) override try {
        verbs.clear();
        if(!type || first>last || (flags&(CMF_DEFAULTONLY|CMF_NOVERBS)))return S_OK;
        auto root=popup();if(!root)return E_FAIL;
        auto add=[&](HMENU menu,const wchar_t* label,const wchar_t* format,int quality){
            if(verbs.size()>last-first)return false;
            UINT id=first+static_cast<UINT>(verbs.size());
            verbs.push_back(wstring(format)+L" "+to_wstring(quality));
            return !!AppendMenuW(menu,MF_STRING,id,label);
        };
        auto choice=[&](HMENU parent,const wchar_t* label,const wchar_t* format,int quality){
            auto menu=popup();if(!menu)return false;
            const bool extracting=type==video && media::extension(wstring(L".")+format)==audio;
            if(!AppendMenuW(menu.get(),MF_STRING|MF_DISABLED|MF_GRAYED,0,extracting?L"保留源视频？":L"保留源文件？") ||
               !add(menu.get(),L"保留",format,quality) ||
               !add(menu.get(),extracting?L"不保留（源视频移入回收站）":L"不保留（移入回收站）",format,quality))return false;
            verbs.back()+=L" --recycle-source";
            SetMenuDefaultItem(menu.get(),1,TRUE);
            return attach(parent,menu,label);
        };
        auto appendFormats=[&](HMENU menu,initializer_list<const wchar_t*> list){
            for(auto f:list){
                wstring name=f;
                for(auto& c:name)if(c>=L'a' && c<=L'z')c-=32;
                if(formats::fixed(f)){
                    if(!choice(menu,name.c_str(),f,75))return false;
                }else{
                    auto sub=popup();if(!sub)return false;
                    if(!choice(sub.get(),L"感知无损",f,100) || !choice(sub.get(),L"90%  高质量",f,90) ||
                       !choice(sub.get(),L"75%  均衡",f,75) || !choice(sub.get(),L"50%  小体积",f,50) ||
                       !choice(sub.get(),L"25%  极限压缩",f,25) || !attach(menu,sub,name.c_str()))return false;
                }
            }
            return true;
        };
        auto more=[&](HMENU menu,formats::List list){
            auto sub=popup();return sub && appendFormats(sub.get(),list) && attach(menu,sub,L"更多格式");
        };
        if(type==image){
            if(!appendFormats(root.get(),formats::images)||!more(root.get(),formats::moreImages))return S_OK;
            if(!add(root.get(),L"动图转 MP4",L"mp4",75))return S_OK;
        }else{
            auto extract=popup();
            if(type==video && (!extract||!appendFormats(root.get(),formats::videos)))return S_OK;
            HMENU sound=type==video?extract.get():root.get();
            if(!appendFormats(sound,formats::audio)||!more(sound,formats::moreAudio))return S_OK;
            if(type==video){
                if(!attach(root.get(),extract,L"提取音频")||!more(root.get(),formats::moreVideos))return S_OK;
                auto frames=popup();
                if(!frames||!add(frames.get(),L"GIF 动图",L"gif",75)||!add(frames.get(),L"APNG 动图",L"apng",75)||
                   !add(frames.get(),L"首帧 PNG",L"png",75)||!attach(root.get(),frames,L"动图与截图"))return S_OK;
            }
        }
        AppendMenuW(root.get(),MF_SEPARATOR,0,nullptr);
        if(!add(root.get(),L"高级…",L"advanced",75))return S_OK;
        if(!InsertMenuW(parent,at,MF_BYPOSITION|MF_POPUP,reinterpret_cast<UINT_PTR>(root.get()),L"一键格式"))return E_FAIL;
        root.release();return MAKE_HRESULT(SEVERITY_SUCCESS,0,static_cast<WORD>(verbs.size()));
    }catch(...){return E_OUTOFMEMORY;}
    HRESULT STDMETHODCALLTYPE GetCommandString(UINT_PTR,UINT,UINT*,LPSTR,UINT) override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE InvokeCommand(CMINVOKECOMMANDINFO* info) override try {
        if(!info || info->cbSize<sizeof(*info) || !IS_INTRESOURCE(info->lpVerb))return E_INVALIDARG;
        auto index=LOWORD(info->lpVerb);
        if(index>=verbs.size() || !type)return E_INVALIDARG;
        wstring path(32768,0);
        DWORD n=GetModuleFileNameW(module,path.data(),static_cast<DWORD>(path.size()));
        if(!n || n>=path.size())return E_FAIL;
        path.resize(n);path.resize(path.find_last_of(L'\\')+1);
        if(path.empty())return E_FAIL;
        auto exe=path+L"OneFormat.exe";
        auto line=L"\""+exe+L"\" "+verbs[index]+args;
        if(line.size()>32766)return HRESULT_FROM_WIN32(ERROR_FILENAME_EXCED_RANGE);
        STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
        if(!CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,FALSE,0,nullptr,path.c_str(),&si,&pi))return HRESULT_FROM_WIN32(GetLastError());
        CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return S_OK;
    }catch(...){return E_OUTOFMEMORY;}
};
#ifdef MODERN
#include "modern.inl"
using Command=Modern;
#else
using Command=Handler;
#endif
struct Factory final:IClassFactory,Lifetime {
    atomic<ULONG> refs{1};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p) override {
        if(!p)return E_POINTER;
        *p=nullptr;if(id!=IID_IUnknown && id!=IID_IClassFactory)return E_NOINTERFACE;
        *p=static_cast<IClassFactory*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override{auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer,REFIID id,void** p) override try {
        if(!p)return E_POINTER;
        *p=nullptr;if(outer)return CLASS_E_NOAGGREGATION;
        auto h=new Command;auto hr=h->QueryInterface(id,p);h->Release();return hr;
    }catch(...){return E_OUTOFMEMORY;}
    HRESULT STDMETHODCALLTYPE LockServer(BOOL lock) override{objects+=lock?1:-1;return S_OK;}
};
}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH)module=instance;return TRUE;}
#pragma comment(linker,"/EXPORT:DllCanUnloadNow,PRIVATE")
#pragma comment(linker,"/EXPORT:DllGetClassObject,PRIVATE")
STDAPI DllCanUnloadNow(){return objects.load()?S_FALSE:S_OK;}
STDAPI DllGetClassObject(REFCLSID cls,REFIID id,void** p) try {
    if(!p)return E_POINTER;
    *p=nullptr;if(cls!=clsid)return CLASS_E_CLASSNOTAVAILABLE;
    auto f=new Factory;auto hr=f->QueryInterface(id,p);f->Release();return hr;
}catch(...){return E_OUTOFMEMORY;}

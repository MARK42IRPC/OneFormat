#pragma once
#include "api.h"
#include <shlobj.h>
#include <wrl/client.h>
#include <filesystem>
#pragma comment(lib,"uuid.lib")

namespace recycle {
using Microsoft::WRL::ComPtr;
struct File {
    HANDLE h=INVALID_HANDLE_VALUE;
    File()=default;
    File(const File&)=delete;
    ~File(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
    bool open(const wchar_t* name,DWORD sharing){
        h=CreateFileW(name,GENERIC_READ,sharing,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        return h!=INVALID_HANDLE_VALUE&&GetFileType(h)==FILE_TYPE_DISK;
    }
};
// Deny write access during conversion. A pathname replacement must not be recycled.
struct Source {
    File file;
    S path;
    BY_HANDLE_FILE_INFORMATION info{};
    bool ready=false;
    void capture(const S& input){
        auto p=std::filesystem::absolute(input);
        if(GetDriveTypeW(p.root_path().c_str())!=DRIVE_FIXED)return;
        path=p.native();
        if(!file.open(path.c_str(),FILE_SHARE_READ|FILE_SHARE_DELETE)||!GetFileInformationByHandle(file.h,&info))return;
        if(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_READONLY))return;
        if(info.nNumberOfLinks!=1||(!info.nFileIndexHigh&&!info.nFileIndexLow))return;
        ready=true;
    }
    bool same()const{
        File now;BY_HANDLE_FILE_INFORMATION i{};
        return ready&&now.open(path.c_str(),FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE)&&GetFileInformationByHandle(now.h,&i)&&
          i.dwVolumeSerialNumber==info.dwVolumeSerialNumber&&i.nFileIndexHigh==info.nFileIndexHigh&&i.nFileIndexLow==info.nFileIndexLow&&
          i.nNumberOfLinks==1&&i.nFileSizeLow==info.nFileSizeLow&&i.nFileSizeHigh==info.nFileSizeHigh&&CompareFileTime(&i.ftLastWriteTime,&info.ftLastWriteTime)==0;
    }
};
// Reject permanent-delete callbacks, including a second attempt after recycle fails.
class Sink final:public IFileOperationProgressSink {
    LONG refs=1;
    const Source& src; const std::atomic_bool& stop;
public:
    bool recycled=false,started=false;
    Sink(const Source& s,const std::atomic_bool& c):src(s),stop(c){}
    STDMETHODIMP QueryInterface(REFIID iid,void** out)override{
        if(!out)return E_POINTER;*out=nullptr;
        if(iid!=IID_IUnknown&&iid!=IID_IFileOperationProgressSink)return E_NOINTERFACE;
        *out=static_cast<IFileOperationProgressSink*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release()override{auto n=InterlockedDecrement(&refs);if(!n)delete this;return n;}
    STDMETHODIMP PreDeleteItem(DWORD flags,IShellItem* item)override{
        if(started||stop||!(flags&TSF_DELETE_RECYCLE_IF_POSSIBLE)||!item||!src.same())return E_ABORT;
        PWSTR name=nullptr;if(FAILED(item->GetDisplayName(SIGDN_FILESYSPATH,&name)))return E_ABORT;
        bool matches=name&&!_wcsicmp(name,src.path.c_str());CoTaskMemFree(name);
        if(!matches)return E_ABORT;
        started=true;return S_OK;
    }
    STDMETHODIMP PostDeleteItem(DWORD,IShellItem*,HRESULT hr,IShellItem* result)override{
        recycled=started&&SUCCEEDED(hr)&&result!=nullptr;return S_OK;
    }
    STDMETHODIMP StartOperations()override{return S_OK;}
    STDMETHODIMP FinishOperations(HRESULT)override{return S_OK;}
    STDMETHODIMP PreRenameItem(DWORD,IShellItem*,LPCWSTR)override{return E_ABORT;}
    STDMETHODIMP PostRenameItem(DWORD,IShellItem*,LPCWSTR,HRESULT,IShellItem*)override{return S_OK;}
    STDMETHODIMP PreMoveItem(DWORD,IShellItem*,IShellItem*,LPCWSTR)override{return E_ABORT;}
    STDMETHODIMP PostMoveItem(DWORD,IShellItem*,IShellItem*,LPCWSTR,HRESULT,IShellItem*)override{return S_OK;}
    STDMETHODIMP PreCopyItem(DWORD,IShellItem*,IShellItem*,LPCWSTR)override{return E_ABORT;}
    STDMETHODIMP PostCopyItem(DWORD,IShellItem*,IShellItem*,LPCWSTR,HRESULT,IShellItem*)override{return S_OK;}
    STDMETHODIMP PreNewItem(DWORD,IShellItem*,LPCWSTR)override{return E_ABORT;}
    STDMETHODIMP PostNewItem(DWORD,IShellItem*,LPCWSTR,LPCWSTR,DWORD,HRESULT,IShellItem*)override{return S_OK;}
    STDMETHODIMP UpdateProgress(UINT,UINT)override{return S_OK;}
    STDMETHODIMP ResetTimer()override{return S_OK;}
    STDMETHODIMP PauseTimer()override{return S_OK;}
    STDMETHODIMP ResumeTimer()override{return S_OK;}
};
inline bool send(const Source& src,const std::atomic_bool& stop){
    if(stop||!src.same())return false;
    ComPtr<IFileOperation> op;ComPtr<IShellItem> item;ComPtr<Sink> sink;sink.Attach(new Sink(src,stop));
    if(FAILED(CoCreateInstance(CLSID_FileOperation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&op)))||
       FAILED(SHCreateItemFromParsingName(src.path.c_str(),nullptr,IID_PPV_ARGS(&item)))||
       FAILED(op->SetOperationFlags(FOFX_RECYCLEONDELETE|FOF_ALLOWUNDO|FOF_WANTNUKEWARNING|FOF_NOERRORUI|FOF_SILENT|FOF_NOCONFIRMATION|FOFX_EARLYFAILURE))||
       FAILED(op->DeleteItem(item.Get(),sink.Get()))||stop||FAILED(op->PerformOperations()))return false;
    BOOL aborted=TRUE;return SUCCEEDED(op->GetAnyOperationsAborted(&aborted))&&!aborted&&sink->recycled;
}
}

// Included in shell.cpp for the Windows 11 COM server.
struct Modern final:IExplorerCommand,Lifetime {
    atomic<ULONG> refs{1};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {
        if(!out)return E_POINTER;
        *out=nullptr;
        if(id!=IID_IUnknown && id!=IID_IExplorerCommand)return E_NOINTERFACE;
        *out=static_cast<IExplorerCommand*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override{auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE GetTitle(IShellItemArray*,LPWSTR* text) override{return SHStrDupW(L"一键格式",text);}
    HRESULT STDMETHODCALLTYPE GetIcon(IShellItemArray*,LPWSTR* text) override{*text=nullptr;return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE GetToolTip(IShellItemArray*,LPWSTR* text) override{return SHStrDupW(L"选择输出格式和质量",text);}
    HRESULT STDMETHODCALLTYPE GetCanonicalName(GUID* id) override{*id=clsid;return S_OK;}
    HRESULT STDMETHODCALLTYPE GetFlags(EXPCMDFLAGS* flags) override{*flags=ECF_DEFAULT;return S_OK;}
    HRESULT STDMETHODCALLTYPE EnumSubCommands(IEnumExplorerCommand** commands) override{*commands=nullptr;return E_NOTIMPL;}
    static HRESULT selection(IShellItemArray* items,wstring& args) {
        DWORD n=0;if(!items||FAILED(items->GetCount(&n))||!n||n>4096)return E_INVALIDARG;
        Kind kind=none;
        for(DWORD i=0;i<n;++i){
            IShellItem* item=nullptr;if(FAILED(items->GetItemAt(i,&item)))return E_INVALIDARG;
            LPWSTR raw=nullptr;auto hr=item->GetDisplayName(SIGDN_FILESYSPATH,&raw);item->Release();
            if(FAILED(hr)||!raw)return E_INVALIDARG;
            unique_ptr<wchar_t,decltype(&CoTaskMemFree)> path(raw,CoTaskMemFree);
            auto k=classify(raw);if(!k||(kind&&kind!=k)||wcschr(raw,L'"'))return E_INVALIDARG;
            kind=k;args+=L" \"";args+=raw;args+=L"\"";if(args.size()>32500)return E_INVALIDARG;
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetState(IShellItemArray* items,BOOL slow,EXPCMDSTATE* state) override try {
        *state=ECS_HIDDEN;DWORD n=0;
        if(!slow&&items&&SUCCEEDED(items->GetCount(&n))&&n>32)return E_PENDING;
        wstring args;if(SUCCEEDED(selection(items,args)))*state=ECS_ENABLED;return S_OK;
    }catch(...){return E_OUTOFMEMORY;}
    HRESULT STDMETHODCALLTYPE Invoke(IShellItemArray* items,IBindCtx*) override try {
        wstring args;auto hr=selection(items,args);if(FAILED(hr))return hr;
        wchar_t buf[32768];auto n=GetModuleFileNameW(module,buf,32768);if(!n||n>=32768)return E_FAIL;
        wstring dir(buf);dir.resize(dir.find_last_of(L'\\')+1);if(dir.empty())return E_FAIL;
        auto exe=dir+L"OneFormatMenu.exe";auto line=L"\""+exe+L"\""+args;
        STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
        if(!CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi))return HRESULT_FROM_WIN32(GetLastError());
        CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return S_OK;
    }catch(...){return E_OUTOFMEMORY;}
};

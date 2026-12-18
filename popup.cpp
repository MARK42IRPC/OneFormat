// Reuse exactly the same menu builder and command dispatch as classic Explorer.
#include "shell.cpp"
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int) try {
    module=instance;SetProcessDPIAware();int count=0;
    auto argv=CommandLineToArgvW(GetCommandLineW(),&count);if(!argv||count<2)return 1;
    Handler handler;
    for(int i=1;i<count;++i){
        auto k=classify(argv[i]);if(!k||(handler.type&&handler.type!=k)||wcschr(argv[i],L'"'))return 1;
        handler.type=k;handler.args+=L" \"";handler.args+=argv[i];handler.args+=L"\"";
    }
    LocalFree(argv);auto menu=popup();
    if(!menu||FAILED(handler.QueryContextMenu(menu.get(),0,1,1024,CMF_NORMAL)))return 1;
    auto sub=GetSubMenu(menu.get(),0);if(!sub)return 1;
    auto owner=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"一键格式",WS_POPUP,0,0,0,0,nullptr,nullptr,instance,nullptr);
    if(!owner)return 1;
    POINT pt{};GetCursorPos(&pt);SetForegroundWindow(owner);
    auto cmd=TrackPopupMenuEx(sub,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,owner,nullptr);
    DestroyWindow(owner);if(!cmd)return 0;
    CMINVOKECOMMANDINFO info{sizeof(info)};info.lpVerb=MAKEINTRESOURCEA(cmd-1);
    if(SUCCEEDED(handler.InvokeCommand(&info)))return 0;
    MessageBoxW(nullptr,L"无法启动转换程序，请检查安装目录或减少选择的文件数。",L"一键格式",MB_ICONERROR);return 1;
}catch(...){return 1;}

#include <windows.h>
#include <shlobj.h>
#include <cassert>
#include <cstdio>
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"uuid.lib")
int wmain(int n,wchar_t** argv){
 assert(n>1&&SUCCEEDED(OleInitialize(nullptr)));
 auto lib=LoadLibraryW(L"OneFormatModern.dll");assert(lib);
 auto fn=(decltype(&DllGetClassObject))GetProcAddress(lib,"DllGetClassObject");assert(fn);
 CLSID id{};CLSIDFromString(L"{129e0e34-59b7-41a3-ab14-af29316e02c3}",&id);
 IClassFactory* factory{};assert(SUCCEEDED(fn(id,IID_PPV_ARGS(&factory))));
 IExplorerCommand* cmd{};assert(SUCCEEDED(factory->CreateInstance(nullptr,IID_PPV_ARGS(&cmd))));
 LPWSTR title{};assert(SUCCEEDED(cmd->GetTitle(nullptr,&title))&&!wcscmp(title,L"一键格式"));CoTaskMemFree(title);
 for(int i=1;i<n;i++){
  IShellItem* item{};assert(SUCCEEDED(SHCreateItemFromParsingName(argv[i],nullptr,IID_PPV_ARGS(&item))));
  IShellItemArray* arr{};assert(SUCCEEDED(SHCreateShellItemArrayFromShellItem(item,IID_PPV_ARGS(&arr))));
  EXPCMDSTATE state{};assert(SUCCEEDED(cmd->GetState(arr,TRUE,&state)));assert(state==(i==n-1?ECS_HIDDEN:ECS_ENABLED));
  arr->Release();item->Release();
 }
 cmd->Release();factory->Release();FreeLibrary(lib);OleUninitialize();puts("Modern title + file filtering OK");
}

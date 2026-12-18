#include <windows.h>
#include <shlobj.h>
#include <cstdio>
#include <cassert>
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"uuid.lib")
#pragma comment(lib,"user32.lib")
int wmain(int argc,wchar_t** argv){
 assert(argc>1); assert(SUCCEEDED(OleInitialize(nullptr)));
 HMODULE mod=LoadLibraryW(L"OneFormatShell.dll"); assert(mod);
 auto factory=(decltype(&DllGetClassObject))GetProcAddress(mod,"DllGetClassObject"); assert(factory);
 CLSID id{}; CLSIDFromString(L"{88165993-9D64-4788-9C8E-AF29316E02C3}",&id);
 IClassFactory* f{};assert(SUCCEEDED(factory(id,IID_PPV_ARGS(&f))));
 for(int i=1;i<argc;i++){
  IShellItem* item{};assert(SUCCEEDED(SHCreateItemFromParsingName(argv[i],nullptr,IID_PPV_ARGS(&item))));
  IDataObject* data{};assert(SUCCEEDED(item->BindToHandler(nullptr,BHID_DataObject,IID_PPV_ARGS(&data))));
  IShellExtInit* init{};assert(SUCCEEDED(f->CreateInstance(nullptr,IID_PPV_ARGS(&init))));assert(SUCCEEDED(init->Initialize(nullptr,data,nullptr)));
  IContextMenu* menu{};assert(SUCCEEDED(init->QueryInterface(IID_PPV_ARGS(&menu))));auto root=CreatePopupMenu();auto hr=menu->QueryContextMenu(root,0,1,1000,CMF_NORMAL);
  assert(SUCCEEDED(hr)&&hr>0);auto sub=GetSubMenu(root,0);assert(sub);printf("commands=%u entries=%d\n",HRESULT_CODE(hr),GetMenuItemCount(sub));
  DestroyMenu(root); menu->Release();init->Release();data->Release();item->Release();
 }
 f->Release();FreeLibrary(mod);OleUninitialize();
}

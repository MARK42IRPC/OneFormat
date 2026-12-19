#include "shell.cpp"
#include <cassert>
#include <iostream>
void check(HMENU parent,int at,const Handler& h,const wchar_t* base,bool videoSource=false){
 auto leaf=GetSubMenu(parent,at);assert(leaf&&GetMenuItemCount(leaf)==3);
 assert(GetMenuDefaultItem(leaf,TRUE,0)==1);
 wchar_t label[128]{};GetMenuStringW(leaf,0,label,128,MF_BYPOSITION);
 assert(wstring(label)==(videoSource?L"保留源视频？":L"保留源文件？"));
 assert(h.verbs.at(GetMenuItemID(leaf,1)-1)==base);
 assert(h.verbs.at(GetMenuItemID(leaf,2)-1)==wstring(base)+L" --recycle-source");
}
int main(){
 for(auto kind:{image,video,audio}){
  Handler h;h.type=kind;auto root=popup();
  auto hr=h.QueryContextMenu(root.get(),0,1,1024,CMF_NORMAL);
  assert(SUCCEEDED(hr)&&HRESULT_CODE(hr)==h.verbs.size());
  auto menu=GetSubMenu(root.get(),0);assert(menu);
  if(kind==image){check(menu,1,h,L"png 75");check(GetSubMenu(menu,0),2,h,L"jpg 75");}
  if(kind==video){check(GetSubMenu(menu,0),0,h,L"mp4 100");check(GetSubMenu(menu,4),2,h,L"wav 75",true);check(GetSubMenu(GetSubMenu(menu,4),0),4,h,L"mp3 25",true);}
  if(kind==audio){check(menu,3,h,L"flac 75");check(GetSubMenu(menu,1),1,h,L"m4a 90");}
  assert(h.verbs.back()==L"advanced 75");
  std::cout<<h.verbs.size()<<" commands OK\n";
 }
}

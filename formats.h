#pragma once
#include <string_view>
#include <initializer_list>
namespace formats {
using List=std::initializer_list<const wchar_t*>;
inline const List images={L"jpg",L"png",L"webp",L"bmp"};
inline const List moreImages={L"gif",L"avif",L"ico",L"tiff",L"heic",L"apng",L"tga",L"dds",L"jxl",L"jfif",L"heif"};
inline const List videos={L"mp4",L"mkv",L"mov",L"webm"};
inline const List moreVideos={L"avi",L"flv",L"wmv",L"mpg",L"m4v",L"ts",L"m2ts",L"3gp",L"vob",L"mpeg",L"mts"};
inline const List audio={L"mp3",L"m4a",L"wav",L"flac",L"opus"};
inline const List moreAudio={L"aac",L"ogg",L"wma",L"aiff",L"alac",L"amr",L"ac3",L"m4b",L"ape",L"aif"};
inline const List frames={L"gif",L"apng",L"png",L"jpg",L"webp"};
inline bool in(std::wstring_view f,List list){for(auto v:list)if(f==v)return true;return false;}
inline bool picture(std::wstring_view f){return in(f,images)||in(f,moreImages);}
inline bool movie(std::wstring_view f){return in(f,videos)||in(f,moreVideos);}
inline bool sound(std::wstring_view f){return in(f,audio)||in(f,moreAudio);}
inline bool fixed(std::wstring_view f){
    return in(f,{L"png",L"bmp",L"tiff",L"ico",L"dds",L"tga",L"apng",L"gif",L"wav",L"flac",L"alac",L"aiff",L"aif",L"ape",L"amr"});
}
inline bool animated(std::wstring_view f){return f==L"gif"||f==L"apng";}
inline bool canChooseCodec(std::wstring_view f){return in(f,{L"mp4",L"mkv",L"mov",L"m4v",L"ts",L"mts",L"m2ts"});}
}

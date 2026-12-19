#pragma once
#include <windows.h>
#include <string_view>
#include <cstring>
#include <algorithm>
#include "formats.h"

namespace media {
enum Type { unknown, image, video, audio };
struct Hint { Type type=unknown; const wchar_t* demux=nullptr; bool heic=false; };
// No decoder or subprocess in Explorer. Inspect only a small prefix on local disks.
inline Hint sniff(const unsigned char* p,size_t n){
    auto has=[&](size_t off,const char* s){auto len=std::strlen(s);return off<=n&&len<=n-off&&!std::memcmp(p+off,s,len);};
    if(n<4)return {};
    if(has(0,"GIF87a")||has(0,"GIF89a"))return {image,L"gif"};
    if(has(0,"DDS "))return {image,L"dds_pipe"};
    if(has(0,"#!AMR"))return {audio,L"amr"};
    if(has(0,"FORM")&&(has(8,"AIFF")||has(8,"AIFC")))return {audio,L"aiff"};
    if(has(0,"\x89PNG\r\n\x1a\n")){
        for(size_t i=8;i+12<=n;){
            if(has(i+4,"acTL"))return {image,L"apng"};
            if(has(i+4,"IDAT"))break;
            size_t len=(size_t(p[i])<<24)|(size_t(p[i+1])<<16)|(size_t(p[i+2])<<8)|p[i+3];
            if(len>n-i-12)break;
            i+=12+len;
        }
        return {image,L"png_pipe"};
    }
    if(has(0,"\xff\xd8\xff"))return {image,L"jpeg_pipe"};
    if(has(0,"BM")&&n>=26&&p[6]==0&&p[7]==0&&p[8]==0&&p[9]==0)return {image,L"bmp_pipe"};
    if((has(0,"II*")&&p[3]==0)||(p[0]=='M'&&p[1]=='M'&&p[2]==0&&p[3]==42))return {image,L"tiff_pipe"};
    if(has(0,"RIFF")||has(0,"RF64")){
        if(has(8,"WEBP"))return {image,L"webp_pipe"};
        if(has(8,"WAVE"))return {audio,L"wav"};
        if(has(8,"AVI "))return {video,L"avi"};
    }
    if(has(4,"ftyp")&&n>=16){
        size_t len=(size_t(p[0])<<24)|(size_t(p[1])<<16)|(size_t(p[2])<<8)|p[3];
        if(len<16)return {};
        for(size_t i=8;i+4<=std::min(n,len);i+=4){
            if(i==12)continue; // minor version is not a compatible brand
            if(has(i,"avif")||has(i,"avis"))return {image,L"mov"};
            if(has(i,"heic")||has(i,"heix")||has(i,"hevc")||has(i,"hevx"))return {image,L"mov",true};
        }
        if(has(8,"mif1"))return {image,L"mov",true};
        if(has(8,"M4A ")||has(8,"M4B "))return {audio,L"mov"};
        return {video,L"mov"};
    }
    if(has(0,"fLaC"))return {audio,L"flac"};
    if(has(0,"MAC "))return {audio,L"ape"};
    if(has(0,"OggS"))return {audio,L"ogg"};
    if(has(0,"ID3"))return {audio};
    if(n>=7&&p[0]==255&&(p[1]&0xf6)==0xf0&&((p[2]>>2)&15)<13)return {audio,L"aac"};
    if(p[0]==255&&(p[1]&0xe6)==0xe2&&(p[1]&0x18)!=8&&(p[2]&0xf0)!=0xf0&&(p[2]&12)!=12)return {audio,L"mp3"};
    if(n>376&&p[0]==0x47&&p[188]==0x47&&p[376]==0x47)return {video,L"mpegts"};
    if(has(0,"FLV"))return {video,L"flv"};
    if(has(0,"\x1a\x45\xdf\xa3"))return {video,L"matroska"};
    return {};
}
inline Hint inspect(const wchar_t* path){
    if(!path||!path[0]||path[1]!=L':'||path[2]!=L'\\')return {};
    wchar_t root[]={path[0],L':',L'\\',0};
    auto drive=GetDriveTypeW(root);if(drive!=DRIVE_FIXED&&drive!=DRIVE_REMOVABLE)return {};
    auto attrs=GetFileAttributesW(path);
    if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS)))return {};
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(f==INVALID_HANDLE_VALUE)return {};
    unsigned char bytes[512];DWORD n=0;
    bool ok=GetFileType(f)==FILE_TYPE_DISK&&ReadFile(f,bytes,sizeof bytes,&n,nullptr);CloseHandle(f);
    return ok?sniff(bytes,n):Hint{};
}
inline Type extension(std::wstring_view file){
    auto dot=file.find_last_of(L'.');if(dot==file.npos||file.size()-dot>6)return unknown;
    auto ext=std::wstring(file.substr(dot+1));for(auto& c:ext)if(c>=L'A'&&c<=L'Z')c+=32;
    for(auto s:{L"jpg",L"jpeg",L"png",L"webp",L"bmp",L"tif",L"tiff",L"avif",L"heif",L"heic",L"gif",L"ico",L"jfif",L"jpe",L"svg",L"apng",L"tga",L"dds",L"jxl"})if(ext==s)return image;
    for(auto s:{L"mp4",L"mkv",L"mov",L"webm",L"avi",L"flv",L"wmv",L"ts",L"m4v",L"mpeg",L"mpg",L"mts",L"m2ts",L"3gp",L"3g2",L"vob",L"m2v",L"h264",L"h265",L"hevc",L"avc",L"mpe",L"m2t",L"asf"})if(ext==s)return video;
    for(auto s:{L"mp3",L"m4a",L"wav",L"flac",L"opus",L"ogg",L"aac",L"wma",L"ape",L"alac",L"aiff",L"aif",L"aifc",L"amr",L"ac3",L"m4b",L"oga",L"mp2",L"mka",L"awb"})if(ext==s)return audio;
    return unknown;
}
inline Type classifyPath(const wchar_t* path){
    auto hint=inspect(path);
    if(hint.type==video && hint.demux && std::wstring_view(hint.demux)==L"matroska" && extension(path)==audio)return audio;
    return hint.type==unknown?extension(path):hint.type;
}
}

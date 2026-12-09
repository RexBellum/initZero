#include "initzero/windows_file_identity.hpp"
#include <windows.h>
#include <algorithm>
namespace initzero {
bool query_file_identity(const std::wstring& path,FileIdentity& result,std::string& error){
    if(path.size()<4||path[1]!=L':'||path[2]!=L'\\'||GetDriveTypeW(path.substr(0,3).c_str())!=DRIVE_FIXED){error="Not a fixed-drive absolute path";return false;}
    HANDLE h=CreateFileW(path.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE){error="Cannot open executable identity";return false;}
    struct Guard{HANDLE h;~Guard(){CloseHandle(h);}} guard{h};
    FILE_ATTRIBUTE_TAG_INFO attrs{};FILE_ID_INFO id{};FILE_STANDARD_INFO size{};FILE_BASIC_INFO basic{};
    if(!GetFileInformationByHandleEx(h,FileAttributeTagInfo,&attrs,sizeof(attrs))||
       (attrs.FileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))||
       !GetFileInformationByHandleEx(h,FileIdInfo,&id,sizeof(id))||
       !GetFileInformationByHandleEx(h,FileStandardInfo,&size,sizeof(size))||
       !GetFileInformationByHandleEx(h,FileBasicInfo,&basic,sizeof(basic))){
        error="File identity unavailable";return false;
    }
    FileIdentity next;next.volume=id.VolumeSerialNumber;
    std::copy_n(id.FileId.Identifier,16,next.file_id.begin());
    next.size=static_cast<std::uint64_t>(size.EndOfFile.QuadPart);
    next.last_write=static_cast<std::uint64_t>(basic.LastWriteTime.QuadPart);
    result=next;error.clear();return true;
}
}

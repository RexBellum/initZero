#include "initzero/windows_file_identity.hpp"
#include <windows.h>
#include <filesystem>
int main(){
    initzero::FileIdentity a,b;std::string error;
    wchar_t path[32768]{};auto n=GetModuleFileNameW(nullptr,path,32768);
    if(!n||n>=32768)return 1;
    if(!initzero::query_file_identity(path,a,error)||!initzero::query_file_identity(path,b,error)||a!=b)return 2;
    if(initzero::query_file_identity(L"relative.exe",b,error)||a!=b)return 3;
    if(initzero::query_file_identity(std::filesystem::path(path).parent_path().wstring(),b,error))return 4;
    return 0;
}

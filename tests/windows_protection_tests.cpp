#include "initzero/windows_protection.hpp"
#include <windows.h>
int main(){
    using namespace initzero;
    wchar_t windows[32768]{};
    auto n=GetSystemWindowsDirectoryW(windows,32768);
    if(!n||n>=32768)return 1;
    if(screen_application_protection(std::wstring(windows)+L"\\System32\\notepad.exe").classification!=ProtectionClass::protected_app)return 2;
    if(screen_application_protection(L"relative.exe").classification!=ProtectionClass::unknown)return 3;
    wchar_t self[32768]{};
    n=GetModuleFileNameW(nullptr,self,32768);
    if(!n||n>=32768)return 4;
    if(screen_application_protection(self).classification==ProtectionClass::reviewed_nonessential)return 5;
    return 0;
}

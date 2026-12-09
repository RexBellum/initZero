#include "initzero/windows_service_protection.hpp"
#include "initzero/inventory.hpp"
#include <windows.h>
#include <winsvc.h>
#include <vector>
namespace initzero {
namespace {
struct ScHandle { SC_HANDLE h{}; ~ScHandle(){if(h)CloseServiceHandle(h);} };
}
ServiceEvidence screen_service_executable(const std::wstring& path){
    FileIdentity target;std::string error;
    if(!query_file_identity(path,target,error))return ServiceEvidence::unavailable;
    ScHandle scm{OpenSCManagerW(nullptr,nullptr,SC_MANAGER_ENUMERATE_SERVICE)};
    if(!scm.h)return ServiceEvidence::unavailable;
    DWORD needed=0,count=0,resume=0;
    std::vector<BYTE> buffer(256*1024);
    bool incomplete=false;
    do{
        auto previous=resume;
        BOOL ok=EnumServicesStatusExW(scm.h,SC_ENUM_PROCESS_INFO,SERVICE_WIN32,SERVICE_STATE_ALL,buffer.data(),static_cast<DWORD>(buffer.size()),&needed,&count,&resume,nullptr);
        if(!ok&&GetLastError()!=ERROR_MORE_DATA)return ServiceEvidence::unavailable;
        auto* entries=reinterpret_cast<ENUM_SERVICE_STATUS_PROCESSW*>(buffer.data());
        for(DWORD i=0;i<count;++i){
            ScHandle service{OpenServiceW(scm.h,entries[i].lpServiceName,SERVICE_QUERY_CONFIG)};
            if(!service.h){incomplete=true;continue;}
            DWORD bytes=0;
            QueryServiceConfigW(service.h,nullptr,0,&bytes);
            if(!bytes||bytes>65536){incomplete=true;continue;}
            std::vector<BYTE> config(bytes);
            auto* q=reinterpret_cast<QUERY_SERVICE_CONFIGW*>(config.data());
            if(!QueryServiceConfigW(service.h,q,bytes,&bytes)||!q->lpBinaryPathName){incomplete=true;continue;}
            std::wstring command=q->lpBinaryPathName;
            DWORD expanded=ExpandEnvironmentStringsW(command.c_str(),nullptr,0);
            if(!expanded||expanded>32768){incomplete=true;continue;}
            std::wstring text(expanded,L'\0');
            auto actual=ExpandEnvironmentStringsW(command.c_str(),text.data(),expanded);
            if(!actual||actual>expanded){incomplete=true;continue;}
            text.resize(actual-1);
            auto candidate=executable_candidate(text);
            if(candidate.empty()){incomplete=true;continue;}
            if(CompareStringOrdinal(candidate.c_str(),-1,path.c_str(),-1,TRUE)==CSTR_EQUAL)return ServiceEvidence::matched;
            FileIdentity identity;
            if(query_file_identity(candidate,identity,error)){
                if(identity.volume==target.volume&&identity.file_id==target.file_id)return ServiceEvidence::matched;
            }else incomplete=true;
        }
        if(ok)break;
        if(!count||resume==previous)return ServiceEvidence::unavailable;
    }while(resume);
    return incomplete?ServiceEvidence::unavailable:ServiceEvidence::no_match;
}
} // namespace initzero

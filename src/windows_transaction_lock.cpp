#include "initzero/windows_transaction_lock.hpp"
#include "initzero/windows_registry_capture.hpp"
#include <windows.h>
namespace initzero {
TransactionLock::~TransactionLock(){if(handle_){ReleaseMutex(handle_);CloseHandle(handle_);}}
bool TransactionLock::acquire(std::string& error){
    if(handle_){error="Lock already held";return false;}
    std::wstring sid;if(!current_user_sid(sid,error))return false;
    auto name=L"Global\\BellumLabs.initZero.Transaction."+sid;
    HANDLE h=CreateMutexW(nullptr,FALSE,name.c_str());
    if(!h){error="Cannot open transaction lock";return false;}
    auto status=WaitForSingleObject(h,0);
    if(status==WAIT_ABANDONED){ReleaseMutex(h);CloseHandle(h);error="Interrupted lock owner; recovery review required";return false;}
    if(status!=WAIT_OBJECT_0){CloseHandle(h);error="Transaction lock unavailable or busy";return false;}
    handle_=h;error.clear();return true;
}
}

#include "initzero/windows_startup.hpp"
#include <windows.h>
#include <taskschd.h>
#include <oleauto.h>
#include <wrl/client.h>
namespace initzero {
namespace {
using Microsoft::WRL::ComPtr;
void warning(StartupInventory& out,const wchar_t* where,HRESULT hr) {
    out.warnings.push_back(std::wstring(where)+L": HRESULT "+std::to_wstring(hr));
}
void walk(ITaskFolder* folder,StartupInventory& out,unsigned depth) {
    if(depth>64) { out.warnings.push_back(L"Task folder recursion limit"); return; }
    ComPtr<IRegisteredTaskCollection> tasks;
    auto hr=folder->GetTasks(TASK_ENUM_HIDDEN,tasks.GetAddressOf());
    if(SUCCEEDED(hr)) {
        LONG count=0; hr=tasks->get_Count(&count);
        if(FAILED(hr)) warning(out,L"Task count",hr);
        else for(LONG i=1;i<=count;++i) {
            VARIANT index{}; index.vt=VT_I4; index.lVal=i;
            ComPtr<IRegisteredTask> task;
            hr=tasks->get_Item(index,task.GetAddressOf());
            if(FAILED(hr)) { warning(out,L"Task item",hr); continue; }
            ComPtr<ITaskDefinition> definition;
            ComPtr<ITriggerCollection> triggers;
            if(FAILED(hr=task->get_Definition(definition.GetAddressOf())) ||
               FAILED(hr=definition->get_Triggers(triggers.GetAddressOf()))) { warning(out,L"Task triggers",hr); continue; }
            LONG n=0;
            if(FAILED(hr=triggers->get_Count(&n))) { warning(out,L"Trigger count",hr); continue; }
            bool logon=false,boot=false,enabled_trigger=false,unknown_trigger=false;
            for(LONG j=1;j<=n;++j) {
                ComPtr<ITrigger> trigger; TASK_TRIGGER_TYPE2 type{}; VARIANT_BOOL enabled=VARIANT_FALSE;
                if(FAILED(hr=triggers->get_Item(j,trigger.GetAddressOf())) || FAILED(hr=trigger->get_Type(&type))) { warning(out,L"Trigger item",hr); unknown_trigger=true; continue; }
                if(type!=TASK_TRIGGER_LOGON && type!=TASK_TRIGGER_BOOT) continue;
                logon|=type==TASK_TRIGGER_LOGON; boot|=type==TASK_TRIGGER_BOOT;
                if(FAILED(hr=trigger->get_Enabled(&enabled))) { warning(out,L"Trigger state",hr); unknown_trigger=true; }
                else enabled_trigger|=enabled==VARIANT_TRUE;
            }
            if(!logon && !boot) continue;
            BSTR path=nullptr;
            if(FAILED(hr=task->get_Path(&path))) { warning(out,L"Task path",hr); continue; }
            StartupEntry entry{L"Task Scheduler",path?std::wstring(path,SysStringLen(path)):L"",{},logon?EntryKind::logon_task:EntryKind::boot_task};
            SysFreeString(path);
            VARIANT_BOOL enabled=VARIANT_FALSE;
            if(SUCCEEDED(task->get_Enabled(&enabled))) {
                if(enabled==VARIANT_FALSE) entry.state=EntryState::disabled;
                else if(enabled_trigger) entry.state=EntryState::enabled;
                else if(!unknown_trigger) entry.state=EntryState::disabled;
            }
            entry.state_evidence=L"Task and relevant trigger configuration";
            ComPtr<IActionCollection> actions;
            LONG action_count=0;
            if(SUCCEEDED(definition->get_Actions(actions.GetAddressOf())) && SUCCEEDED(actions->get_Count(&action_count))) {
                for(LONG k=1;k<=action_count;++k) {
                    ComPtr<IAction> action; TASK_ACTION_TYPE type{};
                    if(FAILED(actions->get_Item(k,action.GetAddressOf())) || FAILED(action->get_Type(&type)) || type!=TASK_ACTION_EXEC) continue;
                    ComPtr<IExecAction> exec;
                    if(FAILED(action.As(&exec))) continue;
                    BSTR value=nullptr;
                    if(SUCCEEDED(exec->get_Path(&value)) && value) {
                        std::wstring candidate=executable_candidate(L"\""+std::wstring(value,SysStringLen(value))+L"\"");
                        if(!candidate.empty()) entry.task_executables.push_back(std::move(candidate));
                    }
                    SysFreeString(value);
                }
                if(action_count==1 && entry.task_executables.size()==1) entry.executable=entry.task_executables.front();
            }
            out.entries.push_back(std::move(entry));
        }
    } else warning(out,L"Task enumeration",hr);
    ComPtr<ITaskFolderCollection> folders;
    hr=folder->GetFolders(0,folders.GetAddressOf());
    if(FAILED(hr)) { warning(out,L"Task folders",hr); return; }
    LONG count=0;
    if(FAILED(hr=folders->get_Count(&count))) { warning(out,L"Task folder count",hr); return; }
    for(LONG i=1;i<=count;++i) {
        VARIANT index{}; index.vt=VT_I4; index.lVal=i;
        ComPtr<ITaskFolder> child;
        hr=folders->get_Item(index,child.GetAddressOf());
        if(SUCCEEDED(hr)) walk(child.Get(),out,depth+1);
        else warning(out,L"Task folder item",hr);
    }
}
}
void scan_tasks(StartupInventory& out) {
    ComPtr<ITaskService> service;
    auto hr=CoCreateInstance(CLSID_TaskScheduler,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(service.GetAddressOf()));
    if(FAILED(hr)) { warning(out,L"Task Scheduler",hr); return; }
    VARIANT empty{};
    hr=service->Connect(empty,empty,empty,empty);
    if(FAILED(hr)) { warning(out,L"Task Scheduler connection",hr); return; }
    BSTR root=SysAllocString(L"\\");
    if(!root) { warning(out,L"Task root",E_OUTOFMEMORY); return; }
    ComPtr<ITaskFolder> folder;
    hr=service->GetFolder(root,folder.GetAddressOf()); SysFreeString(root);
    if(SUCCEEDED(hr)) walk(folder.Get(),out,0);
    else warning(out,L"Task root",hr);
}
}

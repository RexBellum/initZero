#include "initzero/windows_startup.hpp"
#include "initzero/windows_processes.hpp"
#include <windows.h>
#include <commctrl.h>
#include <memory>
#include <thread>
#include <string>
#include <atomic>
namespace {
constexpr UINT scan_done=WM_APP+1;
constexpr int refresh_id=101;
HWND list{},status{},refresh{},heading{};
HFONT font{},title_font{};
HBRUSH background{};
std::thread worker;
std::unique_ptr<initzero::StartupInventory> pending;
std::atomic_bool ready=false;
bool scanning=false;
void column(int index,int width,const wchar_t* title){
    LVCOLUMNW col{};col.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;
    col.cx=width;col.iSubItem=index;col.pszText=const_cast<wchar_t*>(title);
    ListView_InsertColumn(list,index,&col);
}
void cell(int row,int col,const std::wstring& value){
    ListView_SetItemText(list,row,col,const_cast<wchar_t*>(value.c_str()));
}
void show(const initzero::StartupInventory& inventory){
    SendMessageW(list,WM_SETREDRAW,FALSE,0);
    ListView_DeleteAllItems(list);
    int row=0;
    for(const auto& e:inventory.entries){
        LVITEMW item{};item.mask=LVIF_TEXT;item.iItem=row;item.pszText=const_cast<wchar_t*>(e.name.c_str());
        int actual=ListView_InsertItem(list,&item);
        if(actual<0) continue;
        cell(actual,1,e.source);
        cell(actual,2,e.state==initzero::EntryState::enabled?L"Enabled evidence":e.state==initzero::EntryState::disabled?L"Disabled evidence":L"Unknown");
        cell(actual,3,e.matching_pids.empty()?L"Not observed":std::to_wstring(e.matching_pids.size())+L" path match(es)");
        cell(actual,4,e.executable);
        ++row;
    }
    SendMessageW(list,WM_SETREDRAW,TRUE,0);InvalidateRect(list,nullptr,TRUE);
    auto text=std::to_wstring(inventory.entries.size())+L" entries | "+std::to_wstring(inventory.warnings.size())+L" warnings | Read-only";
    if(!inventory.warnings.empty()) text+=L" | Inventory may be incomplete";
    SetWindowTextW(status,text.c_str());
}
void start(HWND hwnd){
    if(scanning) return;
    if(worker.joinable()) worker.join();
    ready=false;pending.reset();scanning=true;EnableWindow(refresh,FALSE);
    SetWindowTextW(status,L"Scanning startup sources and current-session processes...");
    try{
        worker=std::thread([hwnd]{
            try{
                auto result=std::make_unique<initzero::StartupInventory>(initzero::scan_startup());
                initzero::correlate_current_session(*result);
                pending=std::move(result);
            }catch(...){pending.reset();}
            ready.store(true,std::memory_order_release);
            PostMessageW(hwnd,scan_done,0,0);
        });
    }catch(...){scanning=false;EnableWindow(refresh,TRUE);SetWindowTextW(status,L"Cannot start scan worker.");}
}
void complete(){
    if(!scanning||!ready.load(std::memory_order_acquire)) return;
    if(worker.joinable()) worker.join();
    scanning=false;
    if(pending) show(*pending);else SetWindowTextW(status,L"Scan failed. Previous results may be stale.");
    pending.reset();EnableWindow(refresh,TRUE);
}
LRESULT CALLBACK window_proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        auto instance=reinterpret_cast<LPCREATESTRUCTW>(lp)->hInstance;
        background=CreateSolidBrush(RGB(12,15,19));
        font=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        title_font=CreateFontW(-30,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,FIXED_PITCH,L"Consolas");
        heading=CreateWindowW(L"STATIC",L"init(0)  /  Startup inventory",WS_CHILD|WS_VISIBLE,0,0,0,0,hwnd,nullptr,instance,nullptr);
        refresh=CreateWindowW(L"BUTTON",L"Refresh",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_PUSHBUTTON,0,0,0,0,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(refresh_id)),instance,nullptr);
        list=CreateWindowExW(WS_EX_CLIENTEDGE,WC_LISTVIEWW,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,0,0,0,0,hwnd,nullptr,instance,nullptr);
        status=CreateWindowW(L"STATIC",L"Read-only discovery",WS_CHILD|WS_VISIBLE|SS_LEFTNOWORDWRAP,0,0,0,0,hwnd,nullptr,instance,nullptr);
        if(!heading||!refresh||!list||!status) return -1;
        for(HWND control:{refresh,list,status}) SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
        SendMessageW(heading,WM_SETFONT,reinterpret_cast<WPARAM>(title_font),TRUE);
        ListView_SetExtendedListViewStyle(list,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
        ListView_SetBkColor(list,RGB(18,23,32));ListView_SetTextBkColor(list,RGB(18,23,32));ListView_SetTextColor(list,RGB(231,237,242));
        column(0,240,L"Application");column(1,180,L"Source");column(2,150,L"Startup state");column(3,160,L"Running evidence");column(4,520,L"Executable hint");
        SetTimer(hwnd,1,250,nullptr);start(hwnd);return 0;
    }
    case WM_SIZE:{
        int w=LOWORD(lp),h=HIWORD(lp);
        MoveWindow(heading,18,14,w>150?w-150:0,38,TRUE);
        MoveWindow(refresh,w>126?w-126:0,16,108,32,TRUE);
        MoveWindow(list,18,64,w>36?w-36:0,h>110?h-110:0,TRUE);
        MoveWindow(status,18,h>38?h-38:0,w>36?w-36:0,24,TRUE);return 0;
    }
    case WM_CTLCOLORSTATIC:{
        auto dc=reinterpret_cast<HDC>(wp);
        SetTextColor(dc,reinterpret_cast<HWND>(lp)==heading?RGB(99,229,179):RGB(147,161,175));
        SetBkMode(dc,TRANSPARENT);return reinterpret_cast<LRESULT>(background);
    }
    case WM_ERASEBKGND:{
        RECT r{};GetClientRect(hwnd,&r);FillRect(reinterpret_cast<HDC>(wp),&r,background);return 1;
    }
    case WM_COMMAND:if(LOWORD(wp)==refresh_id&&HIWORD(wp)==BN_CLICKED) start(hwnd);return 0;
    case WM_TIMER:case scan_done:complete();return 0;
    case WM_CLOSE:
        if(scanning){MessageBoxW(hwnd,L"A scan is running. Close after it completes.",L"initZero",MB_OK|MB_ICONINFORMATION);return 0;}
        DestroyWindow(hwnd);return 0;
    case WM_DESTROY:
        KillTimer(hwnd,1);if(worker.joinable()) worker.join();
        if(font) DeleteObject(font);if(title_font) DeleteObject(title_font);if(background) DeleteObject(background);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show_command){
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_LISTVIEW_CLASSES};
    if(!InitCommonControlsEx(&controls)) return 1;
    WNDCLASSW wc{};wc.lpfnWndProc=window_proc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"InitZeroInventory";
    if(!RegisterClassW(&wc)) return 1;
    HWND hwnd=CreateWindowW(wc.lpszClassName,L"initZero | Read-only startup inventory",WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,CW_USEDEFAULT,1100,650,nullptr,nullptr,instance,nullptr);
    if(!hwnd) return 1;
    ShowWindow(hwnd,show_command);UpdateWindow(hwnd);
    MSG msg{};BOOL result;
    while((result=GetMessageW(&msg,nullptr,0,0))>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return result<0?1:static_cast<int>(msg.wParam);
}

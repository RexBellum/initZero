#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#include "initzero/application.hpp"
#include <winrt/Microsoft.UI.Dispatching.h>
#include <cwctype>
namespace winrt::initZeroControlCenter::implementation {
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
MainWindow::MainWindow() {
    // Generated XAML factory initializes components after construction.
}
void MainWindow::OnLoaded(Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
    if(initialized_) return;
    initialized_=true;
    Nav().SelectedItem(OverviewItem());
    Refresh();
}
void MainWindow::OnNavigation(NavigationView const&, NavigationViewSelectionChangedEventArgs const& args) {
    if(!PageTitle() || !OverviewPanel() || !StartupPanel() || !Placeholder()) return;
    auto item=args.SelectedItem().try_as<NavigationViewItem>();
    if(!item && !args.IsSettingsSelected()) return;
    auto name=args.IsSettingsSelected()?hstring(L"Settings"):unbox_value_or<hstring>(item.Tag(),hstring(L"Overview"));
    PageTitle().Text(name);
    OverviewPanel().Visibility(name==L"Overview"?Visibility::Visible:Visibility::Collapsed);
    StartupPanel().Visibility(name==L"Startup"?Visibility::Visible:Visibility::Collapsed);
    Placeholder().Visibility(name!=L"Overview"&&name!=L"Startup"?Visibility::Visible:Visibility::Collapsed);
    Placeholder().Text(name==L"About"?L"initZero — Bellum Labs. Experimental read-only Control Center.":L"This section is not implemented yet.");
}
void MainWindow::OnRefresh(Windows::Foundation::IInspectable const&, RoutedEventArgs const&) { Refresh(); }
void MainWindow::OnFilter(Windows::Foundation::IInspectable const&, TextChangedEventArgs const&) { Render(); }
winrt::fire_and_forget MainWindow::Refresh() {
    if(scanning_) co_return;
    scanning_=true;
    RefreshButton().IsEnabled(false);
    Status().Text(L"Scanning...");
    auto weak=get_weak();
    auto dispatcher=Root().DispatcherQueue();
    initzero::StartupInventory result;
    bool ok=true;
    co_await winrt::resume_background();
    try { result=initzero::discover_session(); } catch(...) { ok=false; }
    try {
        dispatcher.TryEnqueue([weak,result=std::move(result),ok]() mutable {
            if(auto self=weak.get()) {
                self->scanning_=false;
                self->RefreshButton().IsEnabled(true);
                if(ok) { self->inventory_=std::move(result); self->Render(); }
                else self->Status().Text(L"Scan failed. Previous results may be stale.");
            }
        });
    } catch(...) { /* Dispatcher may be shutting down. */ }
}
void MainWindow::Render() {
    auto fold=[](std::wstring s){for(auto& c:s)c=static_cast<wchar_t>(std::towlower(c));return s;};
    if(!SearchBox() || !InventoryList() || !Summary() || !Status()) return;
    auto query=fold(std::wstring(SearchBox().Text()));
    auto rows=single_threaded_observable_vector<Windows::Foundation::IInspectable>();
    size_t matches=0;
    for(const auto& e:inventory_.entries) {
        if(!e.matching_pids.empty()) ++matches;
        std::wstring line=e.name+L" | "+e.source+L" | ";
        line+=e.state==initzero::EntryState::enabled?L"Enabled evidence":e.state==initzero::EntryState::disabled?L"Disabled evidence":L"Unknown";
        line+=L" | "+(e.matching_pids.empty()?std::wstring(L"Not observed"):std::to_wstring(e.matching_pids.size())+L" path matches");
        if(!e.executable.empty()) line+=L" | "+e.executable;
        if(!e.state_evidence.empty()) line+=L" | "+e.state_evidence;
        if(fold(line).find(query)!=std::wstring::npos) rows.Append(box_value(hstring(line)));
    }
    InventoryList().ItemsSource(rows);
    Summary().Text(hstring(std::to_wstring(inventory_.entries.size())+L" startup entries | "+std::to_wstring(matches)+L" entries with process matches"));
    Status().Text(hstring(std::to_wstring(rows.Size())+L" displayed | "+std::to_wstring(inventory_.warnings.size())+L" warnings | Read-only"));
}
}

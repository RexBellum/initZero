#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#include "initzero/application.hpp"
#include <winrt/Microsoft.UI.Dispatching.h>
#include <cwctype>
#include <algorithm>
#include <fstream>
#include <sstream>
#include "initzero/profile_edit.hpp"
#include "initzero/windows_profile_storage.hpp"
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
    if(!PageTitle() || !OverviewPanel() || !StartupPanel() || !ProfilesPanel() || !Placeholder()) return;
    auto item=args.SelectedItem().try_as<NavigationViewItem>();
    if(!item && !args.IsSettingsSelected()) return;
    auto name=args.IsSettingsSelected()?hstring(L"Settings"):unbox_value_or<hstring>(item.Tag(),hstring(L"Overview"));
    PageTitle().Text(name);
    OverviewPanel().Visibility(name==L"Overview"?Visibility::Visible:Visibility::Collapsed);
    StartupPanel().Visibility(name==L"Startup"?Visibility::Visible:Visibility::Collapsed);
    ProfilesPanel().Visibility(name==L"Profiles"?Visibility::Visible:Visibility::Collapsed);
    Placeholder().Visibility(name!=L"Overview"&&name!=L"Startup"&&name!=L"Profiles"?Visibility::Visible:Visibility::Collapsed);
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
                if(ok) { self->inventory_=std::move(result); self->has_scan_=true; self->Render(); }
                else self->Status().Text(L"Scan failed. Previous results may be stale.");
            }
        });
    } catch(...) { /* Dispatcher may be shutting down. */ }
}
namespace {
std::wstring fold(std::wstring s){for(auto& c:s)c=static_cast<wchar_t>(std::towlower(c));return s;}
std::wstring state_text(initzero::EntryState state){
    return state==initzero::EntryState::enabled?L"Enabled evidence":state==initzero::EntryState::disabled?L"Disabled evidence":L"Unknown";
}
std::string ascii(hstring const& value){
    std::string out;
    for(auto c:value){if(c>127)return {};out.push_back(static_cast<char>(c));}
    return out;
}
}
void MainWindow::Render() {
    if(!has_scan_ || !SearchBox() || !InventoryList() || !StateFilter() || !SortFilter() || !TotalCount() || !WarningDetails()) return;
    auto query=fold(std::wstring(SearchBox().Text()));
    auto state=StateFilter().SelectedIndex(), sort=SortFilter().SelectedIndex();
    auto rows=single_threaded_observable_vector<Windows::Foundation::IInspectable>();
    InventoryList().SelectedIndex(-1);
    visible_.clear();
    size_t matches=0,unknown=0;
    for(size_t i=0;i<inventory_.entries.size();++i){
        auto const& e=inventory_.entries[i];
        if(!e.matching_pids.empty()) ++matches;
        if(e.state==initzero::EntryState::unknown) ++unknown;
        if(state==1&&e.state!=initzero::EntryState::enabled)continue;
        if(state==2&&e.state!=initzero::EntryState::disabled)continue;
        if(state==3&&e.state!=initzero::EntryState::unknown)continue;
        if(fold(e.name+L" "+e.source+L" "+e.executable+L" "+state_text(e.state)).find(query)!=std::wstring::npos)visible_.push_back(i);
    }
    std::stable_sort(visible_.begin(),visible_.end(),[&](size_t a,size_t b){
        auto const& x=inventory_.entries[a];auto const& y=inventory_.entries[b];
        if(sort==2&&x.matching_pids.size()!=y.matching_pids.size())return x.matching_pids.size()>y.matching_pids.size();
        if(sort==1&&fold(x.source)!=fold(y.source))return fold(x.source)<fold(y.source);
        return fold(x.name)<fold(y.name);
    });
    for(auto i:visible_){
        auto const& e=inventory_.entries[i];
        auto line=e.name+L"\n"+e.source+L"  •  "+state_text(e.state)+L"  •  "+(e.matching_pids.empty()?std::wstring(L"Not observed"):std::to_wstring(e.matching_pids.size())+L" path matches");
        rows.Append(box_value(hstring(line)));
    }
    InventoryList().ItemsSource(rows);
    EntryTitle().Text(L"Select a startup entry");EntryDetails().Text(L"Inspect startup source and process evidence.");
    TotalCount().Text(hstring(std::to_wstring(inventory_.entries.size())));
    MatchedCount().Text(hstring(std::to_wstring(matches)));
    UnknownCount().Text(hstring(std::to_wstring(unknown)));
    WarningCount().Text(hstring(std::to_wstring(inventory_.warnings.size())));
    Summary().Text(L"Inventory available · Read-only");
    std::wstring warnings;
    for(auto const& w:inventory_.warnings)warnings+=w+L"\n";
    WarningDetails().Text(warnings.empty()?hstring(L"No warnings reported"):hstring(warnings));
    if(!scanning_)Status().Text(hstring(std::to_wstring(rows.Size())+L" displayed | "+std::to_wstring(inventory_.warnings.size())+L" warnings | Read-only"));
}
void MainWindow::OnInventoryOption(Windows::Foundation::IInspectable const&,SelectionChangedEventArgs const&){Render();}
void MainWindow::OnInventorySelection(Windows::Foundation::IInspectable const&,SelectionChangedEventArgs const&){
    if(!EntryTitle()||!EntryDetails()||!InventoryList())return;
    auto i=InventoryList().SelectedIndex();
    if(i<0||static_cast<size_t>(i)>=visible_.size())return;
    auto index=visible_[i];if(index>=inventory_.entries.size())return;
    auto const& e=inventory_.entries[index];
    EntryTitle().Text(hstring(e.name));
    std::wstring detail=L"Source: "+e.source+L"\n\nStartup state: "+state_text(e.state)+L"\n"+e.state_evidence+
      L"\n\nExecutable hint: "+(e.executable.empty()?std::wstring(L"Unavailable"):e.executable)+
      L"\n\nObserved process matches: "+std::to_wstring(e.matching_pids.size())+
      L"\nPossible duplicate: "+(e.possible_duplicate?std::wstring(L"Yes"):L"No");
    for(auto const& path:e.task_executables)detail+=L"\nTask executable: "+path;
    EntryDetails().Text(hstring(detail));
}
void MainWindow::OnOpenStartup(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){Nav().SelectedItem(StartupItem());}
void MainWindow::OnOpenProfiles(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){Nav().SelectedItem(ProfilesItem());}
void MainWindow::LoadProfile(bool create){
    try{
        auto path=std::filesystem::path(std::wstring(ProfilePath().Text()));
        if(!path.is_absolute()||path.extension()!=L".izp"){ProfileMessage().Text(L"Enter an absolute .izp file path.");return;}
        initzero::ProfileStore next;std::string error;
        if(create){if(!initzero::save_profile_file(path,next,true,error)){ProfileMessage().Text(to_hstring(error));return;}}
        else{std::ifstream input(path);if(!initzero::read_profiles(input,next,error)){ProfileMessage().Text(to_hstring(error));return;}}
        profile_path_=path;profile_store_=std::move(next);ProfileEditor().IsEnabled(true);
        ProfileMessage().Text(hstring(L"Loaded: "+path.wstring()));RenderProfile();
    }catch(...){ProfileMessage().Text(L"Could not open or create the configuration.");}
}
void MainWindow::EditProfile(std::vector<std::string> args){
    if(profile_path_.empty())return;
    try{
        initzero::ProfileStore next;std::string error;
        {std::ifstream input(profile_path_);if(!initzero::read_profiles(input,next,error)){ProfileMessage().Text(to_hstring(error));return;}}
        if(!initzero::edit_profile_store(next,args,error)||!initzero::save_profile_file(profile_path_,next,false,error)){ProfileMessage().Text(to_hstring(error));return;}
        profile_store_=std::move(next);RenderProfile();ProfileMessage().Text(hstring(L"Saved: "+profile_path_.wstring()));
    }catch(...){ProfileMessage().Text(L"Configuration edit failed.");}
}
void MainWindow::RenderProfile(){
    std::ostringstream out;std::string error;
    if(initzero::write_profiles(out,profile_store_,error))ProfileContents().Text(to_hstring(out.str()));
}
void MainWindow::OnOpenProfileFile(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){LoadProfile(false);}
void MainWindow::OnCreateProfileFile(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){LoadProfile(true);}
void MainWindow::OnAddProfile(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){EditProfile({"add-profile",ascii(ProfileName().Text())});}
void MainWindow::OnDeleteProfile(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){EditProfile({"delete-profile",ascii(ProfileName().Text())});}
void MainWindow::OnAddApplication(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){EditProfile({"add-app",ascii(ApplicationName().Text())});}
void MainWindow::OnAssignApplication(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){
    std::vector<std::string> args{"assign",ascii(ProfileName().Text()),ascii(ApplicationName().Text())};
    if(ClosePolicy().IsChecked()&&ClosePolicy().IsChecked().Value())args.push_back("close");
    EditProfile(std::move(args));
}
void MainWindow::OnUnassignApplication(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){EditProfile({"unassign",ascii(ProfileName().Text()),ascii(ApplicationName().Text())});}
void MainWindow::OnApplyPolicy(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){
    auto i=GlobalPolicy().SelectedIndex();if(i<0||i>2)return;
    EditProfile({"policy",ascii(ApplicationName().Text()),i==0?"normal":i==1?"persistent":"protected"});
}
}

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
#include <locale>
#include <codecvt>
#include "initzero/windows_processes.hpp"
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
    if(!PageTitle() || !OverviewPanel() || !StartupPanel() || !ProfilesPanel() || !ApplicationsPanel() || !TransitionsPanel() || !Placeholder()) return;
    auto item=args.SelectedItem().try_as<NavigationViewItem>();
    if(!item && !args.IsSettingsSelected()) return;
    auto name=args.IsSettingsSelected()?hstring(L"Settings"):unbox_value_or<hstring>(item.Tag(),hstring(L"Overview"));
    PageTitle().Text(name);
    OverviewPanel().Visibility(name==L"Overview"?Visibility::Visible:Visibility::Collapsed);
    StartupPanel().Visibility(name==L"Startup"?Visibility::Visible:Visibility::Collapsed);
    ProfilesPanel().Visibility(name==L"Profiles"?Visibility::Visible:Visibility::Collapsed);
    ApplicationsPanel().Visibility(name==L"Applications"?Visibility::Visible:Visibility::Collapsed);
    TransitionsPanel().Visibility(name==L"Transitions"?Visibility::Visible:Visibility::Collapsed);
    Placeholder().Visibility(name!=L"Overview"&&name!=L"Startup"&&name!=L"Profiles"&&name!=L"Applications"&&name!=L"Transitions"?Visibility::Visible:Visibility::Collapsed);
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
    if(DiscoveredSelector()) {
        auto paths=single_threaded_observable_vector<Windows::Foundation::IInspectable>();
        std::set<std::wstring> unique;
        for(auto const& e:inventory_.entries)if(!e.executable.empty()&&unique.insert(e.executable).second)paths.Append(box_value(hstring(e.executable)));
        DiscoveredSelector().ItemsSource(paths);
    }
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
        binding_path_=path;binding_path_.replace_extension(L".izb");bindings_.clear();bindings_valid_=LoadBindings(error);
        CatalogMessage().Text(bindings_valid_?hstring(L"Bindings loaded or ready to create"):to_hstring(error));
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
    RenderSelectors();RenderCatalog();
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

namespace {
std::string selected_id(ComboBox const& box){
    auto value=box.SelectedItem();return value?ascii(unbox_value<hstring>(value)):std::string{};
}
void fill_ids(ComboBox const& box,initzero::AppIds const& ids){
    auto previous=selected_id(box);
    auto items=single_threaded_observable_vector<Windows::Foundation::IInspectable>();
    int index=-1,i=0;
    for(auto const& id:ids){items.Append(box_value(to_hstring(id)));if(id==previous)index=i;++i;}
    box.ItemsSource(items);box.SelectedIndex(index);
}
}
bool MainWindow::LoadBindings(std::string& error){
    std::error_code ec;
    bool exists=std::filesystem::exists(binding_path_,ec);
    if(ec){error="Cannot inspect binding file";return false;}
    if(!exists){bindings_.clear();return true;}
    std::wifstream in;in.imbue(std::locale(std::locale::classic(),new std::codecvt_utf8_utf16<wchar_t>));in.open(binding_path_);
    return initzero::read_bindings(in,profile_store_,bindings_,error);
}
void MainWindow::RenderSelectors(){
    initzero::AppIds names;std::wstring cards;
    for(auto const& [name,p]:profile_store_.profiles){
        names.insert(name);cards+=std::wstring(name.begin(),name.end())+L"  |  "+std::to_wstring(p.desired.size())+L" assigned  |  "+std::to_wstring(p.close_on_exit.size())+L" close on exit\n";
    }
    fill_ids(ProfileSelector(),names);fill_ids(CurrentProfile(),names);fill_ids(TargetProfile(),names);
    fill_ids(AssignmentSelector(),profile_store_.catalog);fill_ids(CatalogSelector(),profile_store_.catalog);
    ProfileCards().Text(cards.empty()?hstring(L"No profiles yet"):hstring(cards));
    PreviewMessage().Text(L"Configuration changed or loaded. Generate a fresh preview.");
    CloseCandidates().Text(L"—");LaunchCandidates().Text(L"—");RetainCandidates().Text(L"—");UnknownCandidates().Text(L"—");
}
void MainWindow::RenderCatalog(){
    std::wstring content;
    for(auto const& id:profile_store_.catalog){
        content+=std::wstring(id.begin(),id.end())+L"\n  ";
        auto it=bindings_.find(id);
        content+=it==bindings_.end()?L"Unbound":it->second;
        content+=profile_store_.protected_apps.contains(id)?L"  [protected]\n":profile_store_.persistent.contains(id)?L"  [persistent]\n":L"\n";
    }
    CatalogContents().Text(content.empty()?hstring(L"No registered applications"):hstring(content));
}
void MainWindow::OnProfileSelected(Windows::Foundation::IInspectable const&,SelectionChangedEventArgs const&){
    if(!ProfileSelector()||!ProfileName())return;
    auto id=selected_id(ProfileSelector());if(!id.empty())ProfileName().Text(to_hstring(id));
}
void MainWindow::OnAssignmentSelected(Windows::Foundation::IInspectable const&,SelectionChangedEventArgs const&){
    if(!AssignmentSelector()||!ApplicationName())return;
    auto id=selected_id(AssignmentSelector());if(!id.empty())ApplicationName().Text(to_hstring(id));
}
void MainWindow::OnCatalogSelected(Windows::Foundation::IInspectable const&,SelectionChangedEventArgs const&){
    if(!CatalogSelector()||!ExecutablePath())return;
    auto id=selected_id(CatalogSelector());auto it=bindings_.find(id);
    ExecutablePath().Text(it==bindings_.end()?hstring():hstring(it->second));
}
void MainWindow::OnCatalogAdd(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){
    if(profile_path_.empty()){CatalogMessage().Text(L"Open a profile file first.");return;}
    EditProfile({"add-app",ascii(CatalogId().Text())});CatalogMessage().Text(ProfileMessage().Text());
}
void MainWindow::OnUseDiscovery(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){
    auto value=DiscoveredSelector().SelectedItem();if(value)ExecutablePath().Text(unbox_value<hstring>(value));
}
void MainWindow::ChangeBinding(bool remove){
    if(profile_path_.empty()||!bindings_valid_){CatalogMessage().Text(L"Open a valid profile and binding configuration first.");return;}
    auto id=selected_id(CatalogSelector());if(!profile_store_.catalog.contains(id)){CatalogMessage().Text(L"Select a registered application.");return;}
    try{
        std::string error;
        if(!LoadBindings(error)){bindings_valid_=false;CatalogMessage().Text(to_hstring(error));return;}
        auto next=bindings_;
        if(remove)next.erase(id);else next[id]=std::wstring(ExecutablePath().Text());
        std::error_code ec;bool exists=std::filesystem::exists(binding_path_,ec);
        if(ec||!initzero::save_binding_file(binding_path_,profile_store_,next,!exists,error)){CatalogMessage().Text(to_hstring(error.empty()?"Cannot save binding file":error));return;}
        bindings_=std::move(next);RenderCatalog();RenderSelectors();CatalogMessage().Text(hstring(L"Saved: "+binding_path_.wstring()));
    }catch(...){CatalogMessage().Text(L"Binding edit failed.");}
}
void MainWindow::OnSaveBinding(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){ChangeBinding(false);}
void MainWindow::OnRemoveBinding(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){ChangeBinding(true);}
void MainWindow::OnPreview(Windows::Foundation::IInspectable const&,RoutedEventArgs const&){Preview();}
winrt::fire_and_forget MainWindow::Preview(){
    if(preview_busy_)co_return;
    auto current=selected_id(CurrentProfile()),target=selected_id(TargetProfile());
    if(!profile_store_.profiles.contains(current)||!profile_store_.profiles.contains(target)||!bindings_valid_){
        PreviewMessage().Text(L"Load a valid configuration and select both profiles.");co_return;
    }
    auto store=profile_store_;auto bindings=bindings_;auto path=profile_path_;
    preview_busy_=true;PreviewButton().IsEnabled(false);PreviewMessage().Text(L"Inspecting current session...");
    auto weak=get_weak();auto dispatcher=Root().DispatcherQueue();
    std::wstring close,launch,retain,unknown,message;
    co_await winrt::resume_background();
    try{
        initzero::StartupInventory observed;std::vector<std::string> ids;
        for(auto const& [id,p]:bindings){ids.push_back(id);observed.entries.push_back({L"Binding",L"",p});}
        initzero::correlate_current_session(observed);
        initzero::AppIds running;
        for(size_t i=0;i<ids.size();++i)if(!observed.entries[i].matching_pids.empty())running.insert(ids[i]);
        auto plan=initzero::plan(store.profiles.at(current),store.profiles.at(target),running,store.persistent,store.protected_apps);
        auto add=[](std::wstring& dst,std::string const& id){dst+=std::wstring(id.begin(),id.end())+L"\n";};
        for(auto const& id:plan.close)add(close,id);
        for(auto const& id:plan.retain)add(retain,id);
        for(auto const& id:plan.launch){
            auto it=bindings.find(id);
            if(it==bindings.end()||!observed.warnings.empty()){add(unknown,id);continue;}
            auto attrs=GetFileAttributesW(it->second.c_str());
            if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_DIRECTORY))add(unknown,id);else add(launch,id);
        }
        message=L"Snapshot only. Path matches are not verified identity; absence is not proof of stopped state. Warnings: "+std::to_wstring(observed.warnings.size());
    }catch(...){message=L"Preview failed.";close.clear();launch.clear();retain.clear();unknown.clear();}
    try{dispatcher.TryEnqueue([weak,path,store=std::move(store),bindings=std::move(bindings),current,target,close,launch,retain,unknown,message]{
        if(auto self=weak.get()){
            self->preview_busy_=false;self->PreviewButton().IsEnabled(true);
            std::ostringstream a,b;std::string error;
            initzero::write_profiles(a,store,error);initzero::write_profiles(b,self->profile_store_,error);
            if(path!=self->profile_path_||bindings!=self->bindings_||a.str()!=b.str()||current!=selected_id(self->CurrentProfile())||target!=selected_id(self->TargetProfile())){
                self->PreviewMessage().Text(L"Configuration or selection changed. Generate a fresh preview.");return;
            }
            auto value=[](std::wstring const& s){return s.empty()?hstring(L"None"):hstring(s);};
            self->CloseCandidates().Text(value(close));self->LaunchCandidates().Text(value(launch));
            self->RetainCandidates().Text(value(retain));self->UnknownCandidates().Text(value(unknown));self->PreviewMessage().Text(hstring(message));
        }
    });}catch(...){}
}
}

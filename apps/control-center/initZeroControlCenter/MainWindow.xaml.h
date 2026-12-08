#pragma once
#include "MainWindow.g.h"
#include "initzero/inventory.hpp"
#include "initzero/profiles.hpp"
#include "initzero/bindings.hpp"
#include <filesystem>
namespace winrt::initZeroControlCenter::implementation {
struct MainWindow : MainWindowT<MainWindow> {
    MainWindow();
    void OnLoaded(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnNavigation(Microsoft::UI::Xaml::Controls::NavigationView const&, Microsoft::UI::Xaml::Controls::NavigationViewSelectionChangedEventArgs const&);
    void OnRefresh(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnFilter(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::TextChangedEventArgs const&);
    void OnOpenStartup(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnOpenProfiles(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnOpenProfileFile(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnCreateProfileFile(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnAddProfile(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnDeleteProfile(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnAddApplication(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnAssignApplication(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnUnassignApplication(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnApplyPolicy(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnInventoryOption(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const&);
    void OnInventorySelection(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const&);
    void OnCatalogAdd(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnUseDiscovery(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnSaveBinding(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnRemoveBinding(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnPreview(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnProfileSelected(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const&);
    void OnAssignmentSelected(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const&);
    void OnCatalogSelected(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const&);
private:
    initzero::Bindings bindings_;
    std::filesystem::path binding_path_;
    bool bindings_valid_=false, preview_busy_=false;
    bool LoadBindings(std::string& error);
    void RenderCatalog();
    void RenderSelectors();
    void ChangeBinding(bool remove);
    winrt::fire_and_forget Preview();

    std::vector<size_t> visible_;
    bool has_scan_=false;
    initzero::ProfileStore profile_store_;
    std::filesystem::path profile_path_;
    void LoadProfile(bool create);
    void EditProfile(std::vector<std::string> args);
    void RenderProfile();

    initzero::StartupInventory inventory_;
    bool scanning_=false, initialized_=false;
    winrt::fire_and_forget Refresh();
    void Render();
};
}
namespace winrt::initZeroControlCenter::factory_implementation {
struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow> {};
}

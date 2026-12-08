#pragma once
#include "MainWindow.g.h"
#include "initzero/inventory.hpp"
namespace winrt::winrt_initZeroControlCenter::implementation {
struct MainWindow : MainWindowT<MainWindow> {
    MainWindow();
    void OnNavigation(Microsoft::UI::Xaml::Controls::NavigationView const&, Microsoft::UI::Xaml::Controls::NavigationViewSelectionChangedEventArgs const&);
    void OnRefresh(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::RoutedEventArgs const&);
    void OnFilter(Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::TextChangedEventArgs const&);
private:
    initzero::StartupInventory inventory_;
    bool scanning_=false;
    winrt::fire_and_forget Refresh();
    void Render();
};
}
namespace winrt::winrt_initZeroControlCenter::factory_implementation {
struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow> {};
}

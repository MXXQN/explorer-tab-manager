// Isolated WinUI 3 test for the actual menu binding. Only the Explorer
// window identities and the worker message receiver are simulated.
#include <windows.h>
#undef GetCurrentTime
#include <cstdio>
#include <memory>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.UI.Text.h>
#include <winrt/Windows.UI.Xaml.Interop.h>
#include <winrt/Microsoft.UI.Xaml.Markup.h>
#include <winrt/Microsoft.UI.Xaml.XamlTypeInfo.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Microsoft.UI.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Composition.h>
#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Provider.h>
namespace xaml=winrt::Microsoft::UI::Xaml;
namespace ctl=xaml::Controls;
namespace hosting=xaml::Hosting;
using namespace winrt;

// Use the installed x64 framework for the lifetime of this process.
void loadFramework() {
    using Create=HRESULT(WINAPI*)(PSID,PCWSTR,UINT64,unsigned,unsigned,PCWSTR,unsigned,PWSTR*);
    using Add=HRESULT(WINAPI*)(PCWSTR,INT32,unsigned,void**,PWSTR*);
    auto lib=GetModuleHandleW(L"kernelbase.dll");
    auto create=reinterpret_cast<Create>(GetProcAddress(lib,"TryCreatePackageDependency"));
    auto add=reinterpret_cast<Add>(GetProcAddress(lib,"AddPackageDependency"));
    if (!create||!add) throw hresult_error(E_NOINTERFACE);
    PWSTR id{};
    void* context{};
    check_hresult(create(nullptr,L"Microsoft.WindowsAppRuntime.1.8_8wekyb3d8bbwe",0,0,0,nullptr,0,&id));
    check_hresult(add(id,0,0,&context,nullptr));
    HeapFree(GetProcessHeap(),0,id);
}

struct TestApp : xaml::ApplicationT<TestApp,xaml::Markup::IXamlMetadataProvider> {
    xaml::XamlTypeInfo::XamlControlsXamlMetaDataProvider provider;
    auto GetXamlType(winrt::Windows::UI::Xaml::Interop::TypeName const& t){return provider.GetXamlType(t);}
    auto GetXamlType(winrt::hstring const& t){return provider.GetXamlType(t);}
    auto GetXmlnsDefinitions(){return provider.GetXmlnsDefinitions();}
};

static constexpr wchar_t pinRank[]=L"rank",pinSlot[]=L"slot",pinWanted[]=L"want";
static constexpr UINT pinTabMessage=WM_APP+79,unpinTabMessage=WM_APP+80,pinMenuEnabled=8,maxTabs=4096;
static bool closing{};
static size_t number(HWND h,PCWSTR k){return reinterpret_cast<size_t>(GetPropW(h,k));}
static void mark(HWND h,PCWSTR k,size_t n){
    if(n) SetPropW(h,k,reinterpret_cast<HANDLE>(n));
    else RemovePropW(h,k);
}
static bool hasTabSlot(HWND f,HWND c){return GetParent(c)==f;}
namespace DirectLinks { static constexpr wchar_t name[]=L"ExplorerTabManager.MenuTest.01"; }
static HWND receiver;
static bool toolPeer(HWND h){return h==receiver;}
#include <mutex>
static constexpr UINT transferMessage=WM_APP+81;
static constexpr PCWSTR spaceTag=L"workspace";
struct Space {unsigned id;std::wstring title;};
using SpaceList=std::vector<Space>;
static std::mutex menuLock;
static auto menuSpaces=std::make_shared<const SpaceList>(SpaceList{{0,L"Main"},{1,L"Other"}});
#include "tab-pin-menu.inc"

#define CHECK(x) do {if(!(x)){printf("Failed at line %d: %s\n",__LINE__,#x);ExitProcess(2);}}while(0)
static MSG received;
static int requests;
template<class Condition>
static void waitFor(Condition done) {
    auto until=GetTickCount64()+6000;
    do {
        MSG msg;
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if(!msg.hwnd && (msg.message==pinTabMessage || msg.message==unpinTabMessage || msg.message==transferMessage)) {
                received=msg;
                ++requests;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if(done()) return;
        Sleep(5);
    } while(GetTickCount64()<until);
    throw hresult_error(HRESULT_FROM_WIN32(ERROR_TIMEOUT));
}

int main() {
    setvbuf(stdout,nullptr,_IONBF,0);
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    try {
        loadFramework();
        init_apartment(apartment_type::single_threaded);
        auto queue=Microsoft::UI::Dispatching::DispatcherQueueController::CreateOnCurrentThread();
        xaml::XamlTypeInfo::XamlControlsXamlMetaDataProvider::Initialize();
        auto app=make_self<TestApp>();
        queue.DispatcherQueue().EnsureSystemDispatcherQueue();
        auto manager=hosting::WindowsXamlManager::InitializeForCurrentThread();
        app->Resources().MergedDictionaries().Append(ctl::XamlControlsResources{});
        WNDCLASSW wc{};
        wc.lpfnWndProc=DefWindowProcW;
        wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpszClassName=DirectLinks::name;
        CHECK(RegisterClassW(&wc));
        // Keep the XAML island just outside the desktop. Extreme negative
        // coordinates can fail in the compositor when the flyout opens.
        HWND frame=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"Test",
                                   WS_POPUP,GetSystemMetrics(SM_XVIRTUALSCREEN)-850,GetSystemMetrics(SM_YVIRTUALSCREEN)-200,800,160,nullptr,nullptr,nullptr,nullptr);
        receiver=CreateWindowExW(0,wc.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
        HWND child=CreateWindowExW(0,L"STATIC",L"",WS_CHILD,0,0,1,1,frame,nullptr,nullptr,nullptr);
        CHECK(frame && receiver && child);
        mark(frame,pinWanted,pinMenuEnabled|16);
        mark(frame,spaceTag,1);
        mark(child,pinSlot,2);
        hosting::DesktopWindowXamlSource host;
        host.Initialize(Microsoft::UI::WindowId{reinterpret_cast<uint64_t>(frame)});
        ctl::TabView tabs;
        ctl::TabViewItem first,second;
        first.Header(box_value(L"Photos"));
        second.Header(box_value(L"Photos"));
        ctl::MenuFlyout menu;
        menu.AreOpenCloseAnimationsEnabled(false);
        ctl::MenuFlyoutItem close;
        close.Text(L"Close tab");
        menu.Items().Append(close);
        second.ContextFlyout(menu);
        tabs.TabItems().Append(first);
        tabs.TabItems().Append(second);
        tabs.SelectedIndex(0);
        ctl::Grid root;
        root.Children().Append(tabs);
        host.Content(root);
        host.SiteBridge().MoveAndResize({0,0,800,160});
        host.SiteBridge().Show();
        ShowWindow(frame,SW_SHOWNOACTIVATE);
        waitFor([&]{return tabs.IsLoaded() && tabs.ContainerFromIndex(1)==second && second.ActualWidth()>0;});

        std::shared_ptr<TabPinMenu> entry;
        bool opened=false;
        auto shown=menu.Opened([&](auto&&,auto&&){opened=true;});
        auto hidden=menu.Closed([&](auto&&,auto&&){opened=false;});
        auto open=[&](PCWSTR label) {
            TabPinMenu::sync(entry,frame,child,tabs,1);
            CHECK(entry && entry->current());
            menu.ShowAt(second);
            waitFor([&]{return opened;});
            CHECK(menu.Items().Size()==(number(child,pinRank)?3:4) && menu.Items().GetAt(0)==close);
            CHECK(entry->split.Text()==L"Open side by side");
            if(!number(child,pinRank)) {
                CHECK(entry->move.Items().Size()==2);
                CHECK(entry->move.Items().GetAt(0).as<ctl::MenuFlyoutItem>().Text()==L"Other");
            }
            auto item=menu.Items().GetAt(1).as<ctl::MenuFlyoutItem>();
            CHECK(item.Text()==label && item.Icon() && item.Visibility()==xaml::Visibility::Visible);
            CHECK(tabs.SelectedIndex()==0);
        };
        auto click=[&](UINT message) {
            auto item=menu.Items().GetAt(1).as<ctl::MenuFlyoutItem>();
            auto peer=xaml::Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(item);
            CHECK(peer);
            requests=0;
            peer.as<xaml::Automation::Provider::IInvokeProvider>().Invoke();
            if(menu.IsOpen()) menu.Hide();
            waitFor([&]{return !opened;});
            CHECK(tabs.SelectedIndex()==0);
            if(!message) { CHECK(!requests); return; }
            CHECK(requests==1 && received.message==message);
            CHECK(HWND(received.wParam)==child && HWND(received.lParam)==frame);
        };
        open(L"Pin tab");
        entry->transfer(2);
        waitFor([&]{return requests==1;});
        CHECK(received.message==transferMessage && received.wParam==2 && HWND(received.lParam)==child);
        click(pinTabMessage);
        mark(child,pinRank,1);
        open(L"Unpin tab");
        click(unpinTabMessage);
        puts("Pin and unpin targeted the background tab and kept the first tab selected");
        open(L"Unpin tab");
        mark(child,pinSlot,1);
        click(0);
        mark(child,pinSlot,2);
        open(L"Unpin tab");
        mark(child,pinRank,0);
        click(0);
        entry.reset();
        CHECK(menu.Items().Size()==1 && menu.Items().GetAt(0)==close);
        menu.Opened(shown);
        menu.Closed(hidden);
        puts("Stale commands ignored and original menu restored");
        host.Close();
        DestroyWindow(frame);
        DestroyWindow(receiver);
        manager.Close();
        return 0;
    } catch(hresult_error const& e) {
        printf("WinUI error %08x %ls\n",unsigned(e.code()),e.message().c_str());
        return 1;
    }
}

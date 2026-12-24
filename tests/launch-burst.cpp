// Simulate shell registration, not the user's desktop. Compile the production
// router against deterministic time and record every request to close a frame.
#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
using HWND=void*;
using ULONGLONG=unsigned long long;
using Locations=std::vector<std::wstring>;
struct IShellWindows{};
struct ITaskbarList{int HrInit();int AddTab(HWND);int DeleteTab(HWND);};
int ITaskbarList::HrInit(){return -1;}
int ITaskbarList::AddTab(HWND){return -1;}
int ITaskbarList::DeleteTab(HWND){return -1;}
template<class T>struct ComPtr{
    void Reset(){}
    operator bool()const{return false;}
    T* operator->(){return nullptr;}
};
#define SUCCEEDED(x) false
#define FAILED(x) true
struct TransferWindow{
    TransferWindow(HWND){}
    bool matches(HWND){return false;}
    void placeBehind(HWND){}
};
struct Frame{int count=1;bool tagged=false,independent=false,closed=false;std::wstring path=L"Home";};
Frame& state(HWND h){return *static_cast<Frame*>(h);}
constexpr int WM_CLOSE=16,GW_OWNER=0,spaceTag=1,pendingSurface=2,GWL_EXSTYLE=0,WS_EX_TOOLWINDOW=1,S_OK=0;
constexpr unsigned routeTimeoutMs=5000,closeTimeoutMs=500;
ULONGLONG clockMs=100;
ULONGLONG GetTickCount64(){return clockMs;}
bool stopped(int){return false;}
void RemovePropW(HWND,int){}
bool hasClass(HWND,const wchar_t*){return true;}
bool IsWindowVisible(HWND){return true;}
bool IsWindowEnabled(HWND){return true;}
bool IsIconic(HWND){return false;}
bool independent(HWND h){return state(h).independent;}
int number(HWND h,int){return state(h).tagged;}
int GetWindowLongPtrW(HWND,int){return 0;}
HWND GetWindow(HWND,int){return nullptr;}
HWND GetForegroundWindow(){return nullptr;}
void SetForegroundWindow(HWND){}
int tabCount(HWND h){return state(h).count;}
HWND activeTab(HWND h){return tabCount(h)?h:nullptr;}
bool usableFrame(HWND h,bool=false){return h && activeTab(h);}
bool equalPath(const std::wstring&a,const std::wstring&b){return a==b;}
bool isLandingPage(const std::wstring& p){return p==L"Home"||p.starts_with(L"::");}
bool isFolderPath(const std::wstring& p){return !isLandingPage(p);}
bool keepSeparate(HWND h,const std::wstring&){return independent(h);}
struct Tab{HWND handle;std::wstring path;};
Tab findView(IShellWindows*,HWND h,HWND,int,size_t){return {h,state(h).path};}
bool sameSingleTab(HWND h,const Tab& t){return tabCount(h)==1 && t.path==state(h).path;}
int routed=0;
bool routeFolder(IShellWindows*,HWND,const Tab&,const std::vector<HWND>&,HWND,const std::vector<HWND>&,const Locations&){++routed;return false;}
bool PostMessageW(HWND h,int msg,int,int){if(msg!=WM_CLOSE)std::abort();state(h).closed=true;return true;}
#include "router.inc"
#define CHECK(x) if(!(x))return __LINE__
int main(){
    Frame frames[13];
    auto& host=frames[0];
    host.count=0;
    WindowRouter router;
    std::vector<HWND> prev,current;
    auto scan=[&](unsigned ms){
        clockMs+=ms;
        auto hosts=router.update(nullptr,prev,current,nullptr,{}, {},nullptr);
        prev=current;
        return hosts;
    };
    for(auto& f:frames){
        current.insert(current.begin(),&f);
        CHECK(scan(75)==std::vector<HWND>{&host});
    }
    CHECK(router.pending.size()==12);
    CHECK(scan(5400).size()==1 && !frames[1].closed);
    host.count=1;host.tagged=true;host.path=L"Portable";
    for(int i=1;i<13;i++){
        CHECK(scan(260).size()==1);
        CHECK(frames[i].closed && !host.closed);
        std::erase(current,&frames[i]);
        CHECK(scan(5).size()==1);
    }
    CHECK(router.pending.empty() && !routed);
    for(int test=0;test<5;++test){
        WindowRouter q;
        Frame first,second;
        std::vector<HWND> pair{&second,&first};
        q.update(nullptr,{},pair,nullptr,{},{},nullptr);
        first.tagged=true;
        if(test==0) second.path=L"Folder";
        if(test==1) second.count=2;
        if(test==2) second.tagged=true;
        if(test==3) second.independent=true;
        if(test==4) second.path=L"::{20d04fe0-3aea-1069-a2d8-08002b30309d}";
        for(int j=0;j<2;j++){clockMs+=300;q.update(nullptr,pair,pair,nullptr,{},{},nullptr);}
        CHECK(!first.closed && !second.closed);
    }
    CHECK(routed==2);
    std::puts("13 launches, delayed host, folder, multiple tabs, workspace, independent window and This PC passed");
}

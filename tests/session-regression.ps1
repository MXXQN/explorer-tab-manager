# Run with PowerShell and the Windhawk C++ compiler. No executable is produced.
# Replace only the OS and persistence calls. Evaluate the mod's actual session
# state transitions at compile time, without opening or closing Explorer windows.
param([string]$Compiler = 'clang++.exe')
$ErrorActionPreference = 'Stop'
$source = [IO.File]::ReadAllText((Join-Path $PSScriptRoot '..\explorer-tab-manager.wh.cpp'))
# WIL publishes the result at statement end. A same-expression null check
# silently bypasses every folder even when Windows returned a valid PIDL.
if ($source -match 'wil::out_param\((\w+)\)[^;]*?(?:\|\||&&)\s*!\s*\1\b') {
    throw 'Check WIL output parameters only after the call statement ends.'
}
function Get-SessionFragment([string]$Start, [string]$End) {
    $i = $source.IndexOf($Start, [StringComparison]::Ordinal)
    if ($i -lt 0) { throw "Missing section $Start" }
    $j = $source.IndexOf($End, $i, [StringComparison]::Ordinal)
    if ($j -lt 0) { throw "Missing section $End" }
    $source.Substring($i, $j-$i)
}
$single = (Get-SessionFragment 'static bool addMissing(' '// UI Automation is used').Replace('static bool addMissing(', 'constexpr bool addMissing(')
$plan = (Get-SessionFragment 'struct RestorePlan {' 'static void disableTransitions(').Replace('static RestorePlan', 'static constexpr RestorePlan').Replace('static bool pendingHandoff', 'static constexpr bool pendingHandoff')
$append = (Get-SessionFragment 'static bool appendForegroundTab(' 'static void selectTabByIndex(').Replace('static bool appendForegroundTab(', 'constexpr bool appendForegroundTab(')
$background = (Get-SessionFragment 'static bool appendTab(' 'static ComPtr<IShellFolderViewDual> folderView(').Replace('static bool appendTab(', 'constexpr bool appendTab(')
$drop = Get-SessionFragment 'static constexpr bool largeDrop(' 'static bool archiveSession('
$persist = (Get-SessionFragment 'static bool persistSession(' 'static bool isLandingPage(').Replace('static bool persistSession(', 'constexpr bool persistSession(')
$rules = (Get-SessionFragment 'static bool isFolderPath(' 'static bool excludedFolder(').Replace('static bool ', 'static constexpr bool ')
$portable = (Get-SessionFragment 'struct PortableSpace {' 'static bool savePortable(').Replace('static bool portablePath(', 'constexpr bool portablePath(').Replace('static PortableSpace parsePortable(', 'constexpr PortableSpace parsePortable(')
$gaps = (Get-SessionFragment 'static std::vector<bool> recoveryGaps(' 'struct Choice {').Replace('static std::vector<bool>', 'constexpr std::vector<bool>')
$session = (Get-SessionFragment 'static Locations missingFolders' '    Session(std::wstring storage').Replace('static Locations', 'static constexpr Locations').Replace('nullptr','0').Replace('void keepOrder','constexpr void keepOrder').Replace('    void begin(', '    constexpr void begin(').Replace('    void update(', '    constexpr void update(').Replace('    Locations complete(', '    constexpr Locations complete(')
$methods = (Get-SessionFragment '    void deferUnavailable(' '// Store local calendar days').Replace('    void ','    constexpr void ').Replace('nullptr','0')
$methods = $methods.Replace('bool saveLive(const Locations& paths, DWORD selected) const','constexpr bool saveLive(const Locations& paths, DWORD selected)')
$journal = (Get-SessionFragment 'struct TabJournal {' '    void checkpoint(').Replace('    void ', '    constexpr void ')
$localPath = (Get-SessionFragment 'static bool localPath(' 'static bool localFolder(').Replace('static bool localPath(', 'static constexpr bool localPath(')
$folderCommand = (Get-SessionFragment 'struct FolderCommand {' 'static std::wstring explorerFile(').Replace('static FolderCommand folderCommand(', 'static constexpr FolderCommand folderCommand(')
$sharedLoop = (Get-SessionFragment '    static DWORD WINAPI watchDesktop(void*)' '    static DWORD WINAPI watch(void*)').Replace('static DWORD WINAPI', 'constexpr DWORD')
$frameOwner = (Get-SessionFragment '    static bool ours(HWND frame)' '    static void CALLBACK notify(HWINEVENTHOOK').Replace('static bool ours', 'constexpr bool ours')
$folderTitle = (Get-SessionFragment 'static std::wstring folderTitle(' 'struct TabPicker :').Replace('static std::wstring folderTitle(', 'static constexpr std::wstring folderTitle(')
$spaceTypes = (Get-SessionFragment 'static constexpr size_t maxTitle' 'static bool missingFile(').Replace('static std::wstring', 'static constexpr std::wstring').Replace('static PCWSTR', 'static constexpr PCWSTR').Replace('static SpaceList', 'static constexpr SpaceList')
$spaceLoad = (Get-SessionFragment 'static SpaceList readSpaces(' 'static unsigned readWorkspace(').Replace('static SpaceList','constexpr SpaceList')
$spaceWrite = (Get-SessionFragment 'static bool writeSpaces(' 'static unsigned nextSpace(').Replace('static bool writeSpaces','constexpr bool writeSpaces').Replace('std::to_wstring','decimal')
@"
#include <algorithm>
#include <climits>
#include <vector>
#include <string>
using Locations=std::vector<std::wstring>;
using DWORD=unsigned long;
using ULONGLONG=unsigned long long;
using PCWSTR=const wchar_t*;
using HWND=int;
struct Tab{HWND handle; std::wstring path;};
struct TabHistory{Locations back;};
struct IShellWindows{};
constexpr bool equalPath(const std::wstring&a,const std::wstring&b){return a==b;}
constexpr bool isLandingPage(const std::wstring&p){return p==L"Home";}
constexpr bool openFoldersInTabs=true;
constexpr bool tabShortcuts=true;
constexpr size_t maxTabs=4096;
constexpr size_t maxSessionBytes=4*1024*1024;
constexpr size_t maxParsingName=32767;
$folderTitle
static_assert(folderTitle(L"C:\\")==L"C:\\");
static_assert(folderTitle(L"Home")==L"Home");
static_assert(folderTitle(L"C:\\Images\\Summer\\")==L"Summer");
static_assert(folderTitle(L"\\\\server\\share\\Work & Files")==L"Work & Files");
static_assert(folderTitle(L"\\\\server\\share")==L"share");
static_assert(folderTitle(L"S:\\\u0412\u0438\u0434\u0435\u043e")==L"\u0412\u0438\u0434\u0435\u043e");
namespace workspace_test {
#define ARRAYSIZE(x) (sizeof(x)/sizeof(x[0]))
constexpr DWORD MAXDWORD=0xffffffff;
// The Windhawk compiler's std::to_wstring is not constexpr.
constexpr std::wstring decimal(ULONGLONG n){
    std::wstring out;
    do{out.insert(out.begin(),static_cast<wchar_t>(L'0'+n%10));n/=10;}while(n);
    return out;
}
$spaceTypes
struct Store {
    Locations metadata;
    DWORD selected=0;
    constexpr Locations loadSession(PCWSTR path,DWORD& slot){
        if(std::wstring(path)==L"saved.themes") return {};
        slot=selected;
        return metadata;
    }
    constexpr bool missingFile(const std::wstring& file) {
        return file==L"saved.workspace" && metadata.empty();
    }
    constexpr bool verifiedWrite(const std::wstring& file,const Locations& records,DWORD slot) {
        if(file!=L"saved.workspace")return false;
        metadata=records;selected=slot;return true;
    }
$spaceLoad
$spaceWrite
};
constexpr bool createAndRename(){
    Store s;
    unsigned active=99;
    auto first=s.readSpaces(L"saved",active);
    if(active!=0 || first.size()!=1 || first[0].title!=L"Main")return false;
    s.metadata={L"Personal"};
    if(!s.readSpaces(L"saved",active).empty())return false;
    SpaceList old={{0,L"Main"},{1,L"Video"},{4,L"Personal"}};
    old[2].title=L"\u0414\u043E\u043C";
    old.erase(old.begin()+1);
    if(!s.writeSpaces(L"saved",old,4))return false;
    auto renamed=s.readSpaces(L"saved",active);
    return active==4 && renamed.size()==2 && renamed[1].title==old[1].title &&
           renamed[1].id==4 && !s.writeSpaces(L"saved",renamed,1);
}
static_assert(createAndRename());
static_assert(trimTitle(L"  \tone two  ")==L"one two");
static_assert(trimTitle(L"  \t  ").empty());
static_assert(titleError({{3,L"One"}},L"One",4)!=nullptr);
static_assert(!titleError({{3,L"One"}},L"One",3));
static_assert(titleError({},std::wstring(65,L'x'),0)!=nullptr);
static_assert(titleError({},L"",0)!=nullptr);
static_assert(decodeSpaces({L"1\tOne",L"1\tTwo"}).empty());
static_assert(decodeSpaces({L"0\tOne",L"2\tOne"}).empty());
static_assert(decodeSpaces({L"bad\tName"}).empty());
static_assert(decodeSpaces({L"12\t"}).empty());
static_assert(decodeSpaces({L"10\tProject / A & B"})[0].id==10);
}
$localPath
$rules
constexpr bool keepSeparate(HWND,const std::wstring&){return false;}
static_assert(matchesExclusion(L"S:\\Work",L"C:\\Files | S:\\Work\\"));
static_assert(matchesExclusion(L"S:\\Work\\Clients",L"S:/Work"));
static_assert(!matchesExclusion(L"S:\\Workshops",L"S:\\Work"));
static_assert(matchesExclusion(L"\\\\host\\share\\sub",L"\\\\host\\share"));
static_assert(!matchesExclusion(L"\\\\host\\share2",L"\\\\host\\share"));
static_assert(matchesExclusion(L"D:\\folder",L" D:\\ "));
static_assert(!matchesExclusion(L"Home",L"Home"));
static_assert(!matchesExclusion(L"D:\\folder",L" | | "));
$drop
static_assert(largeDrop(11,1) && largeDrop(4,2) && !largeDrop(2,1) && !largeDrop(11,10));
$gaps
static_assert(recoveryGaps({L"A",L"B",L"A",L"Home"},{L"B",L"A"})==
              std::vector<bool>{false,false,true,true});
static_assert(recoveryGaps({L"Home",L"Home"},{L"Home",L"B",L"Home"})==
              std::vector<bool>{false,false});
namespace workspace_test {
$portable
constexpr bool validPortable(){
    auto data=parsePortable(L"Explorer Tab Manager 1\r\n\u041c\u043e\u043d\u0442\u0430\u0436\r\n2\r\nC:\\Images\r\nHome\r\nC:\\Images\r\n");
    return data.title==L"\u041c\u043e\u043d\u0442\u0430\u0436" && data.slot==1 &&
        data.paths==Locations{L"C:\\Images",L"Home",L"C:\\Images"};
}
static_assert(validPortable());
static_assert(parsePortable(L"Explorer Tab Manager 2\nFilm\n268435456\n1\nHome").theme==268435456);
static_assert(parsePortable(L"Explorer Tab Manager 2\nFilm\n999999999\n1\nHome").paths.empty());
static_assert(parsePortable(L"Explorer Tab Manager 2\nFilm\nx\n1\nHome").paths.empty());
static_assert(parsePortable(L"Explorer Tab Manager 1\nFilm\n1\nC:\\Video").paths.size()==1);
static_assert(parsePortable(L"Explorer Tab Manager 1\nVideo\n1\n\\\\host\\share").paths.size()==1);
static_assert(parsePortable(L"Explorer Tab Manager 1\nVideo\n0\nC:\\").paths.empty());
static_assert(parsePortable(L"Explorer Tab Manager 1\nVideo\n2\nC:\\").paths.empty());
static_assert(parsePortable(L"Explorer Tab Memory Saver 2\nVideo\n1\nC:\\").paths.empty());
static_assert(parsePortable(L"Explorer Tab Manager 1\n\n1\nC:\\").paths.empty());
static_assert(parsePortable(L"Explorer Tab Manager 1\nNew\n1\nshell:AppsFolder").paths.empty());
static_assert(!portablePath(L"C:\\test\\..\\folder"));
static_assert(!portablePath(L"\\\\.\\pipe\\name"));
static_assert(!portablePath(L"\\\\?\\C:\\Users"));
static_assert(!portablePath(L"relative"));
}
$folderCommand
// Each ASTER seat resolves its own desktop. A normal link or a running
// Explorer client must never be treated as the desktop of another process.
static_assert(folderHost(261,261,false,1)==FolderHost::Desktop);
static_assert(folderHost(261,261,false,2)==FolderHost::Desktop);
static_assert(folderHost(261,261,true,3)==FolderHost::Desktop);
static_assert(folderHost(0,261,false,1)==FolderHost::Desktop);
static_assert(folderHost(0,261,false,2)==FolderHost::None);
static_assert(folderHost(261,679,true,3)==FolderHost::Separate);
static_assert(folderHost(0,679,true,3)==FolderHost::Separate);
static_assert(folderHost(261,679,false,1)==FolderHost::None);
static_assert(folderHost(261,679,false,2)==FolderHost::None);
static_assert(folderHost(261,679,false,3)==FolderHost::None);
// Run the real polling loop against a synthetic desktop. No live Explorer
// session is needed. One folder is opened and then closed while the other
// process's folder stays open throughout.
namespace shared_test {
struct Window { DWORD pid; bool folder; };
using HWND=Window*;
struct TabMenu { constexpr void detach() {} };
struct DirectLinks { static constexpr PCWSTR name=L"tool"; };
struct Fixture {
    Window desktop{2,false}, foreign{1,true}, folder{2,true}, tool{3,false};
    HWND HWND_MESSAGE=&tool;
    int tick=0, updates=0, stop=0, WAIT_TIMEOUT=1;
    bool trusted=true;
    constexpr HWND GetShellWindow() {return tick ? &desktop : nullptr;}
    constexpr DWORD GetCurrentProcessId() {return 2;}
    constexpr DWORD GetWindowThreadProcessId(HWND h,DWORD* p) {*p=h->pid;return 1;}
    constexpr bool hasClass(HWND h,PCWSTR) {return h->folder;}
    constexpr HWND FindWindowExW(HWND parent,HWND after,PCWSTR,PCWSTR) {
        if (parent==HWND_MESSAGE) return tick==2 ? nullptr : &tool;
        if (!after) return &foreign;
        if (after==&foreign && tick>=2 && tick<=3) return &folder;
        return nullptr;
    }
    constexpr bool toolPeer(HWND h) {return trusted && h==&tool;}
    constexpr void updateControls(TabMenu&,HWND) {updates|=1<<tick;}
    constexpr int WaitForSingleObject(int,int) {return ++tick<5 ? WAIT_TIMEOUT : 0;}
    $frameOwner
    $sharedLoop
};
constexpr bool verify() {
    Fixture f;
    f.watchDesktop(nullptr);
    if (f.updates!=(1<<3)) return false;
    Fixture wrong; wrong.desktop.pid=1;
    wrong.watchDesktop(nullptr);
    if (wrong.updates || wrong.tick!=1) return false;
    Fixture blocked; blocked.trusted=false;
    blocked.watchDesktop(nullptr);
    return !blocked.updates;
}
static_assert(verify());
}
constexpr FolderCommand request(PCWSTR arg, PCWSTR extra = nullptr) {
    PCWSTR args[]{L"explorer.exe",arg,extra};
    return folderCommand(extra ? 3 : 2, args);
}
static_assert(request(L"C:\\").path == L"C:\\");
static_assert(request(L"S:\\A B\\").path == L"S:\\A B");
static_assert(!request(L"S:\\A B").select);
static_assert(request(L"/select,C:\\Folder\\item.txt").select);
static_assert(request(L"/SELECT,",L"S:\\A B\\a,b.jpg").path == L"S:\\A B\\a,b.jpg");
static_assert(request(L"/select,C:\\").path.empty());
static_assert(request(L"/select,").path.empty());
static_assert(request(L"/select,C:\\one",L"D:\\two").path.empty());
static_assert(request(L"/factory,{123}",L"-Embedding").path.empty());
static_assert(request(L"/separate",L"D:\\two").path.empty());
static_assert(request(L"shell:Downloads").path.empty());
static_assert(request(L"\\\\server\\share").path.empty());
static_assert(request(L"D:\\a\\..\\b").path.empty());
static_assert(request(L"D:\\a\\b",L"/other").path.empty());
static_assert(localPath(L"C:\\"));
static_assert(localPath(L"S:\\Folder with spaces\\Files"));
static_assert(!localPath(L"C:relative"));
static_assert(!localPath(L"\\\\server\\folder"));
static_assert(!localPath(L"file:///C:/folder"));
static_assert(!localPath(L"C:\\f:stream"));
static_assert(!localPath(L"C:\\path\" -arg"));
constexpr bool IsWindowEnabled(HWND){return true;}
constexpr bool IsWindowVisible(HWND){return true;}
constexpr bool usableFrame(HWND){return true;}
constexpr bool IsIconic(HWND){return false;}
constexpr bool presentFolder(HWND,const Tab&,bool){return true;}
constexpr auto captureHistory(const std::vector<Tab>&,const std::vector<TabHistory>&){return std::vector<TabHistory>();}
struct SessionFiles {
    bool sessionWriteFailed=false;
    Locations primary, previous;
    DWORD active=0, oldActive=0;
    unsigned writes=0;
    bool archiveFails=false, rescue=false;
    constexpr bool archiveSession(const std::wstring&,const Locations& paths,DWORD index,bool emergency){
        rescue=emergency;
        return !archiveFails && saveSession(L"saved.previous",paths,index);
    }
    constexpr Locations loadSession(PCWSTR, DWORD& index){index=active; return primary;}
    constexpr bool saveSession(PCWSTR path,const Locations& folders,DWORD index){
        ++writes;
        if(std::wstring(path)==L"saved.previous"){previous=folders;oldActive=index;}
        else if(std::wstring(path)==L"saved"){primary=folders;active=index;}
        else throw 1;
        return true;
    }
$persist
};
constexpr bool preserveBackup(){
    SessionFiles files{};
    Locations full={L"A",L"Home",L"B",L"PC",L"Home"};
    files.persistSession(L"saved",full,2);
    files.persistSession(L"saved",full,2);
    if(files.writes!=1)return false;
    files.persistSession(L"saved",{L"A",L"B"},1);
    if(files.previous!=full || files.oldActive!=2)return false;
    files.persistSession(L"saved",{L"A",L"B"},0);
    files.persistSession(L"saved",{},0);
    return files.previous==full && files.oldActive==2 && files.active==0 &&
           files.primary==Locations{L"A",L"B"} && files.writes==4;
}
static_assert(preserveBackup());
constexpr bool archiveFailure(){
    SessionFiles files{};
    files.persistSession(L"saved",{L"A",L"B",L"C"},1);
    files.archiveFails=true;
    if(files.persistSession(L"saved",{L"A"},0) || !files.rescue || files.writes!=1)return false;
    if(files.primary!=Locations{L"A",L"B",L"C"} || files.active!=1)return false;
    files.archiveFails=false;
    return files.persistSession(L"saved",{L"A"},0) && files.previous.size()==3 &&
           !files.persistSession(L"saved",{L"A"},1);
}
static_assert(archiveFailure());
namespace link_test {
using ITEMIDLIST=int;
using PCIDLIST_ABSOLUTE=int;
namespace wil {
template<class T> struct unique_cotaskmem_ptr {
    int id=0;
    constexpr int get() const {return id;}
    constexpr explicit operator bool() const {return id!=0;}
};
}
struct Browser{int id;constexpr int Get() const {return id;}constexpr explicit operator bool() const {return id!=0;}};
struct Tab{HWND handle;std::wstring path;Browser browser;};
struct FolderLoad{int pidl;std::wstring dest;};
struct Driver {
    int active=2;
    int fail=0;
    bool switchAway=false;
    Locations backStack;
    constexpr auto folderId(int view){return wil::unique_cotaskmem_ptr<int>{view};}
    constexpr int activeTab(int){return active;}
    constexpr bool stopped(int){return false;}
    constexpr bool addBlankTab(IShellWindows*,int,std::vector<Tab>& tabs){
        active=3;tabs.push_back({3,L"Home",{3}});return true;
    }
    constexpr bool startLoad(std::vector<Tab>& tabs,size_t slot,const std::wstring& path,
                             int id,const Locations& history,std::vector<FolderLoad>& loads){
        if(!history.empty() || tabs[slot].handle!=active)throw 1;
        loads.push_back({id,path});
        return true;
    }
    constexpr bool finishLoad(std::vector<Tab>& tabs,const FolderLoad& load,bool removeHome){
        if(load.pidl==fail)return false;
        if(!removeHome)backStack.push_back(tabs.back().path);
        tabs.back().path=load.dest;
        if(switchAway)active=1;
        return true;
    }
$append
};
constexpr bool openLink(int fail,bool switchAway,bool useBack) {
    Driver d;d.fail=fail;d.switchAway=switchAway;
    std::vector<Tab> tabs={{1,L"A",{1}},{2,L"B",{2}}};
    HWND created=0;
    bool ok=d.appendForegroundTab(nullptr,1,tabs,L"C",42,&created,useBack?Locations{L"B"}:Locations{});
    if(tabs[0].path!=L"A" || tabs[1].path!=L"B" || tabs.size()!=3)return false;
    if(fail || switchAway)return !ok && !created;
    return ok && created==3 && tabs.back().path==L"C" &&
        (useBack?d.backStack==Locations{L"B"}:d.backStack.empty());
}
static_assert(openLink(0,false,true));static_assert(openLink(0,false,false));
static_assert(openLink(2,false,true));static_assert(openLink(42,false,true));
static_assert(openLink(0,true,true));

using FolderId=wil::unique_cotaskmem_ptr<int>;
struct Background {
    enum Mode { Normal, Rejected, Late, Changed, NavigateFailed, WrongFolder, Landing };
    Mode mode;
    int active=2, opened=0, selected=0;
    bool fallback=false;
    std::wstring view=L"B";
    struct FolderLoad{size_t slot; std::wstring from,to; Locations back; int started;};
    constexpr int activeTab(int){return active;}
    constexpr bool usableFrame(int){return true;}
    constexpr bool IsIconic(int){return false;}
    constexpr bool stopped(int){return false;}
    constexpr int GetTickCount64(){return 0;}
    constexpr size_t tabCount(int){return opened?3:2;}
    constexpr FolderId folderId(int v){return {v};}
    constexpr auto location(int id){return id==2?std::wstring(L"B"):view;}
    constexpr bool hasTabSlot(int,int child){return opened && child==3;}
    constexpr int openBackgroundTab(int,const Tab& origin,int id,const std::vector<int>& known,bool* rejected){
        if(known!=std::vector<int>{1,2} || origin.handle!=2)throw 1;
        if(mode==Rejected){*rejected=true;return 0;}
        if(mode==Late)return 0;
        opened=id;
        view=mode==WrongFolder?L"Elsewhere":mode==Landing?L"Home":id==2?L"B":L"C";
        return 3;
    }
    constexpr bool appendForegroundTab(IShellWindows*,int,std::vector<Tab>&,const std::wstring&,int,int*,const Locations&){
        fallback=true;return true;
    }
    constexpr bool registerTab(IShellWindows*,int,int child,std::vector<Tab>& tabs){
        tabs.push_back({child,view,{child}});
        if(mode==Changed)active=1;
        return true;
    }
    constexpr bool startLoad(std::vector<Tab>& tabs,size_t slot,const std::wstring& path,
                             int id,const Locations&,std::vector<FolderLoad>& loads){
        if(slot!=2 || active!=2 || id!=42 || tabs[slot].handle!=3 || view!=L"B")throw 1;
        loads.push_back({slot,view,path,{},0});
        return mode!=NavigateFailed;
    }
    constexpr bool finishLoad(std::vector<Tab>& tabs,const FolderLoad& load,bool history){
        if(active!=2 || load.slot!=2 || history)throw 1;
        tabs[load.slot].path=view=load.to;return true;
    }
    constexpr bool activateTab(int,int child,size_t slot,size_t count){
        if(active!=2 || child!=3 || slot!=2 || count!=3 || view!=L"C")throw 1;
        active=child;++selected;return true;
    }
$background
};
constexpr bool linkReady(Background::Mode mode,bool back=true){
    Background d{mode};
    std::vector<Tab> tabs{{1,L"A",{1}},{2,L"B",{2}}};
    int created=0;
    bool ok=d.appendTab(nullptr,1,tabs,L"C",42,&created,back?Locations{L"B"}:Locations{});
    if(tabs[0].path!=L"A" || tabs[1].path!=L"B")return false;
    if(mode==Background::Rejected)return ok && d.fallback && !d.selected;
    if(d.fallback)return false;
    if(mode!=Background::Normal && mode!=Background::Landing)return !ok && !created && !d.selected;
    return ok && created==3 && d.opened==(back?2:42) && d.selected==1 && tabs.back().path==L"C";
}
static_assert(linkReady(Background::Normal));
static_assert(linkReady(Background::Normal,false));
static_assert(linkReady(Background::Landing));
static_assert(linkReady(Background::Rejected));
static_assert(linkReady(Background::Late));
static_assert(linkReady(Background::Changed));
static_assert(linkReady(Background::NavigateFailed));
static_assert(linkReady(Background::WrongFolder));
}
$plan
$session
    Locations offline;
    constexpr Locations unavailableFolders(const Locations&,const Locations&){return offline;}
    constexpr size_t tabCount(HWND) const {return fake.size();}
    bool onDemand=false;
    std::vector<Tab> fake;
    unsigned calls=0;
    bool confirmedLanding=false;
    constexpr bool confirmLanding(HWND,const Tab&){return confirmedLanding;}
    DWORD clock=1000;
    Locations disk;
    constexpr ULONGLONG GetTickCount64(){return clock;}
    unsigned scans=0,prepares=0;
    constexpr auto readTabs(IShellWindows*,int){++scans;return fake;}
    constexpr auto readInitial(IShellWindows*,int){++scans;return fake;}
    constexpr void prepareFolders(const Locations&,const Locations&){++prepares;}
    constexpr void presentWhileChecking(HWND,std::vector<Tab>&,const std::wstring&){}
    bool restoreSuccess=false;
    constexpr HWND activeTab(int){return fake.back().handle;}
    constexpr bool activateTab(int,int,size_t,size_t){return true;}
    constexpr void persistSession(const std::wstring& path,const Locations& folders,DWORD){if(path==L"saved")disk=folders;}
    bool resumed=false;
    constexpr bool restore(IShellWindows*,HWND,const Locations&,DWORD,std::vector<Tab>,const std::vector<TabHistory>&,bool append,std::vector<HWND>& order,bool resume,HWND& shown){
        if ((calls>0)!=append)throw 1;
        resumed=resume;
        ++calls;
        if(!restoreSuccess)return false;
        order.clear();fake.clear();
        for(size_t i=0;i<expected.size();++i){
            order.push_back(static_cast<int>(i+1));
            fake.push_back({order.back(),expected[i]});
        }
        shown=order.back();
        return true;
    }
    constexpr void observe(){clock+=2000;tick(nullptr,{1});}
    bool sessionWriteFailed=false;
    unsigned commits=0;
    constexpr bool saveCurrent(const Locations& folders,DWORD slot,bool=false){
        ++commits;persistSession(filePath,folders,slot);return true;
    }
$methods
$($journal.Replace('struct TabJournal {','struct TabJournal { Locations closed; constexpr void recordClosed(const std::wstring& path){closed.push_back(path);}'))
};
namespace link_test {
struct SingleTab: Background {
    constexpr SingleTab():Background{Normal}{}
    constexpr FolderId resolveFolder(const std::wstring& path,bool){return {path==L"C"?42:0};}
    constexpr int openBackgroundTab(int frame,const Tab& origin,int id,const std::vector<int>& known){
        bool rejected=false;
        return Background::openBackgroundTab(frame,origin,id,known,&rejected);
    }
    constexpr bool activateTab(int,int child,size_t i,size_t n){
        if(i>=n || child!=static_cast<int>(i+1))throw 1;
        active=child;return true;
    }
$single
};
constexpr bool duplicateTab(){
    SingleTab d;
    std::vector<Tab> tabs{{1,L"C",{1}},{2,L"B",{2}}};
    if (!d.addMissing(nullptr,1,tabs,{L"C"},0,true) || d.active!=3 || tabs.size()!=3)return false;
    d.active=2;
    if (!d.addMissing(nullptr,1,tabs,{L"C"},0) || d.active!=1 || tabs.size()!=3)return false;
    d.active=2;
    return d.addMissing(nullptr,1,tabs,{L"C",L"C"},1) && d.active==3 && tabs.size()==3;
}
static_assert(duplicateTab());
}
constexpr bool closedTabJournal() {
    TabJournal journal;
    journal.observe(1,{1,2,3},{L"A",L"B",L"C"},1,1000);
    journal.observe(1,{1,2,3},{L"A",L"B",L"C"},2,1100);
    if(journal.recent!=std::vector<int>{2,3})return false;
    journal.observe(1,{1,3},{L"A",L"C"},1,1250);
    if(journal.closed!=Locations{L"B"} || journal.recent!=std::vector<int>{3})return false;
    journal.observe(1,{1,3},{L"A",L"C"},1,1300);
    if(journal.closed.size()!=1 || journal.saveAt!=1700)return false;
    journal.observe(2,{4},{L"D"},0,2300);
    return journal.closed==Locations{L"B"} && journal.recent==std::vector<int>{4};
}
static_assert(closedTabJournal());

constexpr bool deferredFolders(){
    DeferredTabs d;
    d.begin({L"A",L"B",L"B",L"C"},{L"C",L"B"});
    d.update({1,2},{L"C",L"B"});
    if(d.sleeping!=Locations{L"A",L"B"})return false;
    d.update({1,2,3},{L"C",L"B",L"A"});
    if(d.complete({L"C",L"B",L"A"})!=Locations{L"C",L"B",L"A",L"B"})return false;
    d.update({1,2,3,4},{L"C",L"B",L"A",L"B"});
    return d.sleeping.empty();
}
static_assert(deferredFolders());
constexpr auto sample(){
    Session s{};s.filePath=L"saved";s.restoreOnOpen=true;
    s.disk=s.pending={L"A",L"B",L"C",L"D",L"E",L"F",L"G",L"H"};
    s.savedIndex=7;s.fake={{1,L"H"}};return s;
}
constexpr bool interrupted(int passes) {
    auto s=sample();auto original=s.disk;
    for(int i=0;i<passes;i++)s.observe();
    if(s.pending.empty() || s.calls>3)return false;
    s.tick(nullptr,{});
    return s.pending==original && s.disk==original && s.savedIndex==7;
}
constexpr bool reopenFromHome(int passes) {
    auto s=sample();
    s.fake={{1,L"Home"}};
    auto original=s.disk;
    for(int i=0;i<passes;i++)s.observe();
    s.tick(nullptr,{});
    if(s.pending!=original || s.disk!=original || s.savedIndex!=7)return false;
    auto calls=s.calls;
    s.calls=0;
    s.observe();s.observe();
    if(!calls || calls>3 || s.calls!=1 || s.pending.empty())return false;
    s.fake.clear();
    for(int i=0;i<8;i++)s.fake.push_back({i+1,original[i]});
    s.observe();s.observe();
    return s.disk==original && s.pending.empty() && s.snapshot==original && s.activeIndex==7;
}
constexpr bool recovered(){
    auto s=sample();
    s.observe();s.observe();if(s.calls!=1||s.pending.empty())return false;
    s.fake.push_back({2,L"A"});s.observe();s.observe();if(s.calls!=2||s.pending.empty())return false;
    for(int i=1;i<7;i++)s.fake.push_back({i+2,s.disk[i]});
    s.observe();if(s.pending.empty())return false;
    s.observe();return s.disk.size()==8 && s.pending.empty() && s.snapshot.size()==8;
}
constexpr bool addNew(){
    auto s=sample();s.fake={{1,L"new"}};
    for(int i=0;i<10;i++)s.observe();
    s.tick(nullptr,{});
    return s.disk.size()==9 && s.disk.back()==L"new";
}
constexpr bool closingStrip(bool confirm, bool immediateReopen) {
    auto s=sample();
    auto original=s.disk;
    s.fake.clear();
    for(int i=0;i<8;i++)s.fake.push_back({i+1,original[i]});
    s.observe();s.observe();
    if(s.snapshot!=original || !s.pending.empty())return false;
    s.fake.resize(2);
    s.observe();
    s.clock+=90;
    s.tick(nullptr,{1});
    if(s.snapshot!=original)return false;
    if(confirm)s.observe();
    s.fake={{10,L"Home"}};
    if(immediateReopen)s.tick(nullptr,{2});
    else s.tick(nullptr,{});
    if(confirm)return s.disk==Locations{L"A",L"B"} && s.savedIndex==1;
    return s.disk==original && s.pending==original && s.savedIndex==7;
}
static_assert(closingStrip(false,false));static_assert(closingStrip(false,true));
static_assert(closingStrip(true,false));static_assert(closingStrip(true,true));
static_assert(interrupted(1));static_assert(interrupted(2));static_assert(interrupted(5));static_assert(interrupted(10));
constexpr bool failedRestoreResumesSaving(){
    auto s=sample();
    s.pending=s.disk={L"A",L"Search Results in folder"};
    s.savedIndex=0;
    s.fake={{1,L"A"}};
    for(int i=0;i<10;i++)s.observe();
    if(s.calls!=3 || s.restoreOnOpen || s.snapshot!=Locations{L"A"} ||
       s.deferred.sleeping!=Locations{L"Search Results in folder"})return false;
    s.fake.push_back({2,L"new"});
    s.observe();
    if(!s.pending.empty() || !s.saveLive(s.snapshot,s.activeIndex) ||
       s.disk!=Locations{L"A",L"new",L"Search Results in folder"})return false;
    s.fake.push_back({3,L"Search Results in folder"});
    s.observe();
    if(!s.deferred.sleeping.empty())return false;
    s.tick(nullptr,{});
    return s.disk.size()==3 && s.savedIndex==2 && s.calls==3;
}
constexpr bool failedRestoreProtectsOrder(){
    auto s=sample();
    auto original=s.disk;
    s.fake={{1,L"Home"}};
    for(int i=0;i<10;i++)s.observe();
    if(s.restoreOnOpen || !s.saveLive(s.snapshot,s.activeIndex) || s.disk!=original)return false;
    s.tick(nullptr,{});
    return s.pending==original && s.savedIndex==7 && s.deferred.sleeping.empty();
}
static_assert(failedRestoreResumesSaving());
static_assert(failedRestoreProtectsOrder());
constexpr bool closeDuringFinalRetry(){
    auto s=sample();
    s.fake={{1,L"new"}};
    for(int i=0;i<8 && s.calls<3;i++)s.observe();
    if(s.calls!=3)return false;
    s.clock+=100;
    s.tick(nullptr,{1});
    s.clock+=100;
    s.tick(nullptr,{1});
    if(!s.restoreOnOpen || s.clock>=s.retryAt)return false;
    auto original=s.disk;
    s.tick(nullptr,{});
    original.push_back(L"new");
    return s.disk==original && s.savedIndex==7;
}
static_assert(closeDuringFinalRetry());
constexpr bool priorityLaunch() {
    auto s=sample();
    s.confirmedLanding=true;
    s.savedIndex=2;
    s.fake={{1,L"Home"}};
    s.observe();
    if(s.calls!=1 || s.requested!=L"C" || s.expected!=s.disk)return false;
    s.tick(nullptr,{});
    return s.savedIndex==2 && s.disk==s.pending;
}
static_assert(priorityLaunch());
constexpr bool confirmedRestore(int size,bool mismatch){
    auto s=sample();
    s.pending.clear();
    for(int i=0;i<size;i++)s.pending.push_back(i%3==0?L"A":i%3==1?L"B":L"C");
    s.disk=s.pending;
    s.savedIndex=size-1;
    s.fake={{1,L"Home"}};
    s.restoreSuccess=s.confirmedLanding=true;
    s.observe();
    if(s.calls!=1 || s.scans!=1 || s.prepares!=1 || s.presented!=size || s.snapshot.size())return false;
    s.clock+=12;
    s.tick(nullptr,{1});
    if(s.scans!=1)return false;
    if(mismatch){s.fake.pop_back();s.restoreSuccess=false;}
    s.clock+=30;
    s.tick(nullptr,{1});
    if(mismatch){
        if(!s.restoreOnOpen || s.pending.empty() || !s.snapshot.empty())return false;
        s.tick(nullptr,{});
        return s.disk.size()==static_cast<size_t>(size) && s.savedIndex==static_cast<DWORD>(size-1);
    }
    return !s.restoreOnOpen && s.scans==2 && s.snapshot==s.disk && s.activeIndex==s.savedIndex &&
        s.firstActivation.size()==s.snapshot.size()-1 &&
        std::find(s.firstActivation.begin(),s.firstActivation.end(),size)==s.firstActivation.end();
}
static_assert(confirmedRestore(8,false));
static_assert(confirmedRestore(16,false));
static_assert(confirmedRestore(64,false));
static_assert(confirmedRestore(16,true));
static_assert(reopenFromHome(2));static_assert(reopenFromHome(10));
static_assert(recovered());static_assert(addNew());
static_assert(missingFolders({L"C",L"C",L"B"},{L"B",L"C"}).size()==1);
static_assert(planRestore({L"C",L"S",L"T"},1,L"T").select==2);
static_assert(planRestore({L"C",L"S",L"T"},1,L"new").select==3);
static_assert(planRestore({L"C",L"S",L"T"},1,L"Home").select==1);
static_assert(planRestore({L"C",L"S",L"T"},1,L"new",true).select==1);
static_assert(planRestore({L"C",L"S",L"T"},1,L"new",true).folders.size()==3);

constexpr bool reloadOnHome(){
    auto s=sample();
    s.restoreOnOpen=false;
    auto original=s.disk;
    s.fake={{1,L"Home"}};
    s.observe();s.observe();
    if(!s.snapshot.empty() || s.calls)return false;
    s.tick(nullptr,{});
    return s.disk==original && s.pending==original && s.savedIndex==7 && s.restoreOnOpen;
}
constexpr bool reloadDeferred(){
    auto s=sample();
    s.restoreOnOpen=false;
    s.onDemand=true;
    s.fake={{1,L"H"},{2,L"B"}};
    s.observe();s.observe();
    if(s.snapshot.size()!=2 || s.deferred.sleeping.size()!=6 || s.calls)return false;
    s.tick(nullptr,{});
    return s.savedIndex==1 && s.disk==Locations{L"H",L"B",L"A",L"C",L"D",L"E",L"F",L"G"};
}
constexpr bool deferredEarlyClose(){
    auto s=sample();
    auto original=s.disk;
    s.onDemand=true;
    s.confirmedLanding=true;
    s.fake={{1,L"Home"}};
    s.observe();
    if(s.calls!=1 || s.pending!=Locations{L"H"} || s.deferred.sleeping.size()!=7)return false;
    s.tick(nullptr,{});
    return s.deferred.sleeping.empty() && s.disk==original &&
           s.pending.size()==original.size() && missingFolders(original,s.pending).empty() &&
           s.pending[s.savedIndex]==L"H";
}
constexpr bool interruptedHandoff(){
    auto s=sample();
    auto original=s.disk;
    s.expected=original;
    s.snapshot=original;
    s.snapshot.front()=s.snapshot.back();
    s.activeIndex=0;
    s.closeWindow();
    return s.pending==original && s.disk==original && s.savedIndex==7;
}
constexpr bool onDemandExplicitLaunch(){
    auto s=sample();
    s.onDemand=true;
    s.fake={{1,L"Home"}};
    s.observe();
    s.fake={{1,L"new"}};
    s.observe();s.observe();
    if(s.calls || s.snapshot!=Locations{L"new"} || s.deferred.sleeping!=s.disk)return false;
    s.tick(nullptr,{});
    return s.disk.size()==9 && s.disk[0]==L"new" && s.savedIndex==0;
}
static_assert(reloadOnHome());
constexpr bool singleHomeAfterBurst(){
    auto s=sample();
    s.pending=s.disk={L"Portable"};
    s.savedIndex=0;
    s.restoreOnOpen=false;
    s.fake={{1,L"Home"}};
    s.observe();s.observe();
    if(!s.snapshot.empty() || s.pending!=s.disk)return false;
    s.tick(nullptr,{});
    if(s.disk!=Locations{L"Portable"})return false;
    s.restoreSuccess=s.confirmedLanding=true;
    s.tick(nullptr,{1,2,3,4,5,6,7,8,9,10,11,12,13});
    if(!s.multiple || s.calls)return false;
    s.observe();s.observe();
    return !s.multiple && s.calls==1 && s.snapshot==Locations{L"Portable"};
}
static_assert(singleHomeAfterBurst());
static_assert(reloadDeferred());
constexpr bool reloadUnavailable(){
    auto s=sample();
    s.restoreOnOpen=false;
    s.fake={{1,L"A"}};
    s.offline={L"offline"};
    s.pending=s.disk={L"A",L"offline",L"removed"};
    s.observe();s.observe();
    if(s.deferred.sleeping!=s.offline || !s.pending.empty())return false;
    s.tick(nullptr,{});
    return s.disk==Locations{L"A",L"offline"} && s.savedIndex==0 && s.commits==1;
}
constexpr bool interruptedDeferred(){
    auto s=sample();
    s.pending=s.expected={L"A",L"B"};
    s.deferred.sleeping={L"C",L"C"};
    s.savedIndex=1;
    s.snapshot={L"A"};
    s.activeIndex=0;
    s.closeWindow(true);
    if(s.disk!=Locations{L"A",L"B",L"C",L"C"} || s.pending!=s.disk ||
       s.savedIndex!=1 || !s.deferred.sleeping.empty() || s.commits!=1)return false;
    s.clearWindow();
    s.closeWindow(true);
    return s.pending==s.disk && s.disk.size()==4 && s.savedIndex==1 && s.commits==2;
}
static_assert(reloadUnavailable());
static_assert(interruptedDeferred());
static_assert(deferredEarlyClose());
static_assert(interruptedHandoff());
static_assert(onDemandExplicitLaunch());
constexpr bool resumeAfterDelay(){
    auto s=sample();
    s.confirmedLanding=true;
    s.fake={{1,L"Home"}};
    s.observe();
    if(s.calls!=1 || s.resumed)return false;
    s.fake={{1,L"H"},{2,L"B"},{3,L"C"}};
    s.observe();s.observe();
    if(s.calls!=2 || !s.resumed)return false;
    s.fake[1].path=L"changed";
    s.observe();s.observe();
    return s.calls==3 && !s.resumed;
}
static_assert(resumeAfterDelay());
static_assert(pendingHandoff({L"A",L"B",L"C"},2,{L"C",L"B",L"C"},1,1));
static_assert(!pendingHandoff({L"A",L"B",L"C"},2,{L"C",L"B"},7,1));
static_assert(!pendingHandoff({L"A",L"B",L"C"},2,{L"C",L"X"},1,1));

constexpr bool stableOrder(){
    auto s=sample();
    std::vector<Tab> tabs{{1,L"A"},{2,L"B"},{3,L"C"}};
    s.keepOrder(tabs);
    std::rotate(tabs.begin(),tabs.begin()+2,tabs.end());
    s.keepOrder(tabs);
    return tabs[0].handle==1 && tabs[1].handle==2 && tabs[2].handle==3;
}
static_assert(stableOrder());
constexpr bool offlineRestore() {
    auto s=sample();
    s.disk=s.pending={L"offline",L"A",L"offline",L"B"};
    s.fake={{1,L"Home"}};
    s.savedIndex=3;
    s.offline={L"offline",L"offline"};
    s.confirmedLanding=true;
    s.observe();
    if(s.pending!=Locations{L"A",L"B"} || s.savedIndex!=1 || s.requested!=L"B")return false;
    s.fake={{1,L"A"},{2,L"B"}};
    s.observe();s.observe();
    if(s.restoreOnOpen || s.deferred.sleeping.size()!=2)return false;
    s.fake.push_back({3,L"offline"});
    s.observe();
    if(s.deferred.sleeping.size()!=1)return false;
    s.tick(nullptr,{});
    return s.disk==Locations{L"A",L"B",L"offline",L"offline"} && s.savedIndex==2;
}
static_assert(offlineRestore());
constexpr bool allOffline() {
    auto s=sample();
    s.fake={{1,L"Home"}};
    s.offline=s.pending;
    s.confirmedLanding=true;
    s.observe();s.observe();
    if(s.calls || s.restoreOnOpen || s.deferred.sleeping!=s.offline)return false;
    s.tick(nullptr,{});
    return missingFolders(s.offline,s.disk).empty();
}
static_assert(allOffline());
// Each cycle exercises the production close, reopen, debounce and restore
// logic. A synthetic ShellWindows supplies the observed view and active HWND.
constexpr bool roundTrip(int cycle) {
    auto s=sample();
    s.fake.clear();s.pending.clear();
    for(int i=0;i<10+cycle%21;++i) {
        auto p=i%4==0?L"Repeat":i%3==0?L"Media":i%2==0?L"Work":L"Photos";
        s.fake.push_back({i+1,p});
        s.pending.push_back(p);
    }
    s.savedIndex=s.pending.size()-1;
    auto before=s.pending;
    auto open=s.fake;
    s.observe();s.observe();
    if(s.snapshot!=before || s.activeIndex!=before.size()-1)return false;
    if(cycle%2){s.fake.resize(2);s.observe();}
    s.tick(nullptr,{});
    if(s.disk!=before || s.savedIndex!=before.size()-1)return false;
    s.fake={{99,L"Home"}};s.confirmedLanding=true;s.observe();
    if(s.calls!=1 || s.expected!=before || s.requestedSlot!=before.size()-1)return false;
    if(cycle%3==0) {
        s.tick(nullptr,{});
        if(s.disk!=before)return false;
        s.calls=0;s.observe();
    }
    s.fake=open;s.observe();s.observe();
    return s.snapshot==before && s.pending.empty() && s.activeIndex==before.size()-1;
}
$((0..99 | ForEach-Object { "static_assert(roundTrip($_));" }) -join [Environment]::NewLine)
"@ | & $Compiler -std=c++23 -fsyntax-only -x c++ -
if ($LASTEXITCODE -ne 0) { throw 'Session regression checks failed.' }
Write-Output 'Session regression checks passed.'

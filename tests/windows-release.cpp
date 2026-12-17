// Appended to the mod by windows-release.ps1. No shell windows are opened.
#include <cstdio>
static bool accountAllowed(PCWSTR){return true;}
static void loadTabSetting() {
    Preferences p;
    p.read();
    activeBindings=p.keys;
    activeExclusions=p.rules;
}
#define REQUIRE(x) do { if (!(x)) { std::printf("Check failed: %s\n", #x); return __LINE__; } } while(0)

static bool inspect(PickerPanel& p, const char* preview, int column = 0, int footer = 0) {
    RECT client{};
    if (!p.window || !GetClientRect(p.window, &client)) return false;
    if (client.right < p.px(p.width)-8 || client.bottom < p.px(p.height)-8) {
        std::printf("Small client %ld x %ld expected %d x %d\n",client.right,client.bottom,p.px(p.width),p.px(p.height));
        return false;
    }
    std::vector<RECT> controls;
    for (auto h = GetWindow(p.window,GW_CHILD); h; h=GetWindow(h,GW_HWNDNEXT)) {
        if (!IsWindowVisible(h)) continue;
        RECT r{}, hit{};
        GetWindowRect(h,&r);
        MapWindowPoints(nullptr,p.window,reinterpret_cast<POINT*>(&r),2);
        if (IsRectEmpty(&r) || r.left<0 || r.top<0 || r.right>client.right || r.bottom>client.bottom) {
            std::printf("Control outside the panel: %d\n",GetDlgCtrlID(h));
            return false;
        }
        for (auto other : controls) if (IntersectRect(&hit,&r,&other)) {
            std::printf("Overlapping control: %d, intersection size %ld x %ld\n",GetDlgCtrlID(h),hit.right-hit.left,hit.bottom-hit.top);
            return false;
        }
        controls.push_back(r);
    }
    if (controls.size()<3) return false;
    if (!preview) return true;
    // Let DWM commit both the resized parent and its owner-drawn controls.
    for(int pass=0;pass<3;++pass) {
        MSG message{};
        while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) DispatchMessageW(&message);
        RedrawWindow(p.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
        GdiFlush();
        DwmFlush();
        Sleep(45);
    }
    BITMAPINFO bi{};
    auto& info = bi.bmiHeader;
    info.biSize=sizeof(info);
    info.biWidth=client.right;
    info.biHeight=-client.bottom;
    info.biPlanes=1;
    info.biBitCount=32;
    info.biCompression=BI_RGB;
    info.biSizeImage=client.right * client.bottom * 4;
    BITMAPFILEHEADER header{};
    header.bfType=0x4d42;
    header.bfOffBits=sizeof(header)+sizeof(info);
    header.bfSize=header.bfOffBits+info.biSizeImage;
    void* pixels=nullptr;
    auto dc=CreateCompatibleDC(nullptr);
    auto bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
    auto old=SelectObject(dc,bitmap);
    bool ok=false;
    for (int attempt=0;bitmap && attempt<6;++attempt) {
        ok=PrintWindow(p.window,dc,PW_CLIENTONLY|PW_RENDERFULLCONTENT)!=FALSE;
        GdiFlush();
        if (!ok || GetPixel(dc,p.px(column)+5,client.bottom/2)==p.bg) break;
        DwmFlush();
        Sleep(55);
    }
    if(ok) {
        for(int y=5;y<client.bottom-2 && ok;++y) {
            if(abs(y-(client.bottom-p.px(footer?footer:column?52:IsWindowVisible(p.list)?96:56)))<3)continue;
            auto base=static_cast<const BYTE*>(pixels)+4*(client.right*y+p.px(column)+5);
            ok=RGB(base[2],base[1],base[0])==p.bg;
            if(!ok) std::printf("Unexpected pixel at y=%d of %ld, col=%d, background %lu actual %lu\n",y,client.bottom,column,p.bg,RGB(base[2],base[1],base[0]));
        }
    }
    if (!ok && bitmap) {
        auto f=std::fopen("panel-failed.bmp","wb");
        if (f) {
            std::fwrite(&header,sizeof(header),1,f);
            std::fwrite(&info,sizeof(info),1,f);
            std::fwrite(pixels,info.biSizeImage,1,f);
            std::fclose(f);
        }
    }
    if (ok) {
        auto f=std::fopen(preview,"wb");
        ok=f && std::fwrite(&header,sizeof(header),1,f)==1 && std::fwrite(&info,sizeof(info),1,f)==1
             && std::fwrite(pixels,info.biSizeImage,1,f)==1;
        if (f) std::fclose(f);
    }
    SelectObject(dc,old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    return ok;
}

static bool testPins() {
    PCWSTR key=L"Software\\ExplorerTabManagerTests\\{D2E124C2-F044-4027-9E42-4F4C9116DABF}";
    Session state(L"",false,key);
    HWND a=reinterpret_cast<HWND>(1), b=reinterpret_cast<HWND>(2);
    HWND c=reinterpret_cast<HWND>(3), d=reinterpret_cast<HWND>(4);
    std::vector<HWND> tabs={a,b,c,d};
    Locations paths={L"C:\\Music",L"C:\\Photos",L"C:\\Music",L"C:\\Work"};
    state.pins={paths[2],paths[3]};
    state.pinnedHandles={c,d};
    matchPins(state,tabs,paths);
    if (state.pinnedHandles!=std::vector<HWND>{c,d}) return false;
    paths[2]=L"C:\\Media";
    matchPins(state,tabs,paths);
    if (state.pinnedHandles.front()!=c) return false;
    state.clearWindow();
    if (!state.pinnedHandles.empty()) return false;
    paths[2]=paths[0];
    state.pins={paths[3],paths[0],paths[0]};
    matchPins(state,tabs,paths);
    if (state.pinnedHandles!=std::vector<HWND>{d,a,c}) return false;
    const DWORD positions[]={1,3,2,0};
    for (DWORD selected=0; selected<4; ++selected) {
        auto target=paths;
        auto slot=selected;
        pinsFirst(target,state.pins,slot);
        if (target!=Locations{paths[3],paths[0],paths[2],paths[1]} ||
            slot!=positions[selected] || target[slot]!=paths[selected]) return false;
    }
    auto missing=Locations{paths[1]};
    DWORD slot=0;
    pinsFirst(missing,state.pins,slot);
    return missing==Locations{paths[1]} && slot==0;
}

static bool testPinRequests() {
    PCWSTR key=L"Software\\ExplorerTabManagerTests\\{CC284BBB-5028-46F9-98B6-553F36D05053}";
    Session s(L"menu-test.bin",false,key);
    HWND a=reinterpret_cast<HWND>(1), b=reinterpret_cast<HWND>(2);
    HWND c=reinterpret_cast<HWND>(3), gone=reinterpret_cast<HWND>(4);
    s.strip={a,b,c};
    s.snapshot={L"C:\\Music",L"C:\\Photos",L"C:\\Music"};
    s.activeIndex=1;
    auto apply=[&](HWND tab,PinChange change) {
        return changePin(s,s.strip,s.snapshot,tab,change);
    };
    if (!apply(c,PinChange::Pin) || s.pinnedHandles!=std::vector<HWND>{c} ||
        s.pins!=Locations{s.snapshot[2]} || s.activeIndex!=1) return false;
    if (apply(c,PinChange::Pin) || apply(a,PinChange::Unpin) ||
        apply(gone,PinChange::Pin) || apply(nullptr,PinChange::Unpin)) return false;
    if (!apply(a,PinChange::Pin) || s.pinnedHandles!=std::vector<HWND>{c,a}) return false;
    std::swap(s.strip[0],s.strip[2]);
    if (!apply(c,PinChange::Unpin) || s.pinnedHandles!=std::vector<HWND>{a} ||
        apply(c,PinChange::Unpin) || s.strip[s.activeIndex]!=b) return false;
    Session loaded(s.filePath,false,key);
    if (loaded.pins!=Locations{s.snapshot[2]}) return false;
    // A stale entry must not pin the tab that took over the same visual index.
    s.strip[2]=gone;
    if (apply(a,PinChange::Unpin) || apply(a,PinChange::Pin)) return false;
    s.strip[2]=a;
    if (!apply(a,PinChange::Toggle) || !s.pins.empty() || !s.pinnedHandles.empty()) return false;
    return Session(s.filePath,false,key).pins.empty();
}

int main(){
    static_assert(!supportsNativeStrip(0) && !supportsNativeStrip(26100) && !supportsNativeStrip(26200) && supportsNativeStrip(26300));
    REQUIRE(testPins());
    std::puts("Pin identity, duplicate folders, navigation, restart and workspace order passed");
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const std::wstring file=L"sample.bin";
    PCWSTR testKey=L"Software\\ExplorerTabManagerTests\\{2B8BFC93-7206-44BA-BD15-E2622AF0FDC3}";
    keepHistory=true; autoSave=true; tabShortcuts=true; useWorkspaces=true; openFoldersInTabs=true;
    REQUIRE(testPinRequests());
    std::puts("Background pin/unpin, duplicate tabs, stale commands, reordering and pin persistence passed");
    DWORD active=0;
    Locations paths={L"C:\\Samples\\Photos",L"C:\\Samples\\Documents",
                     L"C:\\Samples\\Photos",L"C:\\Samples\\Media"};
    Session upgrade(file,true,testKey);
    REQUIRE(upgrade.pending==paths && upgrade.savedIndex==2);
    std::puts("0.3.0 DPAPI fixture: duplicate, order and active slot preserved");
    for(int n=0;n<100;++n) {
        auto expected=paths;
        for(int i=0;i<6+n%21;++i) expected.push_back(L"C:\\Samples\\Folder "+std::to_wstring(i));
        auto slot=static_cast<DWORD>((n*7)%expected.size());
        Session closing(file,false,testKey);
        closing.snapshot=expected;
        closing.activeIndex=slot;
        closing.closeWindow();
        REQUIRE(!sessionWriteFailed);
        Session reopening(file,true,testKey);
        REQUIRE(reopening.pending==expected && reopening.savedIndex==slot);
        REQUIRE(loadSession(file.c_str(),active)==expected && active==slot);
    }
    std::puts("100 encrypted close/reopen cycles passed");
    auto fallback=loadSession(L"sample.bin.previous",active);
    REQUIRE(!fallback.empty());
    BYTE fragment[]={0x10,0x20};
    REQUIRE(atomicWrite(file.c_str(),fragment,2));
    Session recovery(file,true,testKey);
    REQUIRE(recovery.pending==fallback && recovery.savedIndex==active);
    REQUIRE(persistSession(file,paths,0));
    REQUIRE(!persistSession(file,{},0) && sessionWriteFailed);
    REQUIRE(persistSession(file,paths,0) && !sessionWriteFailed);
    REQUIRE(!loadSession(L"sample.bin.rescue",active).empty());
    std::puts("Truncated primary, fallback, emergency copy and save status passed");
    REQUIRE(writeSpaces(file,{{0,L"Main"},{1,L"Design"},{2,L"Research"}},0));
    REQUIRE(verifiedWrite(workspaceFile(file,1),{L"C:\\Samples\\Design",L"C:\\Samples\\Assets"},0));
    REQUIRE(verifiedWrite(workspaceFile(file,2),{L"C:\\Samples\\Papers"},0));
    Session design(file,false,testKey);
    design.workspace=1;
    Locations drawings={L"C:\\Samples\\Design",L"C:\\Samples\\Assets"};
    REQUIRE(recovery.saveCurrent(paths,2) && design.saveCurrent(drawings,1));
    REQUIRE(loadSession(file.c_str(),active)==paths && active==2);
    auto revision=catalogRevision;
    REQUIRE(design.saveCurrent(drawings,0) && catalogRevision==revision);
    REQUIRE(design.saveCurrent({drawings[1]},0) && catalogRevision!=revision);
    REQUIRE(design.saveCurrent(drawings,1));
    // Simulate a restart before the global mirror receives the new startup workspace.
    REQUIRE(writeSpaces(file,{{1,L"Design"}},1));
    Session isolated(file,true,testKey);
    REQUIRE(isolated.workspace==1 && isolated.pending==drawings && isolated.savedIndex==1);
    useWorkspaces=false;
    REQUIRE(isolated.saveCurrent(drawings,0));
    Session disabled(file,true,testKey);
    REQUIRE(disabled.pending==drawings && !disabled.savedIndex);
    useWorkspaces=true;
    REQUIRE(writeSpaces(file,{{0,L"Main"},{1,L"Design"},{2,L"Research"}},0));
    REQUIRE(recovery.saveCurrent(paths,2) && design.saveCurrent(drawings,1));
    {
        TabPicker cache;
        std::vector<Choice> old,again,fresh;
        cache.appendRecovery(old,file,true);
        REQUIRE(!old.empty() && old.front().snapshot);
        cache.appendRecovery(again,file,false);
        REQUIRE(again[0].snapshot==old[0].snapshot && !cache.recoveryChanged(file));
        REQUIRE(archiveSession(file,drawings,1,false) && cache.recoveryChanged(file));
        cache.appendRecovery(fresh,file,false);
        REQUIRE(fresh[0].snapshot!=old[0].snapshot && fresh[0].snapshot->folders==drawings);
        keepHistory=false;
        REQUIRE(cache.recoveryChanged(file));
        fresh.clear();
        cache.appendRecovery(fresh,file,false);
        REQUIRE(fresh.size()==1);
        keepHistory=true;
    }
    std::puts("Workspace startup isolation, catalog counts and recovery cache invalidation passed");
    for (int n=0;n<8;++n) {
        auto& last=n%2 ? recovery : design;
        auto& first=n%2 ? design : recovery;
        REQUIRE(first.saveCurrent(n%2 ? drawings : paths,n%2 ? 1 : 2));
        REQUIRE(last.saveCurrent(n%2 ? paths : drawings,n%2 ? 2 : 1,true));
        Session opened(file,true,testKey);
        REQUIRE(opened.workspace==last.workspace && opened.pending==(n%2 ? paths : drawings));
        REQUIRE(opened.savedIndex==(n%2 ? 2 : 1));
        REQUIRE(loadSession(workspaceFile(file,0).c_str(),active)==paths && active==2);
        REQUIRE(loadSession(workspaceFile(file,1).c_str(),active)==drawings && active==1);
    }
    // Exercise the real window coordinator with synthetic handles. In one
    // case the foreground window closes first, in another both closes arrive
    // between two scans. The latest destroy event decides which file returns.
    for (int n=0;n<8;++n) {
        recentLog.open(file);
        Session original(file,false,testKey);
        original.workspace=0;
        original.snapshot=paths;
        original.activeIndex=2;
        original.lastFrame=reinterpret_cast<HWND>(101);
        Session other(file,false,testKey);
        other.workspace=1;
        other.snapshot=drawings;
        other.activeIndex=1;
        other.lastFrame=reinterpret_cast<HWND>(102);
        TabJournal journal;
        ViewMemory memory;
        WorkspaceWindows fleet{{},original,journal,memory};
        fleet.others.push_back({other});
        auto first=n%2 ? other.lastFrame : original.lastFrame;
        auto last=n%2 ? original.lastFrame : other.lastFrame;
        fleet.focus((n&2)?last:first);
        auto candidates=std::vector<HWND>{first,last};
        fleet.filter(candidates);
        REQUIRE(candidates.size()==1 && candidates[0]==original.lastFrame);
        std::vector<HWND> expired{first,last};
        if (n&4) {
            auto liveFrame=GetDesktopWindow();
            // Use a valid visible HWND only for the lifetime check. Never
            // pass it to Explorer commands or to the session observer.
            fleet.focus(last);
            original.lastFrame=liveFrame;
            fleet.focus(first);
            expired={first};
            fleet.closeGone({liveFrame},expired);
            REQUIRE(original.lastFrame==liveFrame && fleet.others.empty());
            original.lastFrame=last;
            expired={last};
        }
        fleet.closeGone({},expired);
        REQUIRE(original.lastFrame==last && fleet.others.empty());
        fleet.update(nullptr,{});
        REQUIRE(recentLog.items.size()==2 && recentLog.items.back().group);
        REQUIRE(recentLog.items.back().paths==(n%2 ? paths : drawings));
        REQUIRE(recentLog.flush());
        recentLog.open(file);
        REQUIRE(recentLog.items.size()==2 && recentLog.items.back().slot==(n%2 ? 2 : 1));
        REQUIRE(recentLog.clear(0,localDay()));
        Session resumed(file,true,testKey);
        REQUIRE(resumed.workspace==(n%2?0:1) && resumed.pending==(n%2 ? paths : drawings));
        REQUIRE(resumed.savedIndex==(n%2?2:1));
    }
    std::puts("Separate workspace files, routing, both close orders and simultaneous closes passed");
    RecentLog hist;
    hist.open(file);
    auto day=localDay();
    for (DWORD age:{31,30,29,7,6,1,0}) {
        hist.window(paths,2);
        hist.items.back().day=day-age;
    }
    hist.push(drawings,1,true);
    hist.push({paths[0]},0,false);
    REQUIRE(hist.flush());
    hist.open(file);
    REQUIRE(hist.items.size()==9 && !hist.items.back().group && hist.items[7].paths==drawings);
    REQUIRE(hist.items[7].slot==1);
    REQUIRE(hist.clear(1,day) && hist.items.size()==6);
    REQUIRE(hist.clear(7,day) && hist.items.size()==4);
    REQUIRE(hist.clear(30,day) && hist.items.size()==2);
    hist.open(file);
    REQUIRE(hist.items.size()==2 && hist.items[0].day==day-31);
    REQUIRE(hist.clear(0,day) && missingFile(file+L".closed"));
    REQUIRE(loadSession(file.c_str(),active)==paths && active==2);
    Preferences p1,p2;
    p1.read();p1.value[3]=false;p1.rules=L"C:\\Samples\\Design|C:\\Samples\\Books";
    REQUIRE(Preferences::path()==L"fixture.settings");
    REQUIRE(validKeys(p1.keys) && p1.keys==defaultKeys());
    REQUIRE(!allowedKey(KManager,chord(MOD_CONTROL,VK_F4)));
    REQUIRE(!allowedKey(KReopen,chord(MOD_CONTROL,'W')) && allowedKey(KRename,VK_F2));
    REQUIRE(p1.encode().find(L"showWorkspaceBackground")==std::wstring::npos);
    // Generate all three previous headers independently of the current one.
    auto oldV2=p1.encode();
    REQUIRE(oldV2.starts_with(L"Explorer Tab Manager Settings 2\r\n"));
    oldV2.replace(0,ARRAYSIZE(L"Explorer Tab Manager")-1,L"Explorer Tab Memory");
    REQUIRE(p2.decode(oldV2) && p2.encode()==p1.encode());
    for (auto flag:{L"0",L"1",L"x"}) {
        auto v3=oldV2;
        v3.replace(v3.find(L"Settings 2"),10,L"Settings 3");
        v3.insert(v3.find(L"showTabManagerButton="),std::wstring(L"showWorkspaceBackground=")+flag+L"\r\n");
        p2.read();
        REQUIRE(p2.decode(v3)==(*flag!=L'x'));
        if (*flag!=L'x') REQUIRE(p2.encode()==p1.encode());
    }
    auto legacy=oldV2;
    legacy.replace(legacy.find(L"Settings 2"),10,L"Settings 1");
    legacy.erase(legacy.find(L"key.manager="),legacy.find(L"excludedFolders=")-legacy.find(L"key.manager="));
    REQUIRE(p2.decode(legacy) && p2.keys==defaultKeys());
    p1.keys[KReopen]=chord(MOD_CONTROL|MOD_SHIFT,'J');
    p1.keys[KSpaces]=0;
    REQUIRE(p1.save());
    p2.read();
    REQUIRE(p2.keys==p1.keys && p2.rules==p1.rules);
    loadTabSetting();
    REQUIRE(excludedFolder(L"C:\\Samples\\Design\\Icons") && !excludedFolder(L"C:\\Samples\\Designer"));
    REQUIRE(RestoreProbe::shareRoot(L"\\\\server\\share"));
    REQUIRE(RestoreProbe::shareRoot(L"\\\\server\\share\\"));
    REQUIRE(!RestoreProbe::shareRoot(L"\\\\server\\share\\folder"));
    REQUIRE(!RestoreProbe::shareRoot(L"\\\\server\\") && !RestoreProbe::shareRoot(L"C:\\"));
    REQUIRE(!RestoreProbe::shareRoot(L"\\\\?\\C:\\") && RestoreProbe::accessible(L"."));
    REQUIRE(writeUtf8(L"options.etms",p1.encode()));
    REQUIRE(p2.decode(readUtf8(L"options.etms")) && p1.encode()==p2.encode());
    REQUIRE(!p2.decode(L"Explorer Tab Memory Settings 1\r\n") && !p2.decode(p1.encode()+L"\r\nbad"));
    auto broken=p1;
    broken.keys[KPin]=p1.keys[KManager];
    REQUIRE(!broken.save() && !p2.decode(broken.encode()) && p2.keys==p1.keys);
    broken.keys[KPin]=chord(MOD_ALT,VK_F4);
    REQUIRE(!broken.save() && !p2.decode(broken.encode()));
    REQUIRE(!allowedKey(KReopen,'V') && !allowedKey(KReopen,chord(MOD_WIN,'T')));
    REQUIRE(allowedKey(KSearch,p1.keys[KReopen]) && keyConflict(p1.keys,KSearch,p1.keys[KReopen])==-1);
    p1.read(true); REQUIRE(p1.save());loadTabSetting();
    REQUIRE(bindings()==defaultKeys());
    std::puts("Shortcut persistence, legacy import, disabled actions and conflicts passed");
    std::puts("Encrypted closed tabs and windows, date boundaries and settings transfer passed");
    IdleRing stale{};
    REQUIRE(!stale.quiet(100,true,true) && !stale.quiet(1499,true,true));
    REQUIRE(stale.quiet(1500,true,true) && stale.quiet(1900,true,true));
    REQUIRE(!stale.quiet(2000,false,true) && !stale.quiet(6000,false,true));
    REQUIRE(!stale.quiet(6100,true,true) && !stale.quiet(7450,true,false));
    REQUIRE(!stale.quiet(9500,true,true) && stale.quiet(10900,true,true));
    REQUIRE(!stale.quiet(11000,true,false));
    std::puts("Background indicator delay, activation, completion and reuse passed");
    {
        stopEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        REQUIRE(stopEvent);
        RestoreProbe probe;
        restoreProbe=&probe;
        wchar_t local[MAX_PATH]{};
        REQUIRE(GetCurrentDirectoryW(ARRAYSIZE(local),local)<ARRAYSIZE(local));
        auto absent=std::wstring(local)+L"\\missing-test-folder";
        Locations batch{local,absent,absent,local};
        prepareFolders(batch,{});
        REQUIRE(probe.prepared && probe.paths.size()==2);
        auto thread=probe.thread.get();
        REQUIRE(WaitForSingleObject(thread,1500)==WAIT_OBJECT_0);
        auto missing=unavailableFolders(batch,{});
        REQUIRE(missing==Locations{absent} && !probe.prepared && probe.thread.get()==thread);
        prepareFolders(batch,{});
        REQUIRE(WaitForSingleObject(probe.thread.get(),1500)==WAIT_OBJECT_0);
        REQUIRE(unavailableFolders({local},{}).empty() && probe.paths.size()==1);
        restoreProbe=nullptr;
        CloseHandle(stopEvent);
        stopEvent=nullptr;
    }
    std::puts("Cold start probe reuse, changed plans, duplicates and unavailable folders passed");
    auto desk=GetDesktopWindow();
    for(int dpi: {96,120,144,168,192}) for(int dark=0;dark<2;++dark) {
        std::printf("Testing DPI %d theme %d\n",dpi,dark);
        testDpi=dpi;testDark=dark;
        onDemand=false;
        TabPicker panel;
        auto ref=reinterpret_cast<HWND>(1);
        Choice recoveryRow{Choice::Recover,L"Recovery 1",paths[0]};
        recoveryRow.index=1; recoveryRow.count=paths.size();
        recoveryRow.snapshot=std::make_shared<RecoveryCopy>(RecoveryCopy{paths,2});
        panel.open(desk,{{Choice::Current,L"1   [Pinned]  Photos",paths[0],ref,1,true},
                         {Choice::Current,L"Documents",paths[1],{},2},recoveryRow,
                         {Choice::Settings,L"Settings",{}},
                         {Choice::Current,L"Media",paths[3],{},3},
                         {Choice::Current,L"Design",L"C:\\Samples\\Design",{},4},
                         {Choice::Closed,L"Closed    Music",L"C:\\Samples\\Music"},
                         {Choice::Closed,L"Closed    Videos",L"C:\\Samples\\Videos"},
                         {Choice::Sleeping,L"On demand    Archive",L"C:\\Samples\\Archive"},
                         {Choice::WakeAll,L"Load all remaining tabs",{}},
                         {Choice::PinCurrent,L"Unpin current tab",paths[0],ref,0,true},
                         {Choice::OpenSpaces,L"Workspaces",{}},
                         {Choice::NewWindow,L"Open in a separate window",paths[0],ref},
                         {Choice::Shortcut,L"Create desktop shortcut",paths[0],ref},
                         {Choice::KeyPage,L"Keyboard shortcuts",{}}},ref,4);
        bool shot=dpi==96;
        auto withPending=panel.rows;
        auto ready=withPending;
        std::erase_if(ready,[](const Choice& row){return TabPicker::inSection(TabPicker::Deferred,row);});
        panel.open(desk,ready,ref,4);
        auto deferredButton=panel.nav[TabPicker::Deferred].button;
        REQUIRE(!IsWindowVisible(deferredButton));
        RECT closed{},recoveryButton{};
        GetWindowRect(panel.nav[TabPicker::ClosedTabs].button,&closed);
        GetWindowRect(panel.nav[TabPicker::Recovery].button,&recoveryButton);
        REQUIRE(closed.bottom==recoveryButton.top);
        REQUIRE(inspect(panel,shot?(dark?"tabs-dark.bmp":"tabs-light.bmp"):nullptr,panel.rail));
        panel.open(desk,withPending,ref,4);
        REQUIRE(IsWindowVisible(deferredButton));
        auto clickMenu=[&](int id) {
            SendMessageW(panel.nav[id].button,BM_CLICK,0,0);
        };
        auto resultCount=[&]() {return SendMessageW(panel.list,LB_GETCOUNT,0,0);};
        REQUIRE(panel.tips && SendMessageW(panel.tips,TTM_GETTOOLCOUNT,0,0)==TabPicker::ItemCount);
        REQUIRE(panel.section==TabPicker::OpenTabs && resultCount()==4 && panel.selection()==0);
        REQUIRE(!IsWindowVisible(panel.cancel) && panel.floating && IsWindowVisible(panel.dismissButton));
        REQUIRE(!(GetWindowLongPtrW(panel.window,GWL_STYLE)&WS_CAPTION));
        REQUIRE(GetWindowLongPtrW(panel.window,GWL_EXSTYLE)&WS_EX_TOOLWINDOW);
        REQUIRE(!IsWindowVisible(panel.accept));
        RECT original{},after{},row{};
        GetWindowRect(panel.window,&original);
        auto singleClick=[&](int slot) {
            SendMessageW(panel.list,LB_GETITEMRECT,slot,reinterpret_cast<LPARAM>(&row));
            auto pt=MAKELPARAM(panel.px(75),(row.top+row.bottom)/2);
            SendMessageW(panel.list,WM_LBUTTONDOWN,MK_LBUTTON,pt);
            SendMessageW(panel.list,WM_LBUTTONUP,0,pt);
        };
        singleClick(1);
        REQUIRE(panel.chosen==1 && panel.operation==TabPicker::SwitchTo);
        panel.chosen=-1;
        SendMessageW(panel.window,WM_ACTIVATE,WA_INACTIVE,0);
        REQUIRE(IsWindowVisible(panel.window));
        GetWindowRect(panel.window,&after);
        REQUIRE(EqualRect(&original,&after));
        SendMessageW(panel.list,LB_SETCURSEL,0,0);
        auto protectedMenu=panel.rowMenu(0);
        REQUIRE(protectedMenu.size()==5 && !protectedMenu.back().enabled);
        REQUIRE(std::wstring(protectedMenu[1].title)==L"Unpin tab");
        auto regular=panel.rowMenu(1);
        REQUIRE(regular.size()==5 && regular.back().enabled && regular.back().id==TabPicker::CloseRow);
        REQUIRE(panel.rowMenu(2).empty() && panel.rowMenu(6).empty() && panel.rowMenu(-1).empty());
        panel.queueRow(0,TabPicker::CloseRow);
        REQUIRE(panel.chosen==-1);
        panel.queueRow(1,TabPicker::CloseRow);
        REQUIRE(panel.chosen==1 && panel.operation==TabPicker::CloseRow && IsWindowVisible(panel.window));
        panel.chosen=-1;
        panel.operation=TabPicker::SwitchTo;
        SendMessageW(panel.window,WM_ACTIVATE,WA_INACTIVE,0);
        REQUIRE(IsWindowVisible(panel.window));
        clickMenu(TabPicker::Pins);
        REQUIRE(panel.section==TabPicker::Pins && resultCount()==1 && panel.selection()==0);
        REQUIRE(inspect(panel,nullptr));
        clickMenu(TabPicker::ClosedTabs);
        REQUIRE(resultCount()==2 && panel.selection()==6);
        REQUIRE(IsWindowVisible(panel.clearHistory));
        REQUIRE(inspect(panel,shot?(dark?"closed-dark.bmp":"closed-light.bmp"):nullptr,panel.rail));
        SetWindowTextW(panel.edit,L"videos");
        REQUIRE(resultCount()==1 && panel.selection()==7);
        SetWindowTextW(panel.edit,L"no match");
        REQUIRE(!resultCount() && !IsWindowEnabled(panel.accept));
        REQUIRE(inspect(panel,nullptr));
        clickMenu(TabPicker::Deferred);
        REQUIRE(resultCount()==2 && panel.nav[TabPicker::Deferred].count==1);
        REQUIRE(GetWindowTextLengthW(panel.edit)==0 && IsWindowEnabled(panel.accept));
        SetWindowTextW(panel.edit,L"no match");
        REQUIRE(!resultCount() && IsWindowVisible(deferredButton));
        panel.open(desk,ready,ref,4);
        REQUIRE(!IsWindowVisible(deferredButton) && panel.section==TabPicker::OpenTabs);
        REQUIRE(GetWindowTextLengthW(panel.edit)==0 && resultCount()==4);
        panel.navigate(TabPicker::Deferred);
        REQUIRE(panel.section==TabPicker::OpenTabs);
        clickMenu(TabPicker::SettingsPage);
        onDemand=true;
        panel.open(desk,ready,ref,4);
        REQUIRE(panel.settings && IsWindowVisible(deferredButton));
        clickMenu(TabPicker::Deferred);
        REQUIRE(!resultCount() && panel.section==TabPicker::Deferred);
        panel.open(desk,withPending,ref,4);
        REQUIRE(resultCount()==2 && IsWindowVisible(deferredButton));
        clickMenu(TabPicker::SettingsPage);
        onDemand=false;
        panel.open(desk,withPending,ref,4);
        REQUIRE(panel.settings && IsWindowVisible(deferredButton));
        panel.open(desk,ready,ref,4);
        REQUIRE(panel.settings && !IsWindowVisible(deferredButton));
        panel.back();
        REQUIRE(panel.section==TabPicker::OpenTabs && resultCount()==4);
        panel.open(desk,withPending,ref,4);
        REQUIRE(inspect(panel,nullptr));
        clickMenu(TabPicker::OpenTabs);
        SetWindowTextW(panel.edit,L"diagnostics");
        REQUIRE(!resultCount());
        SetWindowTextW(panel.edit,L"settings");
        REQUIRE(resultCount()==1 && panel.selection()==3);
        clickMenu(TabPicker::SettingsPage);
        REQUIRE(panel.settings && panel.rows.size()==optionCount+1);
        REQUIRE(!IsWindowVisible(panel.accept) && !IsWindowVisible(panel.cancel));
        REQUIRE(!GetDlgItem(panel.window,135) && IsWindowVisible(panel.resetPrefs));
        panel.prefs.value[4]=panel.prefs.value[5]=false;
        REQUIRE(inspect(panel,shot?(dark?"settings-dark.bmp":"settings-light.bmp"):nullptr,panel.rail));
        panel.changeOption(optionCount);
        REQUIRE(panel.editingRules && inspect(panel,nullptr));
        panel.back();
        REQUIRE(panel.settings && panel.chosen==-1);
        clickMenu(TabPicker::Recovery);
        REQUIRE(panel.section==TabPicker::Recovery && resultCount()==1 && panel.selection()==2);
        panel.apply();
        REQUIRE(panel.missingCount==1 && panel.rows[2].missing && panel.rows[2].wasActive);
        REQUIRE(inspect(panel,shot?(dark?"recovery-dark.bmp":"recovery-light.bmp"):nullptr,panel.rail));
        REQUIRE(IsWindowVisible(panel.cancel) && IsWindowVisible(panel.accept));
        panel.back();
        REQUIRE(panel.section==TabPicker::Recovery && panel.selection()==2);
        auto fixture=panel.rows;
        clickMenu(TabPicker::Keyboard);
        REQUIRE(panel.keyPage && resultCount()==KeyCount && IsWindowVisible(panel.resetKeys));
        REQUIRE(!IsWindowVisible(panel.resetPrefs) && !IsWindowVisible(panel.accept));
        REQUIRE(inspect(panel,shot?(dark?"keys-dark.bmp":"keys-light.bmp"):nullptr,panel.rail));
        singleClick(KReopen);
        REQUIRE(panel.recording==KReopen && !panel.keyReady && IsWindowVisible(panel.accept));
        panel.proposeKey(panel.prefs.keys[KPin]);
        REQUIRE(!panel.keyReady && !panel.keyError.empty() && !IsWindowEnabled(panel.accept));
        panel.proposeKey(chord(MOD_ALT,VK_F4));
        REQUIRE(!panel.keyReady);
        panel.proposeKey(chord(MOD_CONTROL|MOD_SHIFT,'J'));
        REQUIRE(panel.keyReady && IsWindowEnabled(panel.accept));
        REQUIRE(inspect(panel,shot && dark?"recording-dark.bmp":nullptr,panel.rail));
        SendMessageW(panel.cancel,BM_CLICK,0,0);
        REQUIRE(!panel.keyReady && panel.recording==-1 && panel.prefs.keys==defaultKeys());
        singleClick(KPin);
        SendMessageW(panel.clearKey,BM_CLICK,0,0);
        SendMessageW(panel.accept,BM_CLICK,0,0);
        REQUIRE(bindings()[KPin]==0 && panel.recording==-1 && panel.keyPage);
        panel.beginKey(KSearch);
        panel.proposeKey(chord(MOD_CONTROL|MOD_SHIFT,'G'));
        panel.commitKey();
        REQUIRE(bindings()[KSearch]==chord(MOD_CONTROL|MOD_SHIFT,'G'));
        panel.storeKeys(defaultKeys());
        REQUIRE(bindings()==defaultKeys() && panel.keyPage);
        clickMenu(TabPicker::SettingsPage);
        REQUIRE(panel.settings && !panel.keyPage && panel.rows.size()==optionCount+1);
        panel.back();
        panel.prepareWorkspaces(recovery,paths,2);
        auto& inside=panel.workspacePane;
        REQUIRE(!panel.spaces.window && !inside.window);
        clickMenu(TabPicker::Groups);
        REQUIRE(panel.workspacePage && panel.chosen<0 && IsWindowVisible(panel.window));
        REQUIRE(IsWindowVisible(inside.window) && GetParent(inside.window)==panel.window);
        REQUIRE((GetWindowLongPtrW(inside.window,GWL_STYLE)&WS_CHILD)!=0 && !panel.spaces.window);
        REQUIRE(!IsWindowVisible(panel.list) && !IsWindowVisible(panel.dismissButton));
        REQUIRE(IsWindowVisible(inside.dismissButton) && inside.items.size()==3 && inside.liveCopy.slot==2);
        inside.filter(inside.active);
        inside.layout();
        REQUIRE(!IsWindowVisible(inside.remove) && !IsWindowVisible(inside.accept));
        SetWindowTextW(inside.edit,L"no such workspace");
        inside.filter();
        inside.layout();
        REQUIRE(!IsWindowVisible(inside.list) && !IsWindowVisible(inside.remove) && !IsWindowVisible(inside.accept));
        SetWindowTextW(inside.edit,L"");
        inside.filter(inside.active);
        inside.layout();
        REQUIRE(IsWindowVisible(inside.list));
        GetWindowRect(panel.window,&after);
        REQUIRE(EqualRect(&original,&after) && inspect(inside,nullptr));
        REQUIRE(inspect(panel,shot?(dark?"workspace-page-dark.bmp":"workspace-page-light.bmp"):nullptr,panel.rail,96));
        SendMessageW(inside.add,BM_CLICK,0,0);
        REQUIRE(inside.mode==SpacePanel::Create && inside.fresh && inspect(inside,nullptr));
        SetWindowTextW(inside.edit,L"My drafts");
        panel.open(desk,fixture,ref,4);
        REQUIRE(inside.input()==L"My drafts" && IsWindowVisible(inside.edit));
        REQUIRE(inspect(panel,shot && dark?"workspace-name-dark.bmp":nullptr,panel.rail,56));
        SendMessageW(inside.cancel,BM_CLICK,0,0);
        SendMessageW(inside.copy,BM_CLICK,0,0);
        REQUIRE(inside.mode==SpacePanel::Create && !inside.fresh);
        SendMessageW(inside.cancel,BM_CLICK,0,0);
        SendMessageW(inside.rename,BM_CLICK,0,0);
        REQUIRE(inside.mode==SpacePanel::Rename && inspect(inside,nullptr));
        inside.page(SpacePanel::Remove,1);
        REQUIRE(inspect(inside,nullptr));
        inside.page(SpacePanel::Import);
        REQUIRE(inspect(inside,nullptr));
        clickMenu(TabPicker::Keyboard);
        REQUIRE(panel.keyPage && !IsWindowVisible(inside.window) && IsWindowVisible(panel.list));
        clickMenu(TabPicker::Groups);
        REQUIRE(panel.workspacePage && !panel.keyPage && inside.mode==SpacePanel::Browse);
        clickMenu(TabPicker::SettingsPage);
        REQUIRE(panel.settings && IsWindowVisible(panel.resetPrefs) && !IsWindowVisible(inside.window));
        clickMenu(TabPicker::OpenTabs);
        SetWindowTextW(panel.edit,L"workspaces");
        REQUIRE(resultCount()==1);
        panel.apply();
        REQUIRE(panel.workspacePage && !panel.spaces.window && IsWindowVisible(inside.window));
        MSG esc{inside.list,WM_KEYDOWN,VK_ESCAPE};
        REQUIRE(panel.key(esc) && !panel.workspacePage && !IsWindowVisible(inside.window));
        REQUIRE(resultCount()==4 && IsWindowVisible(panel.dismissButton));
        clickMenu(TabPicker::Groups);
        SendMessageW(inside.dismissButton,BM_CLICK,0,0);
        REQUIRE(!IsWindowVisible(panel.window));
        panel.open(desk,fixture,ref,4);
        REQUIRE(!panel.workspacePage && IsWindowVisible(panel.list) && !IsWindowVisible(inside.window));
        panel.open(desk,{{Choice::Current,L"Home",L"Home",ref,1},
                         {Choice::PinCurrent,L"Pin current tab",L"Home",ref},
                         {Choice::Settings,L"Settings",{}}},ref,1);
        REQUIRE(!IsWindowVisible(panel.nav[TabPicker::Groups].button));
        REQUIRE(std::wstring(panel.rowMenu(0)[1].title)==L"Pin tab");
        REQUIRE(!panel.rowMenu(0).back().enabled);
        clickMenu(TabPicker::ClosedTabs);
        REQUIRE(resultCount()==0 && panel.chosen==-1 && !IsWindowEnabled(panel.accept));
        REQUIRE(inspect(panel,nullptr));
        clickMenu(TabPicker::OpenTabs);
        REQUIRE(resultCount()==1 && panel.selection()==0);
        panel.spaces.open(desk,recovery,4);
        REQUIRE(panel.spaces.items.size()==3 && panel.spaces.floating && IsWindowVisible(panel.spaces.dismissButton));
        REQUIRE(!(GetWindowLongPtrW(panel.spaces.window,GWL_STYLE)&WS_CAPTION));
        REQUIRE(!IsWindowVisible(panel.spaces.accept));
        REQUIRE(inspect(panel.spaces,shot?(dark?"workspaces-dark.bmp":"workspaces-light.bmp"):nullptr));
        REQUIRE(panel.spaces.mode==SpacePanel::Browse);
        REQUIRE(IsWindowVisible(panel.spaces.add) && IsWindowVisible(panel.spaces.copy));
        panel.spaces.open(desk,recovery,4,{},BlankWorkspace);
        REQUIRE(panel.spaces.fresh && inspect(panel.spaces,shot && dark?"create-dark.bmp":nullptr));
        panel.spaces.page(SpacePanel::Browse);
        panel.spaces.open(desk,recovery,4,{},CopyWorkspace);
        REQUIRE(!panel.spaces.fresh && inspect(panel.spaces,nullptr));
        panel.spaces.open(desk,recovery,4);
        SendMessageW(panel.dismissButton,BM_CLICK,0,0);
        REQUIRE(!IsWindowVisible(panel.window));
        panel.spaces.page(SpacePanel::Rename,1);
        REQUIRE(inspect(panel.spaces,nullptr));
        panel.spaces.page(SpacePanel::Remove,1);
        REQUIRE(inspect(panel.spaces,nullptr));
        panel.spaces.page(SpacePanel::Import);
        REQUIRE(inspect(panel.spaces,nullptr));
        SendMessageW(panel.spaces.dismissButton,BM_CLICK,0,0);
        REQUIRE(!IsWindowVisible(panel.spaces.window));
    }
    std::puts("Panel layouts passed, 100%-200%, light and dark");
    std::puts("Captionless panel, single-click switching, focus loss, position and close control passed");
    std::puts("Sidebar buttons, tooltips, filters, search, recovery preview and empty states passed");
    std::puts("Workspace sidebar, search, embedded forms, focus navigation and standalone editor passed");
    std::puts("Context actions, protected and last tabs, and persistent panel passed");
    return 0;
}

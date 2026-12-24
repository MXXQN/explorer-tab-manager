param(
    [Parameter(Mandatory)][string]$Compiler,
    [string]$PreviewDirectory
)
# Windows-only integration tests. All paths and displayed data are synthetic.
$ErrorActionPreference = 'Stop'
$dir = Join-Path ([IO.Path]::GetTempPath()) ("ExplorerTabManager-QA-" + [Guid]::NewGuid())
New-Item -Path $dir -ItemType Directory | Out-Null
try {
    $source = [IO.File]::ReadAllText((Join-Path $PSScriptRoot '..\explorer-tab-manager.wh.cpp'))
    $version = [regex]::Match($source,'@version\s+(\S+)').Groups[1].Value
    # Omit Windhawk entry points. Keep the actual codec, session and panel code.
    $ordering = $source.IndexOf('static bool sameStrip(')
    $tint = $source.IndexOf('struct CaptionTint {')
    $caption = $source.Substring($tint,$source.IndexOf('struct ManagerButton : CaptionTint')-$tint)
    $transfer = $source.IndexOf('static bool deliverFolder(')
    $matching = $source.IndexOf('static void matchPins(')
    $fleetStart = $source.IndexOf('struct IdleRing {')
    $fleet = $source.Substring($fleetStart,$source.IndexOf('static DWORD WINAPI run(void*) {',$fleetStart)-$fleetStart)
    $source = $source.Substring(0,$source.IndexOf('static bool addMissing(')) +
        $source.Substring($ordering,$source.IndexOf('static bool switchWorkspace(')-$ordering) +
        $source.Substring($matching,$source.IndexOf('static void openManager(',$matching)-$matching) +
        'struct ViewMemory {void observe(IShellWindows*,const Session&) {}};' +
        $fleet + $source.Substring($transfer,$source.IndexOf('static void splitWarning(')-$transfer)
    $source += $caption
    # Redirect per-user preferences to the new isolated test directory.
    $source=$source.Replace('L"CabinetWClass"','L"ETMFixtureFrame"')
    $source=$source.Replace('L"ExplorerTabManager.FolderLink.1"','L"ETMFixtureLink"')
    $source=$source.Replace('static std::wstring explorerFile() {','static std::wstring explorerFile() { wchar_t exe[MAX_PATH]{}; GetModuleFileNameW(nullptr,exe,MAX_PATH); return exe;')
    $source=$source.Replace('static bool separateKeys() {','static bool separateKeys() { return false;')
    $source = $source.Replace('auto file=sessionFilePath();', 'std::wstring file=L"fixture";')
    if (!$source.Contains('std::wstring file=L"fixture";')) { throw 'Settings isolation failed' }
    # Synthetic workspace IDs must not resolve to the user's Explorer windows.
    $source = $source.Replace('static HWND spaceWindow(unsigned id) {','static HWND spaceWindow(unsigned id) { return nullptr;')
    $source = $source.Replace('BOOL dark = !contrast && !light;', 'BOOL dark = testDark;')
    $source = $source.Replace('style(GetDpiForWindow(host))','style(testDpi)')
    $source = $source.Replace('style(GetDpiForWindow(positioned?window:host))','style(testDpi)')
    $source = $source.Replace('HWND_TOP, x, y, w, h, SWP_NOACTIVATE','HWND_BOTTOM, -31000, -31000, w, h, SWP_NOACTIVATE')
    $source = $source.Replace('ShowWindow(window, SW_SHOW);','ShowWindow(window, SW_SHOWNOACTIVATE);')
    $source = $source.Replace('SetForegroundWindow(window);','')
    $source = [regex]::Replace($source,'\bSetFocus\(([^;]*)\);','(void)0;')
    if ($source.Contains('ShowWindow(window, SW_SHOW)') -or !$source.Contains('HWND_BOTTOM, -31000')) {throw 'Panel isolation failed'}
    $prefix = @"
#define WH_MOD_ID L"explorer-tab-manager"
#define WH_MOD_VERSION L"$version"
#define Wh_GetModStoragePath(...) 0
#define Wh_GetStringSetting(...) L""
#define Wh_GetIntSetting(...) 1
#define Wh_FreeStringSetting(...) ((void)0)
static int testDpi = 96;
static bool testDark = false;
"@
    $cpp = Join-Path $dir 'test.cpp'
    $binary = Join-Path $dir 'ExplorerTabManagerTests.exe'
    $test = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'windows-release.cpp'))
    [IO.File]::WriteAllText($cpp,($prefix + [Environment]::NewLine + $source + [Environment]::NewLine + $test))
    & $Compiler -target x86_64-w64-mingw32 -std=c++23 -fms-extensions -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -D_WIN32_IE=0x0A00 -DNTDDI_VERSION=0x0A000008 -static -O1 $cpp -o $binary -lcomdlg32 -lole32 -loleaut32 -lshell32 -luuid -ladvapi32 -lcrypt32 -ldwmapi -lgdi32 -luxtheme -lcomctl32
    if ($LASTEXITCODE) { throw 'Could not build integration tests' }
    # Build an ETM1 fixture in the format written by 0.3.0 without using the new writer.
    $folders = @('C:\Samples\Photos','C:\Samples\Documents','C:\Samples\Photos','C:\Samples\Media')
    $zero = [string][char]0
    $plain = [Text.Encoding]::Unicode.GetBytes('ETM1' + [char]2 + ($folders -join $zero) + $zero + $zero)
    $blob = [Security.Cryptography.ProtectedData]::Protect($plain,$null,[Security.Cryptography.DataProtectionScope]::CurrentUser)
    [IO.File]::WriteAllBytes("$dir\sample.bin",$blob)
    Push-Location $dir
    try {
        & $binary
        if ($LASTEXITCODE) {
            if ($PreviewDirectory -and (Test-Path -LiteralPath "$dir\panel-failed.bmp")) {
                Add-Type -AssemblyName System.Drawing
                $failure = [Drawing.Image]::FromFile("$dir\panel-failed.bmp")
                try { $failure.Save((Join-Path $PreviewDirectory 'panel-failed.png'),[Drawing.Imaging.ImageFormat]::Png) }
                finally { $failure.Dispose() }
            }
            throw "Integration tests failed at check $LASTEXITCODE"
        }
    } finally { Pop-Location }
    if ($PreviewDirectory) {
        Add-Type -AssemblyName System.Drawing
        if (!(Test-Path -LiteralPath $PreviewDirectory)) { New-Item -ItemType Directory -Path $PreviewDirectory | Out-Null }
        foreach ($bmp in Get-ChildItem -LiteralPath $dir -Filter '*.bmp') {
            $img = [Drawing.Image]::FromFile($bmp.FullName)
            try { $img.Save((Join-Path $PreviewDirectory ($bmp.BaseName+'.png')), [Drawing.Imaging.ImageFormat]::Png) }
            finally { $img.Dispose() }
        }
    }
} finally {
    # No recursive deletion: the harness creates files only in its new directory.
    Get-ChildItem -LiteralPath $dir -File | ForEach-Object { Remove-Item -LiteralPath $_.FullName }
    Remove-Item -LiteralPath $dir
}

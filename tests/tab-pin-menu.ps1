param([Parameter(Mandatory)][string]$Compiler)
# Optional on x64 Windows 11 with the Windows App Runtime 1.8 framework.
$ErrorActionPreference = 'Stop'
$dir = Join-Path ([IO.Path]::GetTempPath()) ("ExplorerTabManager-Menu-" + [Guid]::NewGuid())
New-Item -Path $dir -ItemType Directory | Out-Null
try {
    $source = [IO.File]::ReadAllText((Join-Path $PSScriptRoot '..\explorer-tab-manager.wh.cpp'))
    $start = $source.IndexOf('struct TabPinMenu {')
    $end = $source.IndexOf('static auto lucideGeometry(')
    if ($start -lt 0 -or $end -le $start) { throw 'Missing native tab menu code' }
    [IO.File]::WriteAllText((Join-Path $dir 'tab-pin-menu.inc'), $source.Substring($start,$end-$start))
    $exe = Join-Path $dir 'TabPinMenuTest.exe'
    $cpp = Join-Path $PSScriptRoot 'tab-pin-menu.cpp'
    & $Compiler -target x86_64-w64-mingw32 -std=c++23 -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -static -O0 -I $dir $cpp -o $exe -lole32 -loleaut32 -luuid -lruntimeobject
    if ($LASTEXITCODE) { throw 'Native tab menu test build failed' }
    & $exe
    if ($LASTEXITCODE) { throw "Native tab menu test failed ($LASTEXITCODE)" }
} finally {
    Remove-Item -LiteralPath $dir -Recurse -Force
}

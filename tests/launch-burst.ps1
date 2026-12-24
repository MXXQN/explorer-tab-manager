param([Parameter(Mandatory)][string]$Compiler)
$ErrorActionPreference='Stop'
$source=[IO.File]::ReadAllText((Join-Path $PSScriptRoot '..\explorer-tab-manager.wh.cpp'))
$start=$source.IndexOf('struct LaunchBatch {')
$end=$source.IndexOf('// Slot numbers, not user-visible titles',$start)
if($start -lt 0 -or $end -lt $start){throw 'Missing window router'}
$dir=New-Item -ItemType Directory -Path (Join-Path $env:TEMP ("ETM-Router-"+[guid]::NewGuid()))
try{
    [IO.File]::WriteAllText("$dir/router.inc",$source.Substring($start,$end-$start))
    & $Compiler -target x86_64-w64-mingw32 -std=c++23 -static -O0 -I $dir "$PSScriptRoot/launch-burst.cpp" -o "$dir/router.exe"
    if($LASTEXITCODE){throw 'Router test compilation failed'}
    & "$dir/router.exe"
    if($LASTEXITCODE){throw "Router test failed at line $LASTEXITCODE"}
}finally{
    Get-ChildItem -LiteralPath $dir -File|ForEach-Object {Remove-Item -LiteralPath $_.FullName}
    Remove-Item -LiteralPath $dir
}

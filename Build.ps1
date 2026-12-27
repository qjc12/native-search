param([string]$Zig="",[string]$Output=(Join-Path (Split-Path $PSScriptRoot) '安装包\v0.1.12'))
$ErrorActionPreference='Stop'
if(!$Zig){
 $cmd=Get-Command zig -ErrorAction SilentlyContinue
 if($cmd){$Zig=$cmd.Source}else{$Zig=Join-Path $env:LOCALAPPDATA 'Programs\QQMusicTaskbarBuildTools\zig-x86_64-windows-0.15.2\zig.exe'}
}
if(!(Test-Path -LiteralPath $Zig)){throw 'Install Zig 0.15.2 (https://ziglang.org/download/) or pass -Zig C:\path\zig.exe'}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
& $Zig cc -target x86_64-windows-gnu -Os -s -municode '-Wl,--subsystem,windows' -o (Join-Path $Output 'NativeSearch.exe') (Join-Path $PSScriptRoot 'main.c') -luser32 -lgdi32 -lshell32 -lole32 -luuid -lcomctl32 -ldwmapi -ladvapi32 -lwinhttp
if($LASTEXITCODE -ne 0){throw 'Build failed'}
& $Zig c++ -target x86_64-windows-gnu -Os -s -municode '-Wl,--subsystem,windows' -o (Join-Path $Output 'WordTools.exe') (Join-Path $PSScriptRoot 'wordtools/word_tools.cpp') -luser32 -lgdi32 -lshell32 -lole32 -lwinhttp -lcrypt32 -luuid
if($LASTEXITCODE -ne 0){throw 'WordTools build failed'}
if(-not(Test-Path -LiteralPath (Join-Path $Output 'Everything.dll'))){
 $sdk=Join-Path $PSScriptRoot 'Everything-SDK.zip'
 if(!(Test-Path -LiteralPath $sdk)){
  curl.exe -fL --retry 2 --max-time 120 'https://www.voidtools.com/Everything-SDK.zip' -o $sdk
  if($LASTEXITCODE){throw 'Everything SDK download failed'}
 }
 if((Get-FileHash -LiteralPath $sdk -Algorithm SHA256).Hash -ne 'F5716D9513CCE6B462B5170A0A2E7E081E191D9BCAC6774F5DECC061497DF443'){throw 'Everything SDK hash changed; verify upstream before using it'}
 Add-Type -AssemblyName System.IO.Compression.FileSystem
 $z=[IO.Compression.ZipFile]::OpenRead($sdk)
 try{[IO.Compression.ZipFileExtensions]::ExtractToFile($z.GetEntry('dll/Everything64.dll'),(Join-Path $Output 'Everything.dll'),$false)}finally{$z.Dispose()}
}
foreach($n in @('Everything-SDK-LICENSE.txt','LICENSE','THIRD_PARTY.md','FLOW-LAUNCHER-LICENSE.txt')){
 $p=Join-Path $PSScriptRoot $n;if(Test-Path -LiteralPath $p){Copy-Item -LiteralPath $p -Destination $Output -Force}
}
$assetDir=Join-Path $PSScriptRoot 'assets'
if(Test-Path -LiteralPath $assetDir){$dest=Join-Path $Output 'assets';New-Item -ItemType Directory -Force -Path $dest|Out-Null;Get-ChildItem -LiteralPath $assetDir -File|Copy-Item -Destination $dest -Force}
# AppsFolder enumeration is primary. Do not include a machine-specific apps.tsv in the distributable.

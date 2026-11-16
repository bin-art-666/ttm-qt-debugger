param([string]$QtRoot='D:\APP\Qt',[string]$QtKit='',[string]$CompilerBin='')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(!$QtKit){$QtKit=Join-Path $QtRoot '5.15.2\mingw81_64'}
if(!$CompilerBin){$CompilerBin=Join-Path $QtRoot 'Tools\mingw810_64\bin'}
$qmake=Join-Path $QtKit 'bin\qmake.exe'
$make=Join-Path $CompilerBin 'mingw32-make.exe'
if(!(Test-Path -LiteralPath $qmake)){throw "缺少 Qt SDK：$qmake。请安装 Qt 5.15.2 MinGW 8.1 64-bit，或用 -QtKit 指定实际目录。"}
if(!(Test-Path -LiteralPath $make)){throw "缺少配套 MinGW：$make。请在安装器中勾选 MinGW 8.1.0 64-bit。"}
$env:PATH="$(Join-Path $QtKit 'bin');$CompilerBin;$env:PATH"
$build=Join-Path $root 'build\windows'
New-Item -ItemType Directory -Path $build -Force | Out-Null
Push-Location $build
try{
 & $qmake (Join-Path $root 'TTM.pro') 'CONFIG+=release' 'CONFIG-=debug_and_release'
 if($LASTEXITCODE -ne 0){throw 'qmake failed'}
 & $make -j4
 if($LASTEXITCODE -ne 0){throw 'C++ build failed'}
 $out=Join-Path $root 'bin\windows'
 New-Item -ItemType Directory -Path $out -Force | Out-Null
 Copy-Item -LiteralPath (Join-Path $build 'ttm.exe') -Destination $out -Force
 # Deploy this application's known runtime dependencies explicitly.
 # Qt 5.15.2 windeployqt misclassifies the MinGW platform plugin on this host.
 foreach($dll in 'Qt5Network.dll','Qt5Core.dll','Qt5Gui.dll','Qt5Widgets.dll','Qt5SerialPort.dll'){
  Copy-Item -LiteralPath (Join-Path $QtKit ('bin\'+$dll)) -Destination $out -Force
 }
 $platforms=Join-Path $out 'platforms'
 New-Item -ItemType Directory -Path $platforms -Force | Out-Null
 Copy-Item -LiteralPath (Join-Path $QtKit 'plugins\platforms\qwindows.dll') -Destination $platforms -Force
 [IO.File]::WriteAllText((Join-Path $out 'qt.conf'),"[Paths]`nPlugins=.`n",[Text.UTF8Encoding]::new($false))
 foreach($dll in 'libgcc_s_seh-1.dll','libstdc++-6.dll','libwinpthread-1.dll'){Copy-Item -LiteralPath (Join-Path $CompilerBin $dll) -Destination $out -Force}
 Write-Output "Built: $out\ttm.exe"
} finally {Pop-Location}

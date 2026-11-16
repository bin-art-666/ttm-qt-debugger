param([switch]$LocalOnly,[string]$Board='192.168.1.4')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$env:PATH='D:\APP\Qt\5.15.2\mingw81_64\bin;D:\APP\Qt\Tools\mingw810_64\bin;'+$env:PATH
$env:TTM_TEST_EVIDENCE=Join-Path $root 'evidence'
$env:QT_TESTCASE_TIMEOUT='30000'
if($LocalOnly){Remove-Item Env:TTM_BOARD -ErrorAction SilentlyContinue}else{$env:TTM_BOARD=$Board}
foreach($test in 'network_test','network_gui_test'){
 $build=Join-Path $root ('build\'+$test)
 New-Item -ItemType Directory -Path $build -Force | Out-Null
 Push-Location $build
 try{
  & qmake (Join-Path $root ('tests\'+$test+'.pro')) 'CONFIG+=release' 'CONFIG-=debug_and_release' > build.log 2>&1
  if($LASTEXITCODE -ne 0){throw 'qmake failed'}
  & mingw32-make -j4 >> build.log 2>&1
  if($LASTEXITCODE -ne 0){Get-Content build.log -Tail 15;throw 'Build failed'}
  & (Join-Path $build ($test+'.exe')) -o "$env:TTM_TEST_EVIDENCE\$test.log,txt"
  $result=$LASTEXITCODE
  Get-Content -LiteralPath "$env:TTM_TEST_EVIDENCE\$test.log"
  if($result -ne 0){throw "$test failed"}
 }finally{Pop-Location}
}

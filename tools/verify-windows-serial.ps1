param([string]$Port='COM3',[string]$QtRoot='D:\APP\Qt')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$kit=Join-Path $QtRoot '5.15.2\mingw81_64'
$compiler=Join-Path $QtRoot 'Tools\mingw810_64\bin'
$env:PATH="$(Join-Path $kit 'bin');$compiler;$env:PATH"
$build=Join-Path $root 'build\windows-tests'
$evidence=Join-Path $root 'evidence'
New-Item -ItemType Directory -Path $build,$evidence -Force | Out-Null
Push-Location $build
try {
 & (Join-Path $kit 'bin\qmake.exe') (Join-Path $root 'tests\windows_serial_test.pro') 'CONFIG+=release' 'CONFIG-=debug_and_release' > build.log 2>&1
 if($LASTEXITCODE -ne 0){throw 'QtTest qmake failed; see build/windows-tests/build.log'}
 & (Join-Path $compiler 'mingw32-make.exe') -j4 >> build.log 2>&1
 if($LASTEXITCODE -ne 0){Get-Content build.log -Tail 15;throw 'QtTest build failed'}
}finally{Pop-Location}
$handle=$null
$active=$false
$sessionLog=[Text.StringBuilder]::new()
function Open-Port {
 $serial=[IO.Ports.SerialPort]::new($Port,115200,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
 $serial.ReadTimeout=1000;$serial.WriteTimeout=3000
 $serial.DtrEnable=$false;$serial.RtsEnable=$false
 $serial.Open()
 return $serial
}
function Receive([string]$pattern,[int]$seconds=8) {
 $watch=[Diagnostics.Stopwatch]::StartNew();$buffer=''
 while($watch.Elapsed.TotalSeconds -lt $seconds){
  $part=$handle.ReadExisting();$buffer+=$part;[void]$sessionLog.Append($part)
  if($buffer -match $pattern){return $buffer}
  Start-Sleep -Milliseconds 80
 }
 throw "Board response timeout: $buffer"
}
try {
 $handle=Open-Port
 [void]$handle.ReadExisting()
 $handle.WriteLine("printf '\n__TTM_PC_SHELL__\n'")
 [void](Receive '(?m)^__TTM_PC_SHELL__\r?$')
 $handle.WriteLine('/home/root/ttm/ttm --board --headless --stdio')
 $active=$true
 [void](Receive '(?m)^@EVT READY TTM_SERIAL_V1\r?$')
 $handle.Close();$handle.Dispose();$handle=$null
 $env:TTM_TEST_PORT=$Port
 $env:TTM_TEST_EVIDENCE=$evidence
 & (Join-Path $build 'windows_serial_test.exe') -o "$(Join-Path $evidence 'windows-qt-tests.log'),txt"
 $result=$LASTEXITCODE
 Get-Content -LiteralPath (Join-Path $evidence 'windows-qt-tests.log')
 if($result -ne 0){throw "Windows Qt serial test failed: $result"}
 Write-Output 'PASS: COM3 auto-handshake, status panels, HEX TX/RX, timed send/stop, invalid HEX, UTF-8 log save, counters, clear and disconnect cleanup'
}finally {
 if($handle){if($handle.IsOpen){$handle.Close()};$handle.Dispose();$handle=$null}
 if($active){
  $handle=Open-Port
  $handle.WriteLine('@CMD pc_cleanup SESSION CLOSE')
  try{
   [void](Receive '(?m)^@RSP pc_cleanup OK BYE\r?$')
   Start-Sleep -Milliseconds 350
   $handle.WriteLine("printf '\n__TTM_PC_RESTORED__\n'")
   [void](Receive '(?m)^__TTM_PC_RESTORED__\r?$')
   Write-Output 'Board session closed; shell restored.'
  }finally{$handle.Close();$handle.Dispose()}
 }
 [IO.File]::WriteAllText((Join-Path $evidence 'windows-board-session.log'),$sessionLog.ToString(),[Text.UTF8Encoding]::new($false))
}

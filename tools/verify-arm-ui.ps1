$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$port=[IO.Ports.SerialPort]::new('COM3',115200,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
$port.ReadTimeout=1000;$port.WriteTimeout=5000
$log=[Text.StringBuilder]::new()
function Receive([string]$pattern,[int]$seconds=10){
 $timer=[Diagnostics.Stopwatch]::StartNew();$buf=''
 while($timer.Elapsed.TotalSeconds -lt $seconds){
  $part=$port.ReadExisting();$buf+=$part;[void]$log.Append($part)
  if($buf -match $pattern){return $buf}
  Start-Sleep -Milliseconds 80
 }
 throw "Timed out waiting for $pattern. Received: $buf"
}
try{
 $port.Open();[void]$port.ReadExisting()
 $script=[IO.File]::ReadAllBytes((Join-Path $root 'tools\run-on-board.sh'))
 $encoded=[Convert]::ToBase64String($script)
 $port.WriteLine("printf '%s' '$encoded' | base64 -d > /home/root/ttm/run-on-board.sh; printf '\n__TTM_SCRIPT_READY__\n'")
 [void](Receive '(?m)^__TTM_SCRIPT_READY__\r?$')
 $port.WriteLine("sh /home/root/ttm/run-on-board.sh --board --stdio --snapshot /home/root/ttm/arm-ui.png --exit-after 2500; printf '\n__TTM_UI_EXIT__%s\n' `$?")
 Start-Sleep -Milliseconds 1000
 $port.WriteLine('@CMD ui1 PING')
 $result=Receive '(?m)^__TTM_UI_EXIT__0\r?$' 15
 if($result -notmatch '@RSP ui1 OK PONG'){throw 'Qt GUI did not reply to PING'}
 Write-Output 'PASS: ARM Qt framebuffer GUI, console PING, timed exit and terminal restoration'
 $port.WriteLine("printf '\n__TTM_IMAGE_BEGIN__\n'; base64 /home/root/ttm/arm-ui.png; printf '\n__TTM_IMAGE_END__\n'")
 $imageData=Receive '(?m)^__TTM_IMAGE_END__\r?$' 30
 $m=[regex]::Match($imageData,'(?s)\r?\n__TTM_IMAGE_BEGIN__\r?\n(.*?)\r?\n__TTM_IMAGE_END__')
 if(!$m.Success){throw 'Image framing error'}
 $bytes=[Convert]::FromBase64String(($m.Groups[1].Value -replace '\s',''))
 [IO.File]::WriteAllBytes((Join-Path $root 'evidence\arm-ui.png'),$bytes)
 $port.WriteLine("ldd /home/root/ttm/ttm; cat /sys/class/leds/sys-led/trigger; cat /sys/class/leds/beep/brightness; ps | grep -E 'QDesktop|[t]tm'; printf '\n__TTM_UI_DONE__\n'")
 Write-Output (Receive '(?m)^__TTM_UI_DONE__\r?$').Trim()
 Write-Output "Retrieved actual ARM application screenshot: $($bytes.Length) bytes"
}finally{
 if($port.IsOpen){$port.Close()};$port.Dispose()
 [IO.File]::WriteAllText((Join-Path $root 'evidence\arm-ui-session.log'),$log.ToString(),[Text.UTF8Encoding]::new($false))
}

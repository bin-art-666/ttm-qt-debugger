param([string]$Port='COM3',[int]$Baud=115200,[switch]$Verify,[switch]$StartService,[switch]$Gui)
$ErrorActionPreference='Stop'
if($Verify -and $StartService){throw 'Choose Verify or StartService'}
if($Gui -and !$StartService){throw 'Gui requires StartService'}
$root=Split-Path $PSScriptRoot -Parent
$binary=Join-Path $root 'bin\ttm_arm'
if(!(Test-Path -LiteralPath $binary)){throw 'Build bin/ttm_arm first'}
$evidence=Join-Path $root 'evidence'
New-Item -ItemType Directory -Path $evidence -Force | Out-Null
$script:log=[Text.StringBuilder]::new()
$portHandle=[IO.Ports.SerialPort]::new($Port,$Baud,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
$portHandle.ReadTimeout=1000;$portHandle.WriteTimeout=5000
$portHandle.DtrEnable=$false;$portHandle.RtsEnable=$false
$script:serviceActive=$false
$script:echoDisabled=$false
function Read-Until([string]$pattern,[int]$seconds=8){
 $watch=[Diagnostics.Stopwatch]::StartNew();$buffer=''
 while($watch.Elapsed.TotalSeconds -lt $seconds){
  $chunk=$portHandle.ReadExisting();$buffer+=$chunk;[void]$script:log.Append($chunk)
  if($buffer -match $pattern){return $buffer}
  Start-Sleep -Milliseconds 30
 }
 throw "Timeout waiting for $pattern. Tail: $($buffer.Substring([Math]::Max(0,$buffer.Length-500)))"
}
function Shell([string]$command,[string]$marker,[int]$seconds=8){
 $portHandle.WriteLine($command)
 return Read-Until "(?m)^$([regex]::Escape($marker))\r?$" $seconds
}
function Request([string]$id,[string]$words,[string]$expected){
 $portHandle.WriteLine("@CMD $id $words")
 $result=Read-Until "(?m)^@RSP $id (OK|ERR)[^\r\n]*\r?$"
 Write-Output $result.Trim()
 if($result -notmatch [regex]::Escape("@RSP $id $expected")){throw "Unexpected response for $words"}
}
try{
 $portHandle.Open();[void]$portHandle.ReadExisting();$portHandle.Write("`n")
 Start-Sleep -Milliseconds 200;[void]$portHandle.ReadExisting()
 # Require an interactive root shell before entering a here-document.
 $probe=Shell "printf '\n__TTM_SHELL__\n'; id; printf '\n__TTM_PROBE_END__\n'" '__TTM_PROBE_END__'
 if($probe -notmatch 'uid=0'){throw 'Expected root shell. Stop any active service and log in first.'}
 $data=[IO.File]::ReadAllBytes($binary)
 $memory=[IO.MemoryStream]::new()
 $gzip=[IO.Compression.GZipStream]::new($memory,[IO.Compression.CompressionLevel]::Optimal,$true)
 $gzip.Write($data,0,$data.Length);$gzip.Dispose()
 $encoded=[Convert]::ToBase64String($memory.ToArray());$memory.Dispose()
 $sha=[Security.Cryptography.SHA256]::Create()
 try{$hash=([BitConverter]::ToString($sha.ComputeHash($data))).Replace('-','').ToLowerInvariant()}finally{$sha.Dispose()}
 # Files are isolated under /home/root/ttm; existing system programs are untouched.
 [void](Shell "mkdir -p /home/root/ttm; stty -echo; printf '\n__TTM_UPLOAD_READY__\n'" '__TTM_UPLOAD_READY__')
 $script:echoDisabled=$true
 $portHandle.WriteLine("base64 -d <<'__TTM_UPLOAD_EOF__' | gzip -dc > /home/root/ttm/ttm.upload")
 for($i=0;$i -lt $encoded.Length;$i+=512){
  $portHandle.WriteLine($encoded.Substring($i,[Math]::Min(512,$encoded.Length-$i)))
  [void]$script:log.Append($portHandle.ReadExisting())
 }
 $portHandle.WriteLine('__TTM_UPLOAD_EOF__')
 $check=Shell "sha256sum /home/root/ttm/ttm.upload; printf '\n__TTM_HASH_END__\n'" '__TTM_HASH_END__' 30
 if($check -notmatch "$hash\s+/home/root/ttm/ttm.upload"){throw 'Upload SHA256 mismatch; existing executable unchanged.'}
 [void](Shell "chmod +x /home/root/ttm/ttm.upload; mv /home/root/ttm/ttm.upload /home/root/ttm/ttm; stty echo; printf '\n__TTM_INSTALLED__\n'" '__TTM_INSTALLED__')
 $script:echoDisabled=$false
 $runner=[Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'run-on-board.sh')))
 [void](Shell "printf '%s' '$runner' | base64 -d > /home/root/ttm/run-on-board.sh; printf '\n__TTM_RUNNER_READY__\n'" '__TTM_RUNNER_READY__')
 Write-Output "Uploaded and SHA256 verified: $($data.Length) bytes, $hash"
 if($Verify -or $StartService){
  $script:serviceActive=$true
  if($Gui){
   $portHandle.WriteLine('sh /home/root/ttm/run-on-board.sh --listen 8888 --snapshot /home/root/ttm/evidence/arm-touch-ui.png --log-file /home/root/ttm/evidence/arm-touch-session.log')
  }else{
   $portHandle.WriteLine('/home/root/ttm/ttm --board --headless --stdio --listen 8888')
  }
  Write-Output (Read-Until '(?m)^@EVT READY TTM_(SERIAL_V1|GUI_V2)\r?$').Trim()
  if($Verify){
   Request 'v1' 'PING' 'OK PONG'
   Request 'v2' 'STATUS GET' 'OK LED'
   Request 'v3' 'LED SET 1' 'OK LED 1'
   Request 'v4' 'LED SET 0' 'OK LED 0'
   Request 'v5' 'BEEP PULSE 150' 'OK BEEP PULSE 150'
   Start-Sleep -Milliseconds 250
   Request 'v6' 'STATUS GET' 'OK LED 0 BEEP 0'
   Request 'v7' 'SESSION CLOSE' 'OK BYE'
   $script:serviceActive=$false
   Start-Sleep -Milliseconds 300
   Write-Output (Shell "printf '\n__TTM_RESTORED__\n'; cat /sys/class/leds/sys-led/trigger; cat /sys/class/leds/beep/brightness; printf '\n__TTM_VERIFY_END__\n'" '__TTM_VERIFY_END__').Trim()
   Write-Output 'PASS: serial protocol, LED readback, buzzer pulse and shell restoration'
  }else{
   $script:serviceActive=$false # Intentional handoff: leave service running for the Qt PC client.
   Write-Output 'Service remains active. Use serial 115200 8N1 or TCP/UDP port 8888. Send @CMD exit SESSION CLOSE to restore shell.'
  }
 }
}finally{
 if($portHandle.IsOpen){
  if($script:serviceActive){$portHandle.WriteLine('@CMD cleanup SESSION CLOSE');Start-Sleep -Milliseconds 300}
  if($script:echoDisabled){$portHandle.WriteLine('__TTM_UPLOAD_EOF__');$portHandle.WriteLine('stty echo')}
  $portHandle.Close()
 }
 $portHandle.Dispose()
 $kind=if($Verify){'verify'}elseif($StartService){'start'}else{'upload'}
 $name='serial-'+$kind+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'.log'
 [IO.File]::WriteAllText((Join-Path $evidence $name),$script:log.ToString(),[Text.UTF8Encoding]::new($false))
}

param([string]$Port='COM3',[switch]$Headless,[ValidateSet('serial','tcp','udp')][string]$Transport='serial',[string]$Board='192.168.1.4')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$exe=Join-Path $root 'bin\windows\ttm.exe'
if(!(Test-Path -LiteralPath $exe)){& (Join-Path $PSScriptRoot 'build-windows.ps1')}
$deploy=@{Port=$Port;StartService=$true}
if(!$Headless){$deploy.Gui=$true}
& (Join-Path $PSScriptRoot 'deploy-serial.ps1') @deploy
$evidence=Join-Path $root 'evidence'
New-Item -ItemType Directory -Path $evidence -Force | Out-Null
try {
 $arguments=if($Transport -eq 'serial'){@('--serial',$Port)}elseif($Transport -eq 'tcp'){@('--tcp',$Board)}else{@('--udp',$Board)}
 $arguments+=@('--log-file',(Join-Path $evidence 'live-pc-session.log'),'--snapshot',(Join-Path $evidence 'live-pc-ui.png'))
 $app=Start-Process -FilePath $exe -ArgumentList $arguments -WorkingDirectory (Split-Path $exe) -PassThru
 $app.WaitForExit()
} finally {
 $serial=[IO.Ports.SerialPort]::new($Port,115200,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
 $serial.WriteTimeout=2000
 try {
  $serial.Open();$serial.WriteLine('@CMD launcher_exit SESSION CLOSE')
  $watch=[Diagnostics.Stopwatch]::StartNew();$buf=''
  while($watch.Elapsed.TotalSeconds -lt 4){
   $buf+=$serial.ReadExisting()
   if($buf -match '@RSP launcher_exit OK BYE'){Write-Output 'Board session closed.';break}
   Start-Sleep -Milliseconds 100
  }
 } finally {if($serial.IsOpen){$serial.Close()};$serial.Dispose()}
}

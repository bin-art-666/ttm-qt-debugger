param([ValidateSet('linux','arm')][string]$Target='arm')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$linuxRoot=(& wsl.exe -d sweet -- wslpath -u $root).Trim()
if($LASTEXITCODE -ne 0){throw 'WSL path conversion failed'}
& wsl.exe -d sweet -- bash "$linuxRoot/tools/build-$Target.sh"
if($LASTEXITCODE -ne 0){throw 'Build failed'}

param([string]$EngineRoot='')
$ErrorActionPreference='Stop'
$Root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if(Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue){throw 'Close Unreal Editor before building.'}
if(!$EngineRoot){
 $EngineKey=Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.7' -ErrorAction SilentlyContinue
 if($EngineKey){$EngineRoot=$EngineKey.InstalledDirectory}
}
if(!$EngineRoot -or !(Test-Path -LiteralPath (Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'))){$EngineRoot=Read-Host 'UE 5.7 installation folder, e.g. D:\EpicGames\UE_5.7'}
$EngineRoot=$EngineRoot.Trim().Trim('"')
$Build=Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
if(!(Test-Path -LiteralPath $Build)){throw 'Engine Build.bat not found.'}
$Project=Join-Path $Root 'Wira.uproject'
& $Build WiraEditor Win64 Development ('-Project='+$Project) -WaitMutex -architecture=x64
if($LASTEXITCODE -ne 0){throw 'Build failed. Send the FIRST compiler error from the output; do not open UE yet.'}
Write-Host 'BUILD SUCCEEDED. Open this NEW Wira.uproject. Follow START_HERE_ZH.md for the two map setup scripts.' -ForegroundColor Green

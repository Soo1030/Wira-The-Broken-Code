param([string]$EngineRoot='D:\EpicGames\UE_5.7',
      [string]$Route='Holo1080',
      [string[]]$OtherLogs=@('Holo720','HoloLabD','HoloLabE','HoloFinalMarket','HoloBase','HoloP3','HoloAllBuildD','HoloUAT','HoloObserve','HoloRules'),
      [switch]$FromSurvey,[switch]$Preview)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $root
if(!(Test-Path 'Wira.uproject')){throw 'Run from the Wira_Context_Tools directory next to Wira.uproject'}
$ue=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$python=Join-Path $EngineRoot 'Engine/Binaries/ThirdParty/Python3/Win64/python.exe'
$tag=Get-Date -Format yyyyMMddHHmmssfff
$work=Join-Path $root 'Saved/DetectiveExport'
$buildID="export_$tag"
$build=Join-Path $work $buildID
New-Item -ItemType Directory -Path $work -Force|Out-Null
if((Test-Path "$work/no_views") -or (Test-Path "$work/no_pie")){throw 'Export work flags present'}
$began=Get-Date
if(!$FromSurvey){
 $file=Join-Path $PSScriptRoot 'observe.py'
 $log=Join-Path $work "$tag-observe.log"
 & $ue "$root/Wira.uproject" "-ExecutePythonScript=$file" -RenderOffscreen -windowed -ResX=1280 -ResY=720 -NoVSync -unattended -nop4 -nosplash -NoHMD -nosound -NoLiveCoding -NoCompile -NoSaveConfig -NoAutoSave -WiraRouteTest -NoAnalytics "-abslog=$log" -stdout -FullStdOutLogOutput
 if($LASTEXITCODE -ne 0 -or (Select-String -LiteralPath $log -Pattern 'CTX_(FAILED|DIRTY|CAMERA|RUNTIME|NO_RECAST)|LogPython: Error|Ensure condition failed|Fatal error' -Quiet)){throw "Check $log"}
 if(!(Select-String -LiteralPath $log -Pattern 'CTX_FINISH' -Quiet)){throw "Incomplete survey. Check $log"}
}
foreach($n in 'Tutorial','Level1','Level2'){
 foreach($tail in '.json','_runtime.json','_views.json','_nav.json','_Top_View.png','_Side_View.png','_Bird_Eye_View.png','_Route_1.png','_Route_2.png'){
  if((Get-Item -LiteralPath "$work/$n$tail").LastWriteTime -lt $began -and !$FromSurvey){throw "Stale file $n$tail"}
 }
}
& $python -X utf8 -B "$PSScriptRoot/finish.py" prepare $buildID $Route @OtherLogs
if($LASTEXITCODE){throw 'Context assembly failed'}
& "$PSScriptRoot/visuals.ps1" -BuildID $buildID
& $python -X utf8 -B "$PSScriptRoot/finish.py" zip $buildID $Route @OtherLogs
if($LASTEXITCODE){throw 'Context validation failed'}
if($Preview){return}
$archive=New-Item -ItemType Directory -Path "$build/previous"
$root=(Resolve-Path -LiteralPath $root).Path
$paths=@('Wira_Project_Context','Wira_Project_Context.zip')
foreach($name in $paths){
 foreach($parent in @($build,$root)){
  $path=Join-Path $parent $name
  if(Test-Path -LiteralPath $path){
   $entry=Get-Item -LiteralPath $path
   if($entry.LinkType -or $entry.FullName -ne $path -or !(($entry.FullName).StartsWith("$root\"))){throw "Unsafe path $path"}
  }
 }
}
foreach($name in $paths){
 $path=Join-Path $root $name
 if(Test-Path -LiteralPath $path){Move-Item -LiteralPath $path -Destination $archive.FullName}
 Move-Item -LiteralPath (Join-Path $build $name) -Destination $root
}
Write-Output "Previous snapshot preserved under $archive"

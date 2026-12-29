param([string]$OldProjectPath='')
$ErrorActionPreference='Stop'
$DestinationRoot=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if(!(Test-Path (Join-Path $DestinationRoot 'WIRA_CLEAN_PROJECT.txt'))){throw 'Clean project marker missing.'}
if(Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue){throw 'Close Unreal Editor before copying.'}
if(!$OldProjectPath){$OldProjectPath=Read-Host 'Paste OLD Wira.uproject path or OLD project folder'}
$OldProjectPath=$OldProjectPath.Trim().Trim('"')
if(Test-Path -LiteralPath $OldProjectPath -PathType Leaf){$OldProjectPath=Split-Path -Parent $OldProjectPath}
$OldRoot=(Resolve-Path -LiteralPath $OldProjectPath).Path
if(!(Test-Path -LiteralPath (Join-Path $OldRoot 'Wira.uproject'))){throw 'Old Wira.uproject not found.'}
$OldPrefix=$OldRoot.TrimEnd('\')+'\'
$NewPrefix=$DestinationRoot.TrimEnd('\')+'\'
if($NewPrefix.StartsWith($OldPrefix,[StringComparison]::OrdinalIgnoreCase) -or $OldPrefix.StartsWith($NewPrefix,[StringComparison]::OrdinalIgnoreCase)) {throw 'Extract the clean project into a SEPARATE folder outside the old project.'}
$OldContent=Join-Path $OldRoot 'Content'
$NewContent=Join-Path $DestinationRoot 'Content'
foreach($Map in @('Wira\Maps\Map_Level01.umap','Wira\Maps\Main.umap')){
 if(!(Test-Path -LiteralPath (Join-Path $OldContent $Map))){throw ('Expected city map not found: '+$Map+'. Send the actual map folder path; no copy started.')}
}
$Existing=@(Get-ChildItem -LiteralPath $NewContent -Recurse -File | Where-Object {$_.Name -ne 'README_CONTENT.txt'})
if($Existing.Count){throw 'Destination Content is not empty. Nothing overwritten. Use a freshly extracted clean project.'}
$Files=@(Get-ChildItem -LiteralPath $OldContent -Recurse -File)
$Bytes=($Files | Measure-Object -Property Length -Sum).Sum
$Drive=New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($NewContent))
if($Drive.AvailableFreeSpace -lt ($Bytes+2GB)){throw 'Insufficient free space on destination drive (Content copy plus 2GB reserve).'}
Write-Host ('Copying Content: '+[Math]::Round($Bytes/1GB,2)+' GB. Original project is READ ONLY.')
# No /MIR, no /MOVE, no deletions. Preserve all asset paths and external actor folders.
& robocopy.exe $OldContent $NewContent /E /COPY:DAT /DCOPY:DAT /R:1 /W:1 /XJ /NP
$CopyExit=$LASTEXITCODE
if($CopyExit -ge 8){throw ('Copy incomplete (robocopy '+$CopyExit+'). Keep the old project. Use a new destination to retry.')}
foreach($File in $Files){
 $Relative=$File.FullName.Substring($OldContent.Length).TrimStart('\')
 $Copied=Join-Path $NewContent $Relative
 if(!(Test-Path -LiteralPath $Copied) -or (Get-Item -LiteralPath $Copied).Length -ne $File.Length){throw ('Copy verification failed: '+$Relative)}
}
[IO.File]::WriteAllText((Join-Path $DestinationRoot 'Content_Copy_Receipt.txt'),('Source: '+$OldRoot+[Environment]::NewLine+'Files: '+$Files.Count+[Environment]::NewLine+'Bytes: '+$Bytes+[Environment]::NewLine+'Verified file existence and sizes; original files unchanged.'))
Write-Host 'Content copy complete. Main and Map_Level01 paths preserved. Next run 02_Build.bat.' -ForegroundColor Green
Write-Host 'Old lab folders remain as asset archives; the new menu and packaging list use only the two city maps.'

param([string[]]$Runs=@('VisualFullD','VisualFullC','VisualDuelCMain','VisualDuelCTwo'),[string[]]$Labs=@('VisPlayerHD','VisBossHD','VisAvoidB'))
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$base=(Resolve-Path .).Path
$dest=Join-Path $base 'Saved/Visual/Stills'
New-Item -Path $dest -ItemType Directory -Force | Out-Null
$enc=[Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
$params=[Drawing.Imaging.EncoderParameters]::new(1)
$params.Param[0]=[Drawing.Imaging.EncoderParameter]::new([Drawing.Imaging.Encoder]::Quality,[long]65)
$manifest=[ordered]@{}
$captions=@('# Wira · 运行截图对照','','同名旧画面来自先前版本。模型、视角或出招时刻可能不同。CombatLab 采用隔离场景，通关结果以打包后的 MainRoute 为准。','',
'| 项目 | 历史画面 | 本次画面 | 测试来源 |','|---|---|---|---|')
$labels=@('Fight_Stun','Fight_Warning','Fight_Arc','Fight_Rifle','Fight_Device_Load','Fight_Device_Radius','Fight_Guard','Fight_Left','Fight_Right','Fight_Kick','Fight_Stagger','Fight_Cuffs','Fight_Device_Throw','Fight_Knockdown','Fight_Ride_Side','Fight_Rush','Fight_Brake','Fight_Voltage','Fight_Overload','Fight_Brawler','Fight_Palm_Load','Fight_Palm_Contact','Fight_Collapse','Fight_Dissolve','Fight_Live_Fire','WalkCuffs','CaseNormal1_1','TowerSpawn','CaseDetect3_0','CaseActive3_0','CaseSuspect3','TowerDisrupt','TowerDanger','TowerClear','TowerComplete','FinalDeploy','FinalRifle','FinalDefeat','FinalRetry','FinalAim','FinalShield','FinalDisrupt','FinalOverload','FinalCollapse','FinalDissolve','FinalGameComplete')
$frames=@()
$frameOwner=@{}
foreach($name in $Runs){
    if($name -notmatch '^[a-zA-Z0-9_]+$'){throw 'Bad id'}
    $folder=Join-Path $base "Saved/WalkQA/$name/Saved/Screenshots/Windows"
    if(!(Test-Path $folder)){continue}
    if(!(Select-String -Path "Saved/Logs/$name.log" -SimpleMatch 'Result={Success}')){continue}
    $batch=Get-ChildItem -LiteralPath $folder -Filter '*.png'|Sort-Object LastWriteTime -Descending
    # Keep the C comparison series together and show D's Scanner copy and finale explicitly.
    if($name -eq 'VisualFullD'){$batch=$batch | Where-Object BaseName -Match '^(CaseSuspect3|FinalGameComplete)[0-9]{5}$'}
    $frames+=@($batch)
}
foreach($name in $Labs) {
    if($name -notmatch '^[a-zA-Z0-9_]+$'){throw 'Bad id'}
    $path="Saved/Logs/$name.log"
    if(!(Test-Path $path)){continue}
    if(!(Select-String -Path $path -SimpleMatch 'Result={Success} Name={CombatLab}')){continue}
    foreach($item in Select-String -Path $path -Pattern 'Tracing Screenshot "(Fight_[a-zA-Z0-9_]+)" taken') {
        $shot=$item.Matches[0].Groups[1].Value
        $file="Saved/Screenshots/WindowsEditor/$shot.png"
        if(Test-Path $file){
            $frames+=Get-Item -LiteralPath $file
            $frameOwner[$shot]=$name
        }
    }
}
foreach($label in $labels){
    $source=$frames|Where-Object BaseName -Match ('^'+$label+'[0-9]{5}$')|Select-Object -First 1
    if(!$source){continue}
    $which=if($source.FullName -match 'WalkQA[\\/]([\w-]+)'){$Matches[1]}else{$frameOwner[$source.BaseName]}
    if(!$which){throw $source.FullName}
    $jpg=Join-Path $dest ($label+'.jpg')
    $im=[Drawing.Image]::FromFile($source.FullName)
    $w=704
    $h=[int]($w*$im.Height/$im.Width)
    $b=[Drawing.Bitmap]::new($w,$h)
    $g=[Drawing.Graphics]::FromImage($b)
    try {
        $g.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $g.DrawImage($im,0,0,$w,$h)
        $b.Save($jpg,$enc,$params)
        $manifest[$label]=[ordered]@{source=$source.Name; run=$which; original_size=@($im.Width,$im.Height)}
    } finally {$g.Dispose();$im.Dispose();$b.Dispose()}
    $history='—'
    $prior=Join-Path $base "Saved/Library/Stills/$label.jpg"
    if((Test-Path -LiteralPath $prior) -and ($label -in 'Fight_Guard','Fight_Right','Fight_Palm_Load','Fight_Ride_Side','Fight_Voltage','Fight_Device_Throw','FinalShield','Fight_Live_Fire')){
        $older=Join-Path $dest 'LibraryA'
        New-Item -Path $older -ItemType Directory -Force | Out-Null
        Copy-Item -LiteralPath $prior -Destination $older
        $history="[LibraryA](LibraryA/$label.jpg)"
        $manifest[$label]['prior']=(Get-Content -Raw 'Saved/Library/Stills/Captures.json' | ConvertFrom-Json).$label
    }
    $captions+="| $label | $history | [After]($label.jpg) | $which |"
}
$manifest | ConvertTo-Json -Depth 6|Set-Content -Encoding utf8 "$dest/Captures.json"
$captions|Set-Content -Encoding utf8 "$dest/Index.md"
Get-ChildItem -LiteralPath $dest -Filter '*.jpg' |Measure-Object -Property Length -Sum |Select-Object Count,Sum

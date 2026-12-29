param([Parameter(Mandatory=$true)][string]$Stage)
$ErrorActionPreference='Stop'
if($Stage -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Invalid staging name'}
$Base=Resolve-Path -LiteralPath "Saved/DetectiveExport/$Stage"
$Root=Join-Path $Base 'Wira_Project_Context'
Add-Type -AssemblyName System.Drawing
$Jpeg=[Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
function Write-TowerPreview([string]$From,[string]$To,[int]$Width,[long]$Quality){
    $Image=[Drawing.Image]::FromFile((Resolve-Path -LiteralPath $From))
    try{
        $Width=[Math]::Min($Image.Width,$Width)
        $Preview=[Drawing.Bitmap]::new($Width,[int]($Width*$Image.Height/$Image.Width))
        $Draw=[Drawing.Graphics]::FromImage($Preview)
        $Draw.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $Draw.DrawImage($Image,0,0,$Preview.Width,$Preview.Height)
        $Draw.Dispose()
    }finally{$Image.Dispose()}
    $Parameters=[Drawing.Imaging.EncoderParameters]::new(1)
    try{
        $Parameters.Param[0]=[Drawing.Imaging.EncoderParameter]::new([Drawing.Imaging.Encoder]::Quality,$Quality)
        $Preview.Save($To,$Jpeg,$Parameters)
    }finally{$Parameters.Dispose();$Preview.Dispose()}
}
foreach($File in Get-ChildItem -LiteralPath (Join-Path $Root 'Screenshots') -Filter *.jpg -File -Recurse){
    if($File.Directory.Name -ne 'Tower' -and $File.Length -gt 29000){Write-TowerPreview $File.FullName $File.FullName 600 60}
}
$Frames=Get-Content -LiteralPath (Join-Path $Base 'previews.json') -Raw -Encoding UTF8 | ConvertFrom-Json
foreach($Item in $Frames){
    if($Item.name -notmatch '^[a-zA-Z0-9_-]+$' -or $Item.file -notmatch '^Saved/.*\.png$' -or $Item.file.Contains('..')){throw 'Invalid preview'}
    $Dest=Join-Path $Root ('Screenshots/Tower/'+$Item.name+'.jpg')
    Write-TowerPreview $Item.file $Dest 1280 78
}

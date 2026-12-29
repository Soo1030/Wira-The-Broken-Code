# Read existing UE captures. Label and tile only, preserving aspect ratio.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dir=Join-Path $pwd 'Saved/Visual/Stills'
$rows=@('Fight_Guard','Fight_Right','Fight_Device_Throw','Fight_Palm_Load','Fight_Ride_Side','Fight_Voltage') | Where-Object {(Test-Path -LiteralPath "$dir/LibraryA/$_.jpg") -and (Test-Path -LiteralPath "$dir/$_.jpg")}
if($rows.Count -lt 2){throw 'Missing source pairs'}
$w=640;$h=360;$height=($rows.Count*($h+32))+66
$surface=[Drawing.Bitmap]::new(1320,$height)
$canvas=[Drawing.Graphics]::FromImage($surface)
$canvas.Clear([Drawing.Color]::FromArgb(11,19,33))
$canvas.InterpolationMode='HighQualityBicubic'
$font=[Drawing.Font]::new('Segoe UI',11)
$header=[Drawing.Font]::new('Segoe UI',14,[Drawing.FontStyle]::Bold)
$canvas.DrawString("WIRA     /     BEFORE      26 DEC", $header,[Drawing.Brushes]::LightGray,16,14)
$canvas.DrawString("AFTER      27 DEC     /     UE 5.7.4", $header,[Drawing.Brushes]::Cyan,664,14)
$y=54
foreach($row in $rows){
 $canvas.DrawString($row.Replace('Fight_','').Replace('_',' ').ToUpperInvariant(),$font,[Drawing.Brushes]::White,16,$y)
 $y+=26
 $x=16
 foreach($p in "$dir/LibraryA/$row.jpg","$dir/$row.jpg"){
  $img=[Drawing.Image]::FromFile($p)
  $canvas.DrawImage($img,$x,$y,$w,$h)
  $img.Dispose()
  $x+=648
 }
 $y+=366
}
$surface.Save((Join-Path $pwd 'Saved/Visual/BeforeAfter.jpg'),[Drawing.Imaging.ImageFormat]::Jpeg)
$font.Dispose();$header.Dispose();$canvas.Dispose();$surface.Dispose()

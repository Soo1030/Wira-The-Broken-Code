param([string]$Pattern='*',[int]$Cols=3,[int]$Width=372,[string]$Folder='Angles',[string]$Name='sheet',[int]$Every=1)
Add-Type -AssemblyName System.Drawing
$all=@(Get-ChildItem -LiteralPath $Folder -File -Filter $Pattern | Where-Object {$_.BaseName -ne 'sampling'} | Sort-Object Name)
$files=@(for ($i=0;$i -lt $all.Length;$i+=$Every){$all[$i]})
if(!$files.Count){throw 'No matching images'}
$first=[Drawing.Image]::FromFile($files[0].FullName)
$h=[int]($Width*$first.Height/$first.Width)
$first.Dispose()
$h1=$h+18
$b=[Drawing.Bitmap]::new(($Cols*$Width),([int][math]::Ceiling($files.Length/$Cols)*$h1))
$g=[Drawing.Graphics]::FromImage($b)
$g.Clear([Drawing.Color]::FromArgb(10,15,20))
$font=[Drawing.Font]::new('Consolas',9)
$g.InterpolationMode='HighQualityBicubic'
for($i=0;$i -lt $files.Count;$i++){
 $a=[Drawing.Image]::FromFile($files[$i].FullName)
 $x=($i%$Cols)*$Width;$y=[int][math]::Floor($i/$Cols)*$h1
 $g.DrawImage($a,$x,$y,$Width,$h)
 $g.DrawString($files[$i].BaseName,$font,[Drawing.Brushes]::LightCyan,$x,($y+$h))
 $a.Dispose()
}
$b.Save((Join-Path $pwd "Saved/Visual/$Name.jpg"),[Drawing.Imaging.ImageFormat]::Jpeg)
$g.Dispose();$b.Dispose()
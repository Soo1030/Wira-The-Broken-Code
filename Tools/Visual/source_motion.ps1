Add-Type -AssemblyName System.Drawing
$names='Crunch__Ability_Combo_01','Crunch__Ability_Combo_02','Crunch__Ability_DashingCross','FengMao__Dash_Attack','FengMao__Jog_Fwd','Riktor__Ability_ShockingPunch_v3','Riktor__Ability_Hook_Cast','Khaimera__Idle','Khaimera__E_Ability_Throw','Shinbi__Ability_AttackWolves_Cast_L','Steel__Steel_Attack_GuardBreak_A','Steel__Steel_Attack_Melee_A','Steel__Steel_Attack_Melee_C'
$bmp=[Drawing.Bitmap]::new(1060,($names.Length*73))
$g=[Drawing.Graphics]::FromImage($bmp)
$g.Clear([Drawing.Color]::FromArgb(17,23,34))
$g.SmoothingMode='AntiAlias'
$font=[Drawing.Font]::new('Consolas',8)
$y=0
foreach($n in $names){
 $a=Get-Content "Saved/Library/Samples/$n.json" -Raw|ConvertFrom-Json
 $g.DrawString($n.Replace('__',"`n"),$font,[Drawing.Brushes]::White,1,$y+20)
 foreach($i in 0..7){
  $v=$a.frames[[int](($a.frames.Count-1)*$i/7)]
  $h=$v[$a.use.IndexOf('pelvis')]
  $pts=@{}
  foreach($j in 0..($v.Count-1)){
    $p=$v[$j]
    $pts[$a.use[$j]]=[Drawing.PointF]::new((180+$i*112+($p[0]-$h[0])*.18+($p[1]-$h[1])*.22),($y+37-($p[2]-$h[2])*.245))
  }
  foreach($s in 'l','r'){
   $pen=if($s -eq 'l'){[Drawing.Pens]::Cyan}else{[Drawing.Pens]::Orange}
   $g.DrawLines($pen,[Drawing.PointF[]]@($pts["hand_$s"],$pts["lowerarm_$s"],$pts["upperarm_$s"],$pts['neck_01'],$pts['pelvis'],$pts["thigh_$s"],$pts["calf_$s"],$pts["foot_$s"]))
  }
 }
 $y+=73
}
$bmp.Save((Join-Path $pwd 'Saved/Visual/SourceMotion.png'))
$g.Dispose();$bmp.Dispose()
"""Create the offline QA viewer using only reviewed local artifacts."""
from pathlib import Path
import json,html,sys,re
route=sys.argv[1] if len(sys.argv)>1 else "FeelGlowB"
assert re.fullmatch(r"[A-Za-z0-9_]+",route)
out=Path('Saved/Feel')
body="""<!doctype html><html lang="zh-Hans"><meta charset="utf-8"><meta name=viewport content="width=device-width,initial-scale=1"><title>WIRA / PC 战斗验收</title><style>
*{box-sizing:border-box}body{margin:0;background:#060e18;color:#e9f2f8;font:16px/1.65 "Microsoft YaHei",sans-serif}main{max-width:1240px;margin:auto;padding:5vw 4vw}
header{padding-bottom:22px;border-bottom:1px solid #284459}h1{font-size:clamp(25px,4vw,54px);line-height:1.14;margin:15px 0}
small{font:600 13px/1.55 Consolas,monospace;color:#63e7ef;letter-spacing:.09em}p{color:#adbfce;margin:8px 0}a{color:#72e7fb;margin-right:1.4rem}
video,img{display:block;width:100%;background:#05090d;aspect-ratio:16/9;object-fit:contain}img{aspect-ratio:auto}
.grid{display:grid;gap:26px;grid-template-columns:repeat(auto-fit,minmax(min(100%,400px),1fr))}
article{padding-top:18px}h3{margin:.5rem 0}h2{margin-top:2.4rem}strong{color:#ffd890}figure{margin:0}figcaption{padding:.75rem 0;color:#c3deeb}
</style><main><header><small>WIRA &nbsp; / &nbsp; THE BROKEN CODE &nbsp; / &nbsp; 2026.12.27 &nbsp; / &nbsp; WIN64</small>
<h1>战斗表现与实机回放</h1>
<p>自动化操作录制。可暂停和拖动进度条逐段核对。录制时的同步读回会降低帧率。音画按同次录音长度对齐，存在同步偏差。</p>
<nav><a href="#compare">画面对照</a><a href="../../Docs/WIRA_GAME_FEEL_QA.md">验收记录</a><a href="../../Docs/WIRA_PERFORMANCE_REPORT.md">性能数据</a><a href="../../Docs/WIRA_COMBAT_AUDIO_MAPPING.md">音频来源</a></nav></header>
<p>前两段来自 UnrealEditor-Cmd 的 CombatLab，用于检查动作和声音。后两段来自 Windows 第二版。画质数据来自单独的 1080p 实时测试。</p>
<section class=grid>"""
for k,name,tags in [('FeelPlayer','近身战与电击枪','CombatLab · 挥空、左右拳、踢击、瞄准、电击、投掷、逮捕'),('FeelVIP','Boss VIP','CombatLab · 掌击、护盾、切枪、机械故障和倒地'),('FeelShotMain','Mat Rempit','Main · 摩托冲撞、侧移闪避、刹车'),('FeelShotTwo','Cable Thief','Lvl2 · 断电场景、充能、三层过载')]:
 f=out/'Clips'/(k+'.mp4')
 if not f.is_file():continue
 d=json.loads(f.with_suffix('.json').read_text())
 assert d['peak']>0
 body+=f'<article><small>{k} &nbsp; / &nbsp; {d["frames"]} FRAMES &nbsp; / &nbsp; {d["audio_seconds"]:.1f} S</small><h3>{name}</h3><video controls playsinline preload="metadata" src="Clips/{k}.mp4"></video><p>{tags}</p><a href="Clips/{k}.mp4">打开 MP4</a><a href="Clips/{k}.wav">单独回听 WAV</a></article>'
body+='</section>'
def perf(k,scene):
    f=out/(k+'_profile.json')
    if not f.exists():return None
    return json.loads(f.read_text())['segments'].get(scene)
cards=[]
for title,scene,old,new in [('Main · 摩托冲撞','Main fight','FeelRefMain','VisualDuelGlowMain'),('Lvl2 · 断电交战','Lvl2 fight','FeelRefTwo','VisualDuelGlowTwo'),('Tower · 干扰装置','Tower fight','FeelStageTower',route),('Boss · 终局','Boss','FeelStageTower',route)]:
    a,b=perf(old,scene),perf(new,scene)
    if not (a and b):continue
    cards.append(f'<article><small>{html.escape(title)}</small><h3>{a["avg_fps"]:.2f} → {b["avg_fps"]:.2f} FPS</h3><p>P95 帧时间 {a["p95"]:.2f} → {b["p95"]:.2f} ms</p></article>')
if cards:
    body+='<h2>1080p 实测</h2><p>GTX 1650 Ti · Medium · VisualD → 第二版。截图读回会产生长帧。Tower 与 Boss 的路线、重试次数有差异，各段的采样帧数见性能报告。</p><section class=grid>'+''.join(cards)+'</section>'
body+='<h2 id=compare>VisualD 与本次版本</h2><p>每行左侧为 VisualD，右侧为本次实机画面。取自同一场景的独立对战，动作相位可能略有差异。</p>'
for k,caption in [('Comparison','Main 与 Lvl2 · 同分辨率和画质'),('Scanner','左侧 VisualD，右侧第二版。前两行是 Tower 的 HOSTILE、距离和逮捕前提示。末行是 Main 提交逮捕之后。'),('Current','完整流程采样 · 第二版'),('PlayerShots','玩家输入与装置观察'),('VIPShots','Boss 实验场景')]:
 if (out/(k+'.jpg')).exists():body+=f'<figure><a href="{k}.jpg"><img alt="{caption}" src="{k}.jpg" loading="lazy"></a><figcaption>{caption}</figcaption></figure>'
(out/'Review.html').write_text(body+'</main></html>',encoding='utf8')

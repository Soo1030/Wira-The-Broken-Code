"""Blender 4.4 VSE; use UE wall-clock timestamps and the matching master audio, without interpolation."""
import sys,re,bpy,struct,wave,json,math,array
from pathlib import Path
run=sys.argv[-1]
assert re.fullmatch(r'\w+',run)
root=Path(__file__).resolve().parents[2]
raw=(root/'Saved/Logs'/(run+'.log')).read_text(encoding='utf8',errors='replace')
assert 'Result={Success}' in raw and 'FIGHT_CHECK FAIL' not in raw
out=root/'Saved/Feel/Clips'
out.mkdir(parents=True,exist_ok=True)
src=root/'Saved/WalkQA'/run/'Saved/Feel'
data=array.array('f')
ch,rate,duration=re.search(r'FEEL_MASTER (\d+) (\d+) ([\d.]+)',raw).groups()
ch=int(ch);rate=int(rate)
with (src/'mix.f32').open('rb') as f:data.frombytes(f.read())
n=len(data)//ch
assert n>0 and ch in (1,2)
peak=max(map(abs,data))
assert peak>.001 and len(data)==n*ch
rms=[round(math.sqrt(sum(x*x for x in data[k::ch])/n),6) for k in range(ch)]
diff=sum(abs(data[i]-data[i-1]) for i in range(1,len(data),ch))/n if ch==2 else None
meta=dict(rate=rate,channels=ch,rms=rms,peak=peak,difference=diff,over=sum(abs(x)>1 for x in data),audio_seconds=n/rate,clock_seconds=float(duration))
sound=out/(run+'.wav')
with wave.open(str(sound),'wb') as f:
    f.setparams((ch,2,rate,n,'NONE',''))
    f.writeframes(array.array('h',(round(max(-1,min(1,v))*32767) for v in data)).tobytes())
paths=[]
for name,t,clock in re.findall(r'LogTemp: Display: FEEL_FRAME (\w+) ([.\d]+) ([.\d]+)',raw):
    p=src/(name+'.png')
    if p.exists():paths.append((p,float(t),float(clock)))
meta['frames']=len(paths)
print('REVIEW',meta)
(out/(run+'.json')).write_text(json.dumps(meta,indent=2))
if len(paths)<=8:sys.exit(0)
scene=bpy.context.scene
editor=scene.sequence_editor_create()
r=scene.render
r.use_sequencer=True
with paths[0][0].open('rb') as f:r.resolution_x,r.resolution_y=struct.unpack('>II',f.read(24)[16:24])
r.resolution_percentage=100;r.fps=24;r.image_settings.file_format='FFMPEG'
r.ffmpeg.format='MPEG4';r.ffmpeg.codec='H264'
r.ffmpeg.constant_rate_factor='MEDIUM';r.ffmpeg.ffmpeg_preset='REALTIME'
r.ffmpeg.audio_codec='AAC';r.ffmpeg.audio_bitrate=192
r.filepath=str(out/(run+'.mp4'))
r.threads_mode='FIXED';r.threads=3
scene.view_settings.view_transform='Standard'
scene.frame_start=1;scene.frame_end=round(r.fps*n/rate)
mix_seconds=float(re.search(r'FEEL_MASTER \d+ \d+ [.\d]+ ([.\d]+)',raw)[1])
use_device=mix_seconds>0 and abs(mix_seconds-n/rate)<.16
meta['clock']='device' if use_device else 'wall scaled to recorded length'
meta['device_seconds']=mix_seconds
(out/(run+'.json')).write_text(json.dumps(meta,indent=2))
editor.strips.new_sound(run,str(sound),channel=2,frame_start=1)
prior=None
for p,wall,timeline in paths:
    t=timeline if use_device else wall*(n/rate)/float(duration)
    pos=1+round(t*r.fps)
    if pos>scene.frame_end or (prior and pos<=prior.frame_start):continue
    if prior:prior.frame_final_end=pos
    prior=editor.strips.new_image(p.stem,str(p),channel=1,frame_start=pos if prior else 1)
prior.frame_final_end=scene.frame_end+1
bpy.ops.render.render(animation=True)

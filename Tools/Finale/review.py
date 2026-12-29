"""Blender 4.4 VSE. Make a time-sampled review from actual Unreal frames.
Arguments after -- are log basename and absolute folder with Review*.png.
No in-between motion, generated images or audio.
"""
import sys,re,bpy
from pathlib import Path
log,src=sys.argv[sys.argv.index('--')+1:]
root=Path(__file__).resolve().parents[2]
raw=(root/'Saved/Logs'/(log+'.log')).read_text(encoding='utf8',errors='replace')
shots=[(n,float(t)) for n,t in re.findall(r'LogTemp: Display: REVIEW_FRAME (Review\w+_\d+) ([.\d]+)',raw) if (Path(src)/(n+'.png')).exists()]
assert len(shots)>8
dest=root/'Saved/Finale'/log
assert not dest.with_suffix('.mp4').exists()
scene=bpy.context.scene
editor=scene.sequence_editor_create()
render=scene.render
render.use_sequencer=True
import struct
with (Path(src)/(shots[0][0]+'.png')).open('rb') as frame:
    render.resolution_x,render.resolution_y=struct.unpack('>II',frame.read(24)[16:24])
render.resolution_percentage=100
render.fps=24;render.image_settings.file_format='FFMPEG'
render.ffmpeg.format='MPEG4';render.ffmpeg.codec='H264'
render.ffmpeg.constant_rate_factor='MEDIUM'
render.ffmpeg.ffmpeg_preset='REALTIME'
render.ffmpeg.audio_codec='NONE'
render.filepath=str(dest)+'.mp4'
render.threads_mode='FIXED';render.threads=2
scene.view_settings.view_transform='Standard'
scene.frame_start=1
k=1
for i,(n,t) in enumerate(shots):
    strip=editor.strips.new_image(n,str(Path(src)/(n+'.png')),channel=1,frame_start=k)
    dur=shots[i+1][1]-t if i<len(shots)-1 else .25
    k+=max(1,round(24*min(.4,dur if dur>0 else .1)))
    strip.frame_final_end=k
scene.frame_end=k-1
print('REVIEW_ENCODER',len(shots),'samples',k-1,'frames',flush=True)
bpy.ops.render.render(animation=True)

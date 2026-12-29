"""Untextured topology review. Actual target FBX + the exact pre-bake UE key tracks."""
from pathlib import Path
import bpy,sys,math,numpy as np
sys.path.insert(0,str(Path(__file__).parent))
from perform import Rig,V,root,keys,vis,sample
from mathutils import Matrix
out=vis/'Angles';out.mkdir(exist_ok=True)
M=Matrix.Diagonal((1,-1,1))
for tag in ('Visor','MatRempit','VIP','Rover','Cable'):
 if '--' in sys.argv and tag not in sys.argv:continue
 bpy.ops.wm.read_factory_settings(use_empty=True)
 sc=bpy.context.scene;sc.unit_settings.scale_length=.01
 folder=vis if tag=='Visor' else root.parent/('CityQA/MatRempit' if tag=='MatRempit' else 'CombatArt/Build')
 bpy.ops.import_scene.fbx(filepath=str(folder/('SK_'+tag+'.fbx')),use_anim=False)
 r=next(o for o in sc.objects if o.type=='ARMATURE')
 rig=Rig((vis if tag=='Visor' else root)/'Rigs'/(tag+'.txt'))
 if tag=='MatRempit':
  print('RIDER BONES',r.scale,[b.name for b in r.data.bones][:16],flush=True)
  for b in r.data.bones:b.name=b.name.split(':')[-1]
  assert 'Hips' in r.pose.bones
  bpy.ops.import_scene.fbx(filepath=str(root/'Build/SM_FinFrame.fbx'))
  bike=list(bpy.context.selected_objects)
  for o in bike:o.rotation_euler.z-=math.pi/2
 sc.render.engine='BLENDER_WORKBENCH'
 sc.display.render_aa='OFF'
 sc.display.shading.light='STUDIO';sc.display.shading.color_type='SINGLE'
 sc.display.shading.show_cavity=True;sc.display.shading.cavity_type='BOTH'
 sc.render.resolution_x=184;sc.render.resolution_y=184;sc.render.resolution_percentage=100
 data=bpy.data.cameras.new('Check');cam=bpy.data.objects.new('Check',data);sc.collection.objects.link(cam)
 sc.camera=cam;data.type='ORTHO';data.clip_start=.1;data.clip_end=950
 selected=sorted(keys.glob('A_Vis_'+tag+'_*.txt'))
 if '--existing' in sys.argv:
  selected=[p for p in sorted((root/'Keys').glob('A_Fin_'+tag+'_*.txt')) if p.stem.split('_')[-1] in ('Fall','Hurt','Shock','Knockdown','Kneel','Cuffed','Impact','Brace','Hide') and not (keys/('A_Vis_'+tag+'_'+p.stem.split('_')[-1]+'.txt')).exists()]
 for file in selected:
  action=file.stem.split('_')[-1]
  if tag=='MatRempit':
   for o in bike:o.hide_render=action not in ('Ride','Rush','Brake')
  data.ortho_scale=126 if tag=='Visor' else 248
  point=V((0,-31,137) if tag=='Visor' else (0,-12,100))
  rows=list(sample(file))
  sheet=np.zeros((184*3,184*6,4),dtype=np.float32)
  for j,t in enumerate([0,.18,.31,.4,.6,.96]):
   pts,w=rig.fk(*rows[round(t*(len(rows)-1))])
   targets={}
   for n in rig.names:
    if n not in r.pose.bones:continue
    rot=M@(w[n]@rig.world[n].inverted()).to_matrix()@M
    m=rot.to_4x4()@r.matrix_world@r.data.bones[n].matrix_local
    m.translation=M@pts[n]
    targets[n]=r.matrix_world.inverted()@m
    parent=rig.parent[n];pb=r.pose.bones[n]
    if parent in targets:
     pb.matrix_basis=pb.bone.matrix_local.inverted()@pb.parent.bone.matrix_local@targets[parent].inverted()@targets[n]
    else:pb.matrix_basis=pb.bone.matrix_local.inverted()@targets[n]
   bpy.context.view_layer.update()
   for i,d in enumerate([(0,-380,10),(390,0,8),(243,-280,85)]):
    cam.location=point+V(d);cam.rotation_euler=(point-cam.location).to_track_quat('-Z','Y').to_euler()
    sc.render.filepath=str(out/'sampling.png')
    bpy.ops.render.render(write_still=True)
    img=bpy.data.images.load(sc.render.filepath,check_existing=False)
    sheet[(2-i)*184:(3-i)*184,j*184:(j+1)*184]=np.array(img.pixels[:]).reshape(184,184,4)
    bpy.data.images.remove(img)
  img=bpy.data.images.new('Strip',width=184*6,height=184*3)
  img.pixels.foreach_set(sheet.flatten())
  img.filepath_raw=str(out/(tag+'_'+action+'.png'));img.file_format='PNG';img.save();bpy.data.images.remove(img)
  print('ANGLES',tag,action,flush=True)

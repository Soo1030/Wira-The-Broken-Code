"""Import-only conversion. Coordinates in cm. Bike faces X. No changes to originals."""
from pathlib import Path
import bpy,bmesh,json,struct,math
from mathutils import Matrix,Vector
root=Path('Saved/Finale').resolve()
dst=root/'Build'
dst.mkdir(exist_ok=True)
def reset():
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.context.scene.unit_settings.system='METRIC'
 bpy.context.scene.unit_settings.scale_length=.01
def save(name,objs):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objs:o.select_set(True)
 bpy.context.view_layer.objects.active=objs[0]
 if len(objs)>1:bpy.ops.object.join()
 o=objs[0]
 bpy.ops.object.material_slot_remove_unused()
 bpy.ops.export_scene.fbx(filepath=str(dst/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',path_mode='STRIP',use_mesh_modifiers=False)
 print('PROP',name,len(o.data.polygons),[s.name for s in o.material_slots],flush=True)
def tex(f,name,size,linear):
 im=bpy.data.images.load(str(f),check_existing=False)
 if linear:im.colorspace_settings.name='Non-Color'
 w,h=im.size
 factor=min(1,size/max(w,h))
 if factor<1:im.scale(round(w*factor),round(h*factor))
 im.file_format='PNG';im.filepath_raw=str(dst/(name+'.png'));im.save()
 bpy.data.images.remove(im)
reset()
f=next((root/'Source').glob('*.fbx'))
bpy.ops.import_scene.fbx(filepath=str(f),global_scale=.01)
o=next(x for x in bpy.context.scene.objects if x.type=='MESH')
o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4)
scale=73/(max(v.co.x for v in o.data.vertices)-min(v.co.x for v in o.data.vertices))
for v in o.data.vertices:v.co=Vector((-v.co.x*scale-9,-v.co.y*scale,v.co.z*scale+7.2))
o.data.materials.clear();o.data.materials.append(bpy.data.materials.new('Bullpup'))
save('SM_FinBullpup',[o])
for suffix,label in [('map','Base'),('normalMap','Normal'),('metalnessMap','Metal'),('roughnessMap','Rough')]:
 tex(root/'Source/textures'/('conversion_material_0_'+suffix+'.png'),'T_Bullpup_'+label,2048 if label in ('Base','Normal') else 1024,label!='Base')
reset()
f=Path('D:/Downloads/2017_suzuki_gsx-r_600.glb')
bpy.ops.import_scene.gltf(filepath=str(f))
with f.open('rb') as fp:
 fp.seek(12);n,_=struct.unpack('<II',fp.read(8));g=json.loads(fp.read(n));fp.read(8);data=fp.read()
# Livery and equipment share small PBR sets. Drop the stationary paddock stand.
parts={'Frame':[],'Front':[],'Rear':[]}
names={m['name']:i for i,m in enumerate(g['materials'])}
mats={}
for o in list(bpy.context.scene.objects):
 if o.type!='MESH':continue
 idx=names[o.material_slots[0].name]
 if idx==16:continue
 spec={0:'Mech',3:'Lamp',5:'Paint',8:'Cockpit',11:'Rims',12:'FrontRubber',13:'RearRubber'}.get(idx,'Steel' if idx in (1,4,9,10,14,15) else 'Carbon')
 if spec not in mats:mats[spec]=bpy.data.materials.new('Bike'+spec if idx in (0,3,5,8,11,12,13) else spec)
 mat=mats[spec]
 geo=o.data.copy();geo.transform(o.matrix_world);geo.materials.clear();geo.materials.append(mat)
 for group in (['Front','Rear'] if idx in (9,11) else ['Front'] if idx==12 else ['Rear'] if idx==13 else ['Frame']):
  bm=bmesh.new();bm.from_mesh(geo)
  if idx in (9,11):
   bmesh.ops.delete(bm,geom=[v for v in bm.verts if (v.co.x>0)!=(group=='Front')],context='VERTS')
  shift={'Front':Vector((70.7,0,29.91)),'Rear':Vector((-69.2,0,35.25)),'Frame':Vector((0,0,1.62))}[group]
  for v in bm.verts:
   # glTF importer already applies 1/scale_length to give centimetres.
   if group=='Frame':v.co.z+=.023*(v.co.x-70.7)
   v.co-=shift
  mesh=bpy.data.meshes.new(spec);bm.to_mesh(mesh);bm.free()
  ob=bpy.data.objects.new(group+'_'+spec,mesh);bpy.context.collection.objects.link(ob);mesh.materials.append(mat)
  if len(mesh.polygons)>5200:
   bpy.context.view_layer.objects.active=ob
   dec=ob.modifiers.new('Reduced','DECIMATE');dec.ratio=.38 if idx in [0,5,8] else .65
   bpy.ops.object.modifier_apply(modifier=dec.name)
  parts[group].append(ob)
for key,meshes in parts.items():save('SM_Fin'+key,meshes)
for i,label in [(0,'Mech'),(3,'Lamp'),(5,'Paint'),(8,'Cockpit'),(11,'Rims'),(12,'FrontRubber'),(13,'RearRubber')]:
 m=g['materials'][i];p=m['pbrMetallicRoughness']
 for tag,t in [('Base',p['baseColorTexture']),('ORM',p['metallicRoughnessTexture']),('Normal',m['normalTexture'])]:
  im=g['images'][g['textures'][t['index']]['source']]
  b=g['bufferViews'][im['bufferView']];start=b.get('byteOffset',0)
  tmp=root/('bike'+str(i)+tag+('.png' if 'png' in im['mimeType'] else '.jpg'));tmp.write_bytes(data[start:start+b['byteLength']])
  tex(tmp,'T_Bike'+label+'_'+tag,1024 if i in [0,5,8] else 512,tag!='Base')
print('ALL_PROPS',flush=True)

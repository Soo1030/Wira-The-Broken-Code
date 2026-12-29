"""Bake the actual Wira gloves into controller-local morphs. Read-only source .blend."""
import bpy,bmesh,sys
from mathutils import Vector, Matrix
from pathlib import Path
out=Path(__file__).resolve().parents[2]/'Saved/SharedXR'
scene=bpy.context.scene
source=next(i for i in scene.objects if i.type=='MESH' and i.name=='SkinVisor')
arm=next(i for i in scene.objects if i.type=='ARMATURE')
assert len(arm.data.bones)==52 and scene.unit_settings.scale_length<.011
for side,k in [('Left',1),('Right',-1)]:
    o=source.copy()
    o.data=source.data.copy()
    scene.collection.objects.link(o)
    bm=bmesh.new()
    bm.from_mesh(o.data)
    def keep(v):
        x,y,z=o.matrix_world@v.co
        return x*k>33 and z<=114
    bmesh.ops.delete(bm,geom=[v for v in bm.verts if not keep(v)],context='VERTS')
    caps=bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary],sides=0)['faces']
    bmesh.ops.triangulate(bm,faces=caps)
    bm.to_mesh(o.data);bm.free()
    origin=Vector((52*k,-3.35,99.6))
    def coords(obj):return [obj.matrix_world@v.co-origin for v in obj.data.vertices]
    rest=coords(o)
    samples={}
    for name,frame in [('Rest',1),('Fist',21),('Sidearm',31),('Bullpup',41),('Support',51)]:
        scene.frame_set(frame)
        deps=bpy.context.evaluated_depsgraph_get()
        samples[name]=coords(o.evaluated_get(deps))
        assert len(samples[name])==len(rest)
    # Index-only variation so trigger pressure never opens the other fingers.
    weights=[min(1.,sum(g.weight for g in v.groups if 'Index' in o.vertex_groups[g.group].name)) for v in o.data.vertices]
    samples['Press']=[base+w*(a-b) for base,w,a,b in zip(rest,weights,samples['Fist'],samples['Sidearm'])]
    samples['Point']=[a.lerp(base,w) for base,w,a in zip(rest,weights,samples['Support'])]
    o.modifiers.clear()
    o.vertex_groups.clear()
    o.parent=None;o.matrix_world=Matrix.Identity(4)
    for v,p in zip(o.data.vertices,rest):v.co=p
    o.data.update()
    assert len(rest)>450 and max(p.length for p in rest)<27
    o.shape_key_add(name='Basis')
    for name,arr in samples.items():
        key=o.shape_key_add(name=name,from_mix=False)
        for v,p in zip(key.data,arr):v.co=p
        key.value=0
        print(side,name,len(arr),max((v-w).length for v,w in zip(rest,arr)))
    bpy.ops.object.select_all(action='DESELECT')
    rig=bpy.data.armatures.new('Glove')
    root=bpy.data.objects.new('GripRig'+side,rig)
    scene.collection.objects.link(root)
    bpy.context.view_layer.objects.active=root
    root.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for name,point in [('Wrist',(0,0,0)),('Forward',(0,0,-5)),('Top',(0,-5,0))]:
        b=rig.edit_bones.new(name)
        b.head=Vector(point);b.tail=b.head+Vector((1,0,0))
        if name!='Wrist':b.parent=rig.edit_bones['Wrist']
    bpy.ops.object.mode_set(mode='OBJECT')
    o.name='Wira'+side
    o.parent=root
    o.modifiers.new(name='Skin',type='ARMATURE').object=root
    o.vertex_groups.new(name='Wrist').add(list(range(len(rest))),1,'REPLACE')
    o.select_set(True)
    path=out/('SK_XR'+side+'.fbx')
    bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH','ARMATURE'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',add_leaf_bones=False,axis_forward='-Y',axis_up='Z',bake_anim=False,use_mesh_modifiers=False,mesh_smooth_type='FACE',path_mode='STRIP')

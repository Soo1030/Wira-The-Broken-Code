"""Run with Blender 4.4 --background --factory-startup --disable-autoexec."""
import bpy, zipfile, json, numpy as np
from pathlib import Path
root=Path(__file__).resolve().parents[2]
out=root/'Saved/CombatArt'
out.mkdir(exist_ok=True)
def source(label):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if label=='Hero':
        bpy.ops.wm.open_mainfile(filepath='D:/Downloads/Meshy_AI_Wira_Combat_Form_1026060012_texture.blend',load_ui=False,use_scripts=False)
    elif label=='Rempit':
        bpy.ops.wm.open_mainfile(filepath=str(root/'Saved/CityQA/MatRempit/MatRempit_Work.blend'),load_ui=False,use_scripts=False)
    else:
        d=out/label
        d.mkdir(exist_ok=True)
        with zipfile.ZipFile('D:/Downloads/'+{'Cable':'cable thief','Rover':'scavenger','VIP':'finalbossvip'}[label]+'.zip') as z:
            for n in z.namelist():
                if n.endswith(('.fbx','.png')) and 'source_' not in n:
                    file=d/Path(n).name
                    if not file.exists():file.write_bytes(z.read(n))
        bpy.ops.import_scene.fbx(filepath=str(next(d.glob('*.fbx'))),use_anim=False)
    return max((o for o in bpy.context.scene.objects if o.type=='MESH'),key=lambda o:len(o.data.vertices))
def points(o):
    xyz=np.empty(len(o.data.vertices)*3,np.float32)
    o.data.vertices.foreach_get("co",xyz)
    m=np.array(o.matrix_world)
    return xyz.reshape(-1,3)@m[:3,:3].T+m[:3,3]
if __name__=='__main__':
    for label in ['Rempit','Cable','Rover','VIP','Hero']:
        o=source(label)
        data={'objects':[(i.name,i.type,len(i.vertex_groups),len(i.data.polygons) if i.type=='MESH' else 0) for i in bpy.context.scene.objects][:30],
          'images':[(i.name, list(i.size),bool(i.packed_file)) for i in bpy.data.images],
          'materials':[(m.name,[(n.name,n.image.name if getattr(n,'image',None) else None,[(l.to_node.name,l.to_socket.name) for s in n.outputs for l in s.links]) for n in m.node_tree.nodes]) for m in o.data.materials if m and m.use_nodes],
          'bones':{i.name:{b.name: [b.parent.name if b.parent else None,list(i.matrix_world@b.head_local),list(i.matrix_world@b.tail_local)] for b in i.data.bones} for i in bpy.context.scene.objects if i.type=='ARMATURE'}}
        v=points(o)
        data.update(bounds=[v.min(0).tolist(),v.max(0).tolist()],verts=len(v),uv=len(o.data.uv_layers))
        (out/(label+'.json')).write_text(json.dumps(data,indent=2))
        print(label,len(v),v.min(0),v.max(0),flush=True)
        np.save(out/(label+'.npy'),v)

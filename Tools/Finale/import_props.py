"""Run in UE 5.7 editor. Never replace a package on re-run."""
from pathlib import Path
import unreal as u
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Finale/Build'
root='/Game/Wira/Campaign/Combat'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
def props(x,**kv):
    for k,v in kv.items():x.set_editor_property(k,v)
    return x
def old(name):
    return lib.load_asset(root+'/'+name) if lib.does_asset_exist(root+'/'+name) else None
def save(x):
    assert lib.save_loaded_asset(x,False),x
    return x
def get(name):
    if old(name):return old(name)
    f=next(src.glob(name+'.*'))
    t=props(u.AssetImportTask(),filename=str(f),destination_path=root,destination_name=name,automated=True,save=False,replace_existing=False)
    if f.suffix=='.fbx':
        sk=name.startswith('SK_')
        opt=props(u.FbxImportUI(),automated_import_should_detect_type=False,import_as_skeletal=sk,import_mesh=True,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if sk else u.FBXImportType.FBXIT_STATIC_MESH)
        if sk:props(opt.skeletal_mesh_import_data,import_morph_targets=False)
        else:props(opt.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False)
        props(t,options=opt,factory=u.FbxFactory())
    tools.import_asset_tasks([t])
    u.log('WIRA_IN '+str(t.imported_object_paths))
    obj=next(x for x in t.get_objects() if x.get_name()==name)
    if isinstance(obj,u.Texture2D):
        props(obj,srgb=name.endswith('Base'),max_texture_size=2048)
        if name.endswith('Normal'):props(obj,compression_settings=u.TextureCompressionSettings.TC_NORMALMAP,flip_green_channel=True)
        elif not name.endswith('Base'):props(obj,compression_settings=u.TextureCompressionSettings.TC_MASKS)
        save(obj)
    if isinstance(obj,u.SoundWave):save(obj)
    return obj
def node(ty,x,y,**kw):
    return props(ed.create_material_expression(mat,getattr(u,'MaterialExpression'+ty),x,y),**kw)
def link(n,p,channel=''):
    assert ed.connect_material_property(n,channel,getattr(u.MaterialProperty,'MP_'+p)),p
def finish():
    ed.recompile_material(mat);save(mat)
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')

def make(k):
    global mat
    label='M_'+k
    if old(label):return old(label)
    mat=tools.create_asset(label,root,u.Material,u.MaterialFactoryNew())
    for i,kind in enumerate(['Base','Normal']+(['Metal','Rough'] if k=='Bullpup' else ['ORM'])):
        tex=get('T_'+k+'_'+kind)
        sample=node('TextureSample',-490,i*250,texture=tex,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+('COLOR' if kind=='Base' else 'NORMAL' if kind=='Normal' else 'MASKS')))
        if kind=='Base':link(sample,'BASE_COLOR','RGB')
        if kind=='Normal':link(sample,'NORMAL','RGB')
        if kind in ['ORM','Metal']:link(sample,'METALLIC','B' if kind=='ORM' else 'R')
        if kind in ['ORM','Rough']:link(sample,'ROUGHNESS','G' if kind=='ORM' else 'R')
    finish()
    return mat
for label in ['Bullpup','Frame','Front','Rear']:
    n='SM_Fin'+label
    if not old(n):
        mesh=get(n)
        u.log('FIN_BOUNDS '+n+' '+str(mesh.get_bounds()))
        ext=mesh.get_bounds().box_extent
        assert abs(ext.x-{'Bullpup':36.5,'Frame':95,'Front':30,'Rear':32}[label])<7
        for i,slot in enumerate(mesh.get_editor_property('static_materials')):
            key=str(slot.get_editor_property('material_slot_name'))
            u.log('FIN_SLOT '+n+' '+key)
            surface=old('M_'+key) or make(key)
            mesh.set_material(i,surface)
        save(mesh)
    else:
        mesh=old(n)
        assert all(mesh.get_material(i) is not None for i in range(len(mesh.get_editor_property('static_materials'))))
u.log('FIN_PROPS_OK')

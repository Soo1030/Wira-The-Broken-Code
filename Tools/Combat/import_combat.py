"""Run in UE 5.7 editor. Never replace a package on re-run."""
from pathlib import Path
import unreal as u
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'CombatArt/Build'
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
for f in sorted(src.glob('S_*.wav')):get(f.stem)
for label in ['Carbon','Steel','Blue','Gold','Field','Glow']:
    key='M_'+label
    if old(key):continue
    mat=tools.create_asset(key,root,u.Material,u.MaterialFactoryNew())
    color={'Carbon':(.018,.026,.038),'Steel':(.18,.24,.31),'Blue':(.015,1.2,3),'Gold':(3,.41,.04)}.get(label,(.03,.65,1.2))
    glow=label not in ('Carbon','Steel')
    if glow:props(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT,used_with_skeletal_mesh=True)
    link(node('VectorParameter',-360,0,parameter_name='Tint',default_value=u.LinearColor(*color,1)),'EMISSIVE_COLOR' if glow else 'BASE_COLOR')
    if label=='Field':
        props(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True)
        link(node('ScalarParameter',-360,265,parameter_name='Energy',default_value=.18),'OPACITY')
    finish()
for n in ('SM_RushBike','SM_RushWheel','SM_PulseKit'):
    if old(n):continue
    mesh=get(n)
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        k=str(slot.get_editor_property('material_slot_name'))
        u.log('WIRA_SLOT '+k)
        mesh.set_material(i,old('M_'+k) or old('M_Steel'))
    save(mesh)
for label in ('Cable','Rover','VIP','Hero','Guard'):
    name='SK_'+label
    if old(name):continue
    tag='Hero' if label=='Guard' else label
    key='M_'+tag
    mat=old(key)
    if not mat:
        mat=tools.create_asset(key,root,u.Material,u.MaterialFactoryNew())
        props(mat,used_with_skeletal_mesh=True)
        if label=='VIP':props(mat,blend_mode=u.BlendMode.BLEND_MASKED)
        for i,k in enumerate(['Base','Normal']+(['ORM'] if tag=='Hero' else ['Rough','Metal'])):
            tex=get('T_'+tag+'_'+k)
            sampler='NORMAL' if k=='Normal' else 'COLOR' if k=='Base' else 'MASKS'
            sample=node('TextureSample',-680,i*345,texture=tex,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+sampler))
            if k=='Base':
                link(sample,'BASE_COLOR','RGB')
                if label=='VIP':
                    fade=node('ScalarParameter',-695,-220,parameter_name='Fade',default_value=-.5)
                    sub=node('Subtract',-255,-146)
                    assert ed.connect_material_expressions(sample,'R',sub,'A')
                    assert ed.connect_material_expressions(fade,'',sub,'B')
                    link(sub,'OPACITY_MASK')
            if k=='Normal':link(sample,'NORMAL','RGB')
            if k in ('ORM','Rough'):link(sample,'ROUGHNESS','G' if k=='ORM' else 'R')
            if k in ('ORM','Metal'):link(sample,'METALLIC','B' if k=='ORM' else 'R')
        finish()
    mesh=get(name)
    sk=mesh.get_editor_property('skeleton')
    u.log('WIRA_BODY '+str((name,mesh.get_bounds(),sk)))
    assert sk and 68<mesh.get_bounds().box_extent.z<124
    slots=list(mesh.get_editor_property('materials'))
    for s in slots:s.set_editor_property('material_interface',mat)
    props(mesh,materials=slots)
    save(sk);save(mesh)
for f in src.glob('S_*.wav'):
    assert old(f.stem).get_editor_property('duration')>0
u.log('WIRA_ART_READY '+str(len(lib.list_assets(root))))
u.SystemLibrary.quit_editor()

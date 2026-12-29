"""Run in UE 5.7 editor. Never replace a package on re-run."""
from pathlib import Path
import unreal as u
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Visual'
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

u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
assert '-WiraVisual' in u.SystemLibrary.get_command_line()
if not old('SK_Visor'):
    assert not old('SK_Visor_Skeleton')
    obj=get('SK_Visor')
    sk=obj.get_editor_property('skeleton')
    assert sk.get_name()=='SK_Visor_Skeleton'
    mat=old('M_Hero')
    slots=list(obj.get_editor_property('materials'))
    assert mat and slots
    for slot in slots:slot.set_editor_property('material_interface',mat)
    props(obj,materials=slots)
    save(sk);save(obj)
u.SystemLibrary.execute_console_command(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),'Wira.ExportRigs')

"""Only import new assets into a dedicated folder. Never replace existing packages."""
from pathlib import Path
import unreal as u
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'CampaignInput'
root='/Game/Wira/Campaign'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def load(path):
    return lib.load_asset(root+'/'+path) if lib.does_asset_exist(root+'/'+path) else None
def save(a):
    if not lib.save_loaded_asset(a,False):raise RuntimeError(a.get_name())
def prop(obj,**kwargs):
    for k,v in kwargs.items():obj.set_editor_property(k,v)
def run(path,files):
    tasks=[]
    for f in files:
        if load(path+'/'+f.stem):continue
        t=u.AssetImportTask()
        prop(t,automated=True,filename=str(f),destination_path=root+'/'+path,replace_existing=False,save=False)
        if f.suffix=='.fbx':
            opt=u.FbxImportUI()
            prop(opt,import_as_skeletal=False,import_animations=False,import_materials=False,import_textures=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH)
            prop(opt.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False)
            prop(t,options=opt)
        tasks.append(t)
    if tasks:tools.import_asset_tasks(tasks)
    for t in tasks:
        if not t.imported_object_paths:raise RuntimeError(t.filename)
        for result in t.get_objects():
            if isinstance(result,u.Texture2D) and path=='UI':
                prop(result,lod_group=u.TextureGroup.TEXTUREGROUP_UI,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,srgb=True)
            if isinstance(result,u.SoundWave):
                prop(result,looping=result.get_name().startswith(('bgm_','amb_','loop_','sfx_wira_footsteps')))
            save(result)
    u.log('WIRA_IMPORT '+path+' '+str(len(tasks)))
run("UI",sorted(src.glob("*.png")))
run("Audio",sorted(src.glob("*.wav")))
run("Art",sorted(src.glob("*.jpeg")))
run("Art",sorted(src.glob("*.fbx")))
if not load('Art/M_WiraProp'):
    mat=tools.create_asset("M_WiraProp",root+"/Art",u.Material,u.MaterialFactoryNew())
    ed=u.MaterialEditingLibrary
    for i,(tex,port) in enumerate([('PropColor',u.MaterialProperty.MP_BASE_COLOR),('PropGlow',u.MaterialProperty.MP_EMISSIVE_COLOR)]):
        sample=ed.create_material_expression(mat,u.MaterialExpressionTextureSample,-500,i*360)
        prop(sample,texture=load("Art/"+tex))
        if not ed.connect_material_property(sample,"",port):raise RuntimeError(tex)
    ed.recompile_material(mat)
    save(mat)
mesh=load('Art/SM_WiraProp')
u.log('WIRA_PROP '+str(mesh.get_bounds()))
for f in src.glob("*.png"):
    a=load('UI/'+f.stem)
    assert a.get_editor_property('srgb') and a.get_editor_property('lod_group')==u.TextureGroup.TEXTUREGROUP_UI
    assert a.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_EDITOR_ICON
    assert a.get_editor_property('mip_gen_settings')==u.TextureMipGenSettings.TMGS_NO_MIPMAPS
u.log('WIRA_IMPORT verified')

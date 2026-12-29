"""Import individual production artwork. Never import design mockups or replace an existing asset."""
import unreal as u
from pathlib import Path
base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'TowerQA/Soo_HUD_v4.2_Handoff/HUD_v4.2_Assets'
png=sorted((base/'PNG').rglob('T_*.png'))
assert len(png)==24 and {f.stem for f in png}=={f.stem for f in (base/'SVG').rglob('T_*.svg')}
dest='/Game/Wira/Campaign/Hud42'
lib=u.EditorAssetLibrary
tasks=[]
for f in png:
    if lib.does_asset_exist(dest+'/'+f.stem):continue
    task=u.AssetImportTask()
    for k,v in dict(filename=str(f),destination_path=dest,destination_name=f.stem,automated=True,save=False,replace_existing=False).items():task.set_editor_property(k,v)
    tasks.append(task)
if tasks:u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for task in tasks:
    tex=task.get_objects()[0]
    assert isinstance(tex,u.Texture2D) and tex.get_name()==Path(task.get_editor_property('filename')).stem
    for key,value in dict(lod_group=u.TextureGroup.TEXTUREGROUP_UI,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
                           srgb=True,never_stream=True,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                           address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,filter=u.TextureFilter.TF_BILINEAR).items():
        tex.set_editor_property(key,value)
    assert lib.save_loaded_asset(tex,False)
for f in png:
    obj=lib.load_asset(dest+'/'+f.stem)
    assert obj and obj.get_editor_property('lod_group')==u.TextureGroup.TEXTUREGROUP_UI
u.log('VISOR_OK 24')

from pathlib import Path
import unreal as u
root='/Game/Wira/Campaign/Combat'
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'SharedXR'
def props(obj,**fields):
 for key,val in fields.items():obj.set_editor_property(key,val)
 return obj
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
assert '-WiraXRGloves' in u.SystemLibrary.get_command_line()
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
mat=lib.load_asset(root+'/M_Hero')
assert mat
for side in ['Left','Right']:
 name='SK_XR'+side
 target=root+'/'+name
 if lib.does_asset_exist(target):
  u.log('XR_EXISTING '+target)
  continue
 assert not lib.does_asset_exist(target+'_Skeleton')
 opt=props(u.FbxImportUI(),automated_import_should_detect_type=False,import_as_skeletal=True,import_mesh=True,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH)
 props(opt.skeletal_mesh_import_data,import_morph_targets=True)
 t=props(u.AssetImportTask(),filename=str(src/(name+'.fbx')),destination_path=root,destination_name=name,automated=True,save=False,replace_existing=False,options=opt,factory=u.FbxFactory())
 tools.import_asset_tasks([t])
 obj=next(x for x in t.get_objects() if x.get_name()==name)
 sk=obj.get_editor_property('skeleton')
 assert sk.get_name()==name+'_Skeleton'
 slots=list(obj.get_editor_property('materials'))
 assert slots
 for slot in slots:props(slot,material_interface=mat)
 props(obj,materials=slots)
 if hasattr(obj,'get_all_morph_target_names'):
  keys=obj.get_all_morph_target_names()
  u.log('XR_POSES '+str(keys))
  assert len(keys)==7
 for f in [sk,obj]:
  assert lib.save_loaded_asset(f,False)
 u.log('XR_GLOVE '+name+' '+str(obj.get_bounds()))
u.log('XR_HANDS_DONE')

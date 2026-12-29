"""One-time initial routing of this session's 54 imported WAVs. Never changes other audio."""
from pathlib import Path
import unreal as u

root='/Game/Wira/Campaign'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
wav=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'CampaignInput'
waves=[lib.load_asset(root+'/Audio/'+f.stem) for f in sorted(wav.glob('*.wav'))]
assert len(waves)==54 and all(isinstance(w,u.SoundWave) for w in waves)
def save(a):
    if not lib.save_loaded_asset(a,False):raise RuntimeError(a.get_name())
def group(name):
    key='SC_Wira_'+name
    path=root+'/Mix/'+key
    if lib.does_asset_exist(path):
        return lib.load_asset(path)
    sc=tools.create_asset(key,root+'/Mix',u.SoundClass,u.SoundClassFactory())
    if name=='UI':
        props=sc.get_editor_property('properties')
        props.set_editor_property('is_ui_sound',True)
        sc.set_editor_property('properties',props)
    save(sc)
    return sc
master=group('Master')
music,sfx,ui=[group(n) for n in ('Music','SFX','UI')]
children=list(master.get_editor_property('child_classes'))
assert all(sc in [music,sfx,ui] for sc in children)
if any(sc.get_editor_property('parent_class')!=master for sc in (music,sfx,ui)):
    # UE PostEditChangeProperty processes each added child separately.
    master.set_editor_property('child_classes',[])
    for i in range(1,4):
        master.set_editor_property('child_classes',[music,sfx,ui][:i])
    for sc in (master,music,sfx,ui):save(sc)
for sc in (music,sfx,ui):
    u.log('WIRA_MIX %s parent %s'%(sc,sc.get_editor_property('parent_class')))
    assert sc.get_editor_property('parent_class')==master
for w in waves:
    k=w.get_name()
    target=music if k.startswith('bgm_') else ui if k.startswith(('sfx_ui_', 'stinger_')) else sfx
    old=w.get_editor_property('sound_class_object')
    if old==target:continue
    if old and not old.get_path_name().startswith('/Engine/'):raise RuntimeError(old.get_path_name())
    w.set_editor_property('sound_class_object',target)
    if k=='sfx_stungun_hum':w.set_editor_property('looping',True)
    save(w)
u.log('WIRA_MIX assigned 54 waves')

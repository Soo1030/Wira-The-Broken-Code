"""Inspect already imported assets in the running project's AssetRegistry."""
import unreal as u
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
items=registry.get_assets_by_path('/Game/Wira/Campaign',recursive=True)
ui=audio=art=mix=0
for item in items:
    a=item.get_asset()
    if not a:raise RuntimeError(str(item.package_name))
    if '/UI/' in a.get_path_name():
        assert isinstance(a,u.Texture2D) and a.get_editor_property('srgb')
        assert a.get_editor_property('lod_group')==u.TextureGroup.TEXTUREGROUP_UI
        assert a.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_EDITOR_ICON
        assert a.get_editor_property('mip_gen_settings')==u.TextureMipGenSettings.TMGS_NO_MIPMAPS
        ui+=1
    elif isinstance(a,u.SoundWave):
        assert a.get_editor_property('duration')>0
        sc=a.get_editor_property('sound_class_object')
        expected='Music' if a.get_name().startswith('bgm_') else 'UI' if a.get_name().startswith(('sfx_ui_','stinger_')) else 'SFX'
        assert sc.get_name()=='SC_Wira_'+expected
        assert sc.get_editor_property('parent_class').get_name()=='SC_Wira_Master'
        if a.get_name()=='sfx_stungun_hum':assert a.get_editor_property('looping')
        audio+=1
    elif isinstance(a,u.SoundClass):mix+=1
    else:art+=1
u.log('WIRA_MEDIA UI=%d Audio=%d Art=%d Mix=%d'%(ui,audio,art,mix))
assert ui==29 and audio==54 and art==4 and mix==4

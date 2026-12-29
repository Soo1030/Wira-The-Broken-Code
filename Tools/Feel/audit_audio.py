"""Unreal Python. Audit existing cooked inputs without saving packages."""
import unreal as u, json
from pathlib import Path
reg=u.AssetRegistryHelpers.get_asset_registry()
reg.search_all_assets(True)
def prop(obj,key):
    try:
        value=obj.get_editor_property(key)
        if isinstance(value,u.Object):return value.get_path_name()
        return value if isinstance(value,(int,float,bool,str)) else str(value)
    except Exception:return None
data={}
for a in reg.get_assets_by_path('/Game',recursive=True):
    kind=str(a.asset_class_path.asset_name)
    key=str(a.package_name)
    if any(k in kind.lower() for k in ('audio','sound','reverb','submix','synth','sourceeffect')):
        row=dict(kind=kind)
        if kind in ('SoundWave','SoundCue','MetaSoundSource'):
            obj=a.get_asset()
            for k in ('num_channels','duration','looping','attenuation_settings','sound_class','volume','pitch'):row[k]=prop(obj,k)
        data[key]=row
out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Feel'/'audio.json'
out.parent.mkdir(exist_ok=True)
out.write_text(json.dumps(data,indent=2,sort_keys=True))
u.log('FEEL_AUDIO_AUDIT %d'%len(data))

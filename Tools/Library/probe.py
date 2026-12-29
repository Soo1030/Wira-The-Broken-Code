"""Read-only catalog of the supplied Paragon library. No package saves."""
import unreal as u
from collections import Counter
import json
from pathlib import Path
out=Path('E:/Wira_Clean_Project/Saved/Library')
reg=u.AssetRegistryHelpers.get_asset_registry()
reg.search_all_assets(True)
allpacks={}
for tag in 'Crunch Steel Riktor FengMao Kwang Khaimera Shinbi'.split():
    entries=reg.get_assets_by_path('/Game/Paragon'+tag,True)
    counts=Counter(str(x.asset_class_path.asset_name) for x in entries)
    paths={k:sorted(str(x.package_name) for x in entries if str(x.asset_class_path.asset_name)==k) for k in ('AnimSequence','ParticleSystem','NiagaraSystem','SoundWave','Texture2D')}
    allpacks[tag]=dict(counts=counts,paths=paths)
    u.log('WIRA_CATALOG '+tag+' '+str(counts))
(out/'catalog.json').write_text(json.dumps(allpacks,indent=2))
assert all(p['paths']['AnimSequence'] for p in allpacks.values())

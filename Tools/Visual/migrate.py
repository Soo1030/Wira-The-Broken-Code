"""In the library project only. AssetTools migration of a reviewed dependency closure."""
import unreal as u
import json
from pathlib import Path
out=Path('E:/Wira_Clean_Project/Saved/Library')
v=out.parent/'Visual'
sel=[json.loads((v/'preview.json').read_text())[i].split('/')[-1] for i in [4,5,6,8,10]]
fx=json.loads((out/'fx.json').read_text())
used={p:dd for p,dd in fx.items() if p.split('/')[-1] in sel}
paths=sorted(set(sum(used.values(),[])))
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
dest=out.parents[1]/'Content'
assert src.parent.name=='WiraAnimationLibrary' and (dest.parent/'Wira.uproject').exists()
assert len(used)==5 and len(paths)==72
existing=set(json.loads((out/"migrated.json").read_text()))
paths=[p for p in paths if p not in existing]
assert len(paths)==40
for p in paths:
    assert p.startswith('/Game/Paragon') and p.split('/')[3]=='FX' and '..' not in p
    rel=p[6:]+'.uasset'
    assert (src/rel).is_file() and not (dest/rel).exists(),p
r=u.AssetRegistryHelpers.get_asset_registry()
r.search_all_assets(True)
report={p:str(r.get_assets_by_package_name(p)[0].asset_class_path.asset_name) for p in paths}
assert not set(report.values()).intersection(['World','Blueprint','SkeletalMesh','Skeleton','ObjectRedirector'])
for p in used:
    assert isinstance(u.load_asset(p),u.ParticleSystem)
opts=u.MigrationOptions()
opts.set_editor_property('ignore_dependencies',True)
u.AssetToolsHelpers.get_asset_tools().migrate_packages(paths,str(dest).replace(chr(92),'/')+'/',opts)
missing=[p for p in paths if not (dest/(p[6:]+'.uasset')).exists()]
assert not missing,missing
assert all((dest/(p[6:]+'.uasset')).exists() for deps in used.values() for p in deps)
(v/'migrated.json').write_text(json.dumps(report,indent=2))
u.log('WIRA_FX_OK '+str(len(paths)))

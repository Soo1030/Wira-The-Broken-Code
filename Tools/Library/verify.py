"""Validate reloaded Library takes."""
from pathlib import Path
import math, json, unreal as u
base="/Game/Wira/Campaign/Combat/"
lib=u.EditorAssetLibrary
folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Library/Keys'
files=sorted(folder.glob('A_Lib_*.txt'))
assert {f.stem for f in files}==set(json.loads((folder.parent/'manifest.json').read_text()))
for f in files:
    sequence=lib.load_asset(base+'Takes/'+f.stem)
    track=lib.load_asset(base+'Takes/M_'+f.stem)
    with f.open() as handle:
        body=u.load_asset(handle.readline().strip())
        expected=handle.readline().split()
    assert track.get_editor_property('skeleton')==sequence.get_editor_property('skeleton')==body.get_editor_property('skeleton')
    length=sequence.get_play_length()
    assert length>.1 and abs(track.get_play_length()-length)<.01
    frames=[]
    for phase in [0,.19,.4,.46,.7,.98]:
        pose=u.AnimPoseExtensions.get_anim_pose_at_time(sequence,length*phase,u.AnimPoseEvaluationOptions())
        names=u.AnimPoseExtensions.get_bone_names(pose)
        assert list(map(str,names))==expected
        coords=[]
        for n in names:
            tr=u.AnimPoseExtensions.get_bone_pose(pose,n,u.AnimPoseSpaces.WORLD)
            coords.extend([tr.translation.x,tr.translation.y,tr.translation.z])
        assert all(math.isfinite(c) and abs(c)<800 for c in coords),f.stem
        frames.append(coords)
    delta=max(abs(a-b) for fr in frames[1:] for a,b in zip(fr,frames[0]))
    assert delta>.01,f.stem
    u.log('LIB_SAMPLE '+f.stem+' travel_cm='+str(round(delta,3)))
u.log('LIB_SAMPLES_OK '+str(len(files)))
inventory=json.loads((folder.parent/'migrated.json').read_text())
r=u.AssetRegistryHelpers.get_asset_registry()
r.search_all_assets(True)
opts=u.AssetRegistryDependencyOptions(include_soft_package_references=True,include_hard_package_references=True)
for package,kind in inventory.items():
    assets=r.get_assets_by_package_name(package)
    assert assets and str(assets[0].asset_class_path.asset_name)==kind,package
    for dep in (r.get_dependencies(package,opts) or []):
        assert not str(dep).startswith('/Game/') or str(dep) in inventory,(package,str(dep))
    if kind=='ParticleSystem':
        assert isinstance(u.load_asset(package),u.ParticleSystem)
        u.log('LIB_EFFECT '+package)
u.log('LIB_DEPENDENCIES_OK '+str(len(inventory)))

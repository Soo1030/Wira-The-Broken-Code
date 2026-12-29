"""Read-only reload of all newly baked clips in a fresh UE editor process."""
from pathlib import Path
import math
import unreal as u

def verify():
    lib = u.EditorAssetLibrary
    takes = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / 'CombatArt/Continuous'
    rows = sorted(takes.glob("A_*.txt"))
    assert rows
    for file in rows:
        a = lib.load_asset('/Game/Wira/Campaign/Combat/Takes/' + file.stem)
        assert isinstance(a, u.AnimSequence), file.stem
        with file.open(encoding='utf-8-sig') as f:
            mesh = lib.load_asset(f.readline().strip())
            expected = f.readline().split()
        assert a.get_editor_property('skeleton') == mesh.get_editor_property('skeleton')
        length = a.get_play_length()
        assert length > 0.1
        poses=[]
        for frac in (0., .2, .4, .6, .8, .99):
            pose=u.AnimPoseExtensions.get_anim_pose_at_time(a,frac*length,u.AnimPoseEvaluationOptions())
            names=u.AnimPoseExtensions.get_bone_names(pose)
            assert list(map(str,names))==expected,(file.stem,len(names),len(expected))
            coords=[]
            for name in names:
                t=u.AnimPoseExtensions.get_bone_pose(pose,name,u.AnimPoseSpaces.WORLD)
                coords.extend([t.translation.x,t.translation.y,t.translation.z])
            assert all(math.isfinite(x) and abs(x)<800 for x in coords),file.stem
            poses.append(coords)
        delta=max(abs(x-y) for pose in poses[1:] for x,y in zip(pose,poses[0]))
        assert delta > .01, (file.stem,delta)
        u.log(f'RIG_RELOAD {file.stem} sec={length:.3f} bones={len(names)} max_axis_delta_cm={delta:.2f}')
    u.log(f'RIG_RELOAD_OK clips={len(rows)}')
try:
    verify()
except Exception:
    import traceback
    u.log_error(traceback.format_exc())
finally:
    u.SystemLibrary.quit_editor()

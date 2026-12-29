"""Offline, read-only check after saving the tutorial road start."""
import json
import runpy
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
runpy.run_path(str(root / 'Tools/audit_maps_read_only.py'))
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
if not levels.load_level('/Game/Maps/TutorialMap'):
    raise RuntimeError('Cannot reopen saved TutorialMap')
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
starts = [a for a in actors if isinstance(a, u.PlayerStart)]
start, = starts
p = start.get_actor_location()
yaw = start.get_actor_rotation().yaw
if start.get_name() != 'PlayerStart_0' or max(abs(p.x-6940), abs(p.y-280), abs(p.z-176), abs(yaw-166)) > 0.1:
    raise RuntimeError('Unexpected TutorialMap start transform')
if any(a.get_name() == 'Floor_0' or a.get_actor_label() == 'Floor' for a in actors):
    raise RuntimeError('Legacy Floor still present')
before = root / 'Saved/TutorialMapStreet.json'
if before.exists():
    expected = {item['name'] for item in json.loads(before.read_text(encoding='utf-8-sig'))}
    volumes = [a for a in actors if isinstance(a, u.BlockingVolume) and a.actor_has_tag('WiraTutorialCollision')]
    assert len(volumes) == 103
    actual = {a.get_name() for a in actors if a not in volumes}
    if expected - actual != {'Floor_0'} or actual - expected:
        raise RuntimeError(f'Actor names changed. Missing {expected-actual}, added {actual-expected}')
    u.log('WALK_COMPARE legacy Floor_0 absent, 103 tagged volumes')
u.log(f'WALK_RELOADED actors={len(actors)} floor=0 start={p} yaw={yaw}')

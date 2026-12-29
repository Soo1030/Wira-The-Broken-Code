"""Headless editor smoke test. Do not run inside an interactive session with unsaved work."""
import unreal as u
from pathlib import Path
import sys
import hashlib

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0, str(ROOT / "Tools/SharedXR"))
import place_markers as placement

if "-unattended" not in u.SystemLibrary.get_command_line().lower() or "-run=pythonscript" not in u.SystemLibrary.get_command_line().lower():
    raise RuntimeError("Unattended editor only")


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


actors = u.get_editor_subsystem(u.EditorActorSubsystem)
for stage, name in enumerate(placement.MAPS):
    fn = ROOT / "Content" / (name[6:] + ".umap")
    before = digest(fn)
    world = u.EditorLoadingAndSavingUtils.load_map(name)
    assert world and world.get_path_name().split(".")[0] == name
    saved_actors = {a.get_path_name() for a in actors.get_all_level_actors()}
    placement.run()
    after = actors.get_all_level_actors()
    points = [a for a in after if a.get_path_name() not in saved_actors]
    assert len(points) == (9 if not stage else 18), [p.get_actor_label() for p in points]
    for point in points:
        assert isinstance(point, u.TargetPoint)
        assert len(point.get_editor_property("tags")) == 2
        assert not point.get_editor_property("is_spatially_loaded")
    try:
        placement.run()
        raise AssertionError("second invocation created duplicates")
    except RuntimeError as err:
        assert "Existing placement markers" in str(err)
    assert digest(fn) == before
    u.log("WIRA_MARKER_TEST stage=%d handles=%d duplicate=refused no_save=1" % (stage, len(points)))
u.log("WIRA_MARKER_TEST_DONE")

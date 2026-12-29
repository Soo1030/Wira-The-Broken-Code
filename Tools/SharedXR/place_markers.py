"""Run in the open level with Tools > Execute Python Script. No save or replacement."""
from pathlib import Path
import csv
import datetime
import shutil

MAPS = ("/Game/Maps/TutorialMap", "/Game/Maps/Main", "/Game/FirstPerson/Lvl2", "/Game/FirstPerson/Lvl_FirstPerson")
ROLES = ("EvidenceMarker", "GatewayMarker", "ReturnMarker", "RewardMarker", "RestorationTarget")


def groups(path, stage):
    with path.open(encoding="utf-8-sig") as handle:
        rows = list(csv.reader(handle, delimiter="\t"))
    result = {}
    for row in rows:
        if not row:
            continue
        key, role, x, y, z, yaw = row
        assert key.startswith(f"WiraPlacement.{stage}.") and role in ROLES
        assert role not in result.setdefault(key, {})
        result[key][role] = (float(x), float(y), float(z), float(yaw))
    assert len(result) == (2 if stage == 0 else 3)
    for key, poses in result.items():
        required = (ROLES[0], ROLES[-1]) if ".Training.Patrol." in key else ROLES
        assert set(poses) == set(required), key
    return result


def run():
    import unreal as u
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    package = world.get_path_name().split(".")[0]
    if package not in MAPS:
        raise RuntimeError("Open the actual campaign level in the editor, outside PIE.")
    stage = MAPS.index(package)
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    spec = groups(project / f"Tools/SharedXR/Placements/{stage}.tsv", stage)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    existing = set()
    for actor in actors.get_all_level_actors():
        for tag in actor.get_editor_property("tags"):
            if str(tag).startswith("WiraPlacement."):
                existing.add(str(tag))
    if existing:
        raise RuntimeError("Existing placement markers found. Edit these actors in Outliner. No changes made.")
    rel = Path(package.removeprefix("/Game/"))
    backup = project / "WiraPatchBackups" / datetime.datetime.now().strftime("%Y%m%d_%H%M%S_Markers") / "Content"
    backup.mkdir(parents=True, exist_ok=False)
    for src in (project / "Content" / rel.with_suffix(".umap"), *(
        project / "Content" / kind / rel for kind in ("__ExternalActors__", "__ExternalObjects__")
    )):
        dest = backup / src.relative_to(project / "Content")
        dest.parent.mkdir(parents=True, exist_ok=True)
        if src.is_file():
            shutil.copy2(src, dest)
        elif src.is_dir():
            shutil.copytree(src, dest)
        elif src.suffix == ".umap":
            raise FileNotFoundError(str(src))

    def make(key, role, values, title):
        x, y, z, yaw = values
        point = actors.spawn_actor_from_class(u.TargetPoint, u.Vector(x, y, z), u.Rotator(yaw=yaw))
        if not point:
            raise RuntimeError("Could not add marker. Undo before saving.")
        point.set_actor_label(title)
        point.set_folder_path("Wira/Placements")
        point.set_editor_property("tags", [u.Name(key), u.Name(role)])
        point.set_actor_hidden_in_game(True)
        # Reuse the project's WITH_EDITOR wrapper. The native flag is read-only in Python.
        u.get_default_object(u.WiraPuzzleRoom).set_persistent_actor(point, True)
        if point.get_editor_property("is_spatially_loaded"):
            raise RuntimeError("Spatial loading still enabled. Undo before saving.")
        return point

    with u.ScopedEditorTransaction("Wira placement handles"):
        for key, poses in spec.items():
            index = int(key.split(".")[2])
            title = f"L{stage}_Puzzle{index+1:02d}" if stage else ("Tutorial_Uplink" if index else "Tutorial_Patrol")
            root = make(key, "WiraGroup", poses.get("GatewayMarker", poses["EvidenceMarker"]), title+"_Placement")
            keep = u.AttachmentRule.KEEP_WORLD
            for role, transform in poses.items():
                child = make(key, role, transform, title+"_"+role)
                child.attach_to_actor(root, "None", keep, keep, keep, False)
                if child.get_attach_parent_actor() != root:
                    raise RuntimeError("Attachment failed. Use Undo and check the current level.")
    u.log("WIRA_MARKERS created %d groups for %s, unsaved. Backup %s" % (len(spec), package, backup))


if __name__ == "__main__":
    run()

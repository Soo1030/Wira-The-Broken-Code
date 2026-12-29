"""One-time offline edit. Run via -ExecutePythonScript with other Editors closed."""
from pathlib import Path
import unreal as u


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
target = 'Content/Maps/TutorialMap.umap'
backup = root / 'WiraPatchBackups/Walk_20261215_015542' / target
require((root / target).read_bytes() == backup.read_bytes(), 'Map changed since backup. Inspect first.')
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
require(not editor.get_game_world(), 'Stop Play or Simulate first.')
require(not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), 'Unsaved map present.')
require(levels.load_level('/Game/Maps/TutorialMap'), 'Unable to open TutorialMap.')
all_actors = actors.get_all_level_actors()
floor, = [a for a in all_actors if a.get_name() == 'Floor_0' and a.get_actor_label() == 'Floor']
start, = [a for a in all_actors if isinstance(a, u.PlayerStart)]
prefix = '/Game/Maps/TutorialMap.TutorialMap:PersistentLevel.'
require(floor.get_path_name() == prefix + 'Floor_0', 'Unexpected Floor owner.')
require(start.get_path_name() == prefix + 'PlayerStart_0', 'Unexpected PlayerStart owner.')
mesh = floor.get_component_by_class(u.StaticMeshComponent).static_mesh
require(mesh.get_path_name() == '/Engine/MapTemplates/SM_Template_Map_Floor.SM_Template_Map_Floor',
        'Unexpected floor mesh.')
require(any(a.get_actor_label() == 'L1_0232_Object_124' for a in all_actors), 'Street set missing.')
start.modify()
start.set_actor_location_and_rotation(u.Vector(3970, 1260, 170), u.Rotator(yaw=180), False, False)
p = start.get_actor_location()
require(abs(p.x-3970) < 1 and abs(p.y-1260) < 1 and abs(p.z-170) < 1 and
        abs(abs(start.get_actor_rotation().yaw)-180) < 1, 'PlayerStart change failed.')
require(actors.destroy_actor(floor), 'Cannot remove Floor.')
require(len(actors.get_all_level_actors()) == len(all_actors)-1, 'Unexpected actor count change.')
require((root / target).read_bytes() == backup.read_bytes(), 'Map changed during preparation.')
require(levels.save_current_level(), 'TutorialMap save failed.')
u.log('WALK_TUTORIAL_SAVED removed only Floor_0, moved PlayerStart_0')

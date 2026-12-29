"""Read-only actor inventory for the current Wira maps. Run in UE with PythonScriptPlugin."""
import unreal
from collections import Counter

editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if editor.get_game_world() or unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages() or unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages():
    raise RuntimeError("Stop Play and save your work before switching maps.")
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
assets = registry.get_assets_by_path("/Game", recursive=True)
unreal.log("WIRA_CLASSES %s" % dict(Counter(str(a.asset_class_path.asset_name) for a in assets)))
failed = []

MAPS = (
    "/Game/Maps/Main",
    "/Game/Maps/TutorialMap",
    "/Game/FirstPerson/Lvl2",
)


def actor_matches(actor, class_name):
    cls = getattr(unreal, class_name, None)
    if cls is not None:
        try:
            return isinstance(actor, cls)
        except TypeError:
            pass
    return actor.get_class().get_name() == class_name


def ref_name(value):
    if value is None:
        return "None"
    try:
        return value.get_actor_label()
    except Exception:
        return str(value)


def prop(actor, name):
    try:
        return actor.get_editor_property(name)
    except Exception as error:
        return "<unavailable: %s>" % error


for map_path in MAPS:
    unreal.log("WIRA_READ_ONLY_MAP_AUDIT_BEGIN %s" % map_path)
    try:
        if not levels.load_level(map_path):
            raise RuntimeError("load_level returned false")
        world = editor.get_editor_world()
        if world.get_path_name().split('.')[0] != map_path:
            raise RuntimeError("Wrong world: " + world.get_path_name())
        unreal.log("WIRA_MODE %s" % prop(world.get_world_settings(), "default_game_mode"))
        subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        actors = list(subsystem.get_all_level_actors())
    except Exception as error:
        failed.append(map_path)
        unreal.log_error("WIRA_READ_ONLY_MAP_LOAD_FAILED %s: %s" % (map_path, error))
        continue

    names = (
        "PlayerStart", "WiraCharacter", "WiraMissionSetup", "WiraLevelPortal",
        "WiraExitTerminal", "WiraEvidencePickup", "WiraEnemyCharacter",
        "WiraEncounterSpawner", "WiraPuzzleStation", "WiraPuzzleGateway",
        "WiraPuzzleRoom", "WiraPuzzleClue", "NavMeshBoundsVolume", "WiraSecurityTerminal", "Light",
    )
    counts = {name: sum(1 for actor in actors if actor_matches(actor, name)) for name in names}
    unreal.log("WIRA_READ_ONLY_COUNTS %s" % {"actors": len(actors), **counts})

    for actor in actors:
        if actor_matches(actor, "WiraMissionSetup"):
            fields = (
                "mission_title", "collection_stage", "required_codex", "tutorial",
                "boss_mission", "final_mission", "show_main_menu_at_start", "next_level", "require_terminal",
            )
            unreal.log("WIRA_READ_ONLY_MISSION %s" % {
                field: str(prop(actor, field)) for field in fields
            })
        elif actor_matches(actor, "WiraEvidencePickup"):
            unreal.log("WIRA_PICKUP %s %s %s" % (actor.get_actor_label(), actor.get_effective_collectible_kind(),
                       [str(prop(actor, x)) for x in ("codex_id","start_locked","hide_while_locked")]))
        elif actor_matches(actor, "WiraLevelPortal"):
            unreal.log("WIRA_PORTAL %s" % prop(actor, "next_level"))
        elif actor_matches(actor, "PlayerStart"):
            unreal.log("WIRA_START %s %s" % (actor.get_actor_label(), actor.get_actor_location()))
        elif actor_matches(actor, "WiraPuzzleClue"):
            unreal.log("WIRA_CLUE %s %s" % (prop(actor,"clue_index"),ref_name(prop(actor,"station"))))
        elif actor_matches(actor, "WiraPuzzleGateway"):
            unreal.log("WIRA_READ_ONLY_GATEWAY %s" % {
                "actor": actor.get_actor_label(),
                "station": ref_name(prop(actor, "station")),
                "room": ref_name(prop(actor, "room")),
                "return_point": ref_name(prop(actor, "return_point")),
            })
        elif actor_matches(actor, "WiraPuzzleStation"):
            unreal.log("WIRA_READ_ONLY_STATION %s" % {
                "actor": actor.get_actor_label(),
                "puzzle_kind": str(prop(actor, "puzzle_kind")),
                "reward": ref_name(prop(actor, "reward")),
                "gateway": ref_name(prop(actor, "session_gateway")),
                "guards": [ref_name(guard) for guard in (prop(actor, "guards") or [])],
            })
        elif actor_matches(actor, "WiraPuzzleRoom"):
            unreal.log("WIRA_READ_ONLY_ROOM %s" % {
                "actor": actor.get_actor_label(),
                "station": ref_name(prop(actor, "station")),
                "clues": [ref_name(clue) for clue in (prop(actor, "clues") or [])],
            })

    unreal.log("WIRA_READ_ONLY_MAP_AUDIT_END %s" % map_path)

if failed:
    raise RuntimeError("Failed maps: " + str(failed))
unreal.log("WIRA_READ_ONLY_MAP_AUDIT_COMPLETE (loaded actors only, no saves)")

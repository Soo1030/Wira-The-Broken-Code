"""Read-only check for the runtime campaign. No map is saved or edited."""
import unreal as u
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
world=editor.get_game_world()
if not world:
    u.log("Run during Play to inspect runtime objects.")
else:
    for cls in [u.WiraMissionSetup,u.WiraEnemyCharacter,u.WiraEvidencePickup,u.WiraLevelPortal,u.NavMeshBoundsVolume]:
        u.log("WIRA_RUNTIME %s %d" % (cls.__name__,len(u.GameplayStatics.get_all_actors_of_class(world,cls))))

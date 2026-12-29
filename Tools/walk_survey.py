"""Read-only walkable surface and exit survey using UE complex collision queries."""
import unreal as u
from pathlib import Path
import json
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
samples={}
for path in ('/Game/Maps/TutorialMap','/Game/Maps/Main','/Game/FirstPerson/Lvl2'):
    assert levels.load_level(path)
    world=editor.get_editor_world()
    items=actors.get_all_level_actors()
    for a in items:
        if a.get_actor_label() in ['BP_WiraExitScreen','Cube_004','Floor','PlayerStart']:
            u.log('WALK_ACTOR %s %s %s %s'%(path,a.get_actor_label(),a.get_path_name(),a.get_class().get_path_name()))
    def sample(x,y,z,complex=True):
        hit=u.SystemLibrary.line_trace_single(world,u.Vector(x,y,z),u.Vector(x,y,-300),u.TraceTypeQuery.TRACE_TYPE_QUERY1,complex,[],u.DrawDebugTrace.NONE,True)
        if not hit:return None
        h=hit.to_tuple()
        return [round(h[4].z,1)]
    if path.endswith('TutorialMap'):
        for a in items:
            if not a.get_actor_label().startswith(('L1_0028_', 'L1_0029_', 'L1_0569_', 'L1_0554_','L1_0570_')): continue
            task=u.AssetExportTask()
            task.object=a.get_component_by_class(u.StaticMeshComponent).static_mesh
            task.filename=u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())+a.get_actor_label()[:7]+'.obj'
            task.automated=True
            task.prompt=False
            task.replace_identical=True
            u.log("WALK_OBJ "+str(u.Exporter.run_asset_export_task(task)))
        for y in (245,590,660,720,900,1200):
            samples['Tut'+str(y)]=[[x,sample(x,y,900)] for x in range(0,4100,50)]
    if path.endswith('Main'):
        for x in (0,50,110):
            samples['Main'+str(x)]=[[y,sample(x,y,400,False)] for y in range(-1300,-1950,-20)]
    if path.endswith('Lvl2'):
        for x in range(-1700,201,100):
            samples['Yard'+str(x)]=[[y,sample(x,y,350,False)] for y in range(900,3800,100)]
(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'WalkSurfaces.json').write_text(json.dumps(samples))
u.log('WALK_SURVEY complete')

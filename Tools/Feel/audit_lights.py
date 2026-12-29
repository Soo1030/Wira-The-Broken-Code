"""Read actual level light configuration without saving the world."""
import unreal as u,json
from pathlib import Path
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
report={}
def prop(obj,name):
    try:return str(obj.get_editor_property(name))
    except Exception:return None
for path in ('/Game/Maps/Main','/Game/FirstPerson/Lvl2','/Game/FirstPerson/Lvl_FirstPerson'):
    if not levels.load_level(path):raise RuntimeError('Cannot inspect '+path)
    result=[]
    for a in actors.get_all_level_actors():
        for c in a.get_components_by_class(u.LightComponent):
            result.append(dict(actor=a.get_actor_label(),type=c.get_class().get_name(),loc=str(a.get_actor_location()),
                 **{key:prop(c,key) for key in ('visible','mobility','intensity','cast_shadows','cast_dynamic_shadows','attenuation_radius','max_draw_distance','shadow_resolution_scale','volumetric_scattering_intensity')}))
    report[path]=result
    u.log('FEEL_LIGHTS %s %d'%(path,len(result)))
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
(root/'Feel'/'lights_full.json').write_text(json.dumps(report,indent=2))

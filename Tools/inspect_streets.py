"""Read only level geometry and collision inventory for Wira."""
import unreal as u, json
from pathlib import Path
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
def vec(v):return [round(x,2) for x in (v.x,v.y,v.z)]
for path in ["/Game/Maps/TutorialMap","/Game/Maps/Main","/Game/FirstPerson/Lvl2"]:
    if not levels.load_level(path):raise RuntimeError(path)
    result=[]
    for a in actors.get_all_level_actors():
        c=a.get_component_by_class(u.StaticMeshComponent)
        m=c.static_mesh if c else None
        p,e=a.get_actor_bounds(False)
        r=dict(label=a.get_actor_label(),cls=a.get_class().get_name(),name=a.get_name(),pos=vec(a.get_actor_location()),center=vec(p),ext=vec(e),rot=str(a.get_actor_rotation()),scale=vec(a.get_actor_scale3d()))
        if m:
            r.update(mesh=m.get_path_name(),profile=str(c.get_collision_profile_name()),enabled=str(c.get_collision_enabled()),pawn=str(c.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN)),mats=[x.get_name() if x else "-" for x in c.get_materials()])
            body=m.get_editor_property("body_setup")
            if body:
                r['trace']=str(body.get_editor_property("collision_trace_flag"))
                agg=body.get_editor_property("agg_geom")
                r['simple']=sum(len(agg.get_editor_property(k+"_elems")) for k in ["box","sphere","sphyl","convex"])
        result.append(r)
    (root/(path.split('/')[-1]+"Street.json")).write_text(json.dumps(result))
    u.log('STREET_AUDIT '+path+' '+str(len(result)))

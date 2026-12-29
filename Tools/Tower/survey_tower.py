"""Read the original WP map through UE, never save."""
import sys, json, unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(root/'Wira_Context_Tools'))
from survey import ls,ed,actors,record,prop
out=root/'Saved/TowerQA'
path='/Game/FirstPerson/Lvl_FirstPerson'
ar=u.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
assert ls.load_level(path)
w=ed.get_editor_world()
mode=prop(w.get_world_settings(),'default_game_mode')
data=[]
for a in actors.get_all_level_actors():
    d=record(a)
    sm=a.get_component_by_class(u.StaticMeshComponent)
    if sm and sm.static_mesh:
        d['materials']=[str(m.get_path_name()) if m else None for m in sm.get_materials()]
        d['simple']=u.get_editor_subsystem(u.StaticMeshEditorSubsystem).get_simple_collision_count(sm.static_mesh)
        d['trace']=str(prop(prop(sm.static_mesh,'body_setup'),'collision_trace_flag'))
    data.append(d)
(out/'original.json').write_text(json.dumps(dict(path=path,mode=mode.get_path_name() if mode else None,actors=data)),encoding='utf8')
u.log('TOWER_ORIGINAL '+str(len(data)))
paths=[str(a.package_name) for a in ar.get_assets_by_path('/Game/assets',recursive=True)]
deps=u.AssetRegistryDependencyOptions(include_soft_package_references=True,include_hard_package_references=True)
missing=set()
seen=set()
todo=[path]+paths
while todo:
    p=todo.pop()
    if p in seen:continue
    seen.add(p)
    for d in ar.get_dependencies(p,deps) or []:
        s=str(d)
        if s.startswith('/Game/') and s not in seen:
            if not ar.get_assets_by_package_name(d):missing.add(s)
            else:todo.append(s)
(out/'refs.json').write_text(json.dumps(dict(checked=sorted(seen),missing=sorted(missing))),encoding='utf8')
u.log('TOWER_REFS '+str(len(seen))+' '+str(len(missing)))

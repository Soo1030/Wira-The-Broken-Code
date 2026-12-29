"""Read-only Wira editor inventory. Never call save, build, import or modify."""
import json, math
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out=root/'Saved'/'DetectiveExport'
out.mkdir(parents=True,exist_ok=True)
maps=dict(Tutorial='/Game/Maps/TutorialMap', Level1='/Game/Maps/Main',Level2='/Game/FirstPerson/Lvl2')
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
ls=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
def write(n,data):
    (out/(n+'.json')).write_text(json.dumps(data,ensure_ascii=False), encoding='utf8')
def v(p):return [round(q,2) for q in (p.x,p.y,p.z)]
def prop(a,k):
    try:return a.get_editor_property(k)
    except Exception:return None
def box(p,e):
    return dict(min_cm=v(p-e),max_cm=v(p+e),dimensions_cm=v(e*2))
def record(a):
    r=a.get_actor_rotation()
    c=a.get_class()
    d=dict(name=a.get_name(),label=a.get_actor_label(),actor_class=c.get_name(),class_path=c.get_path_name(),
        location_cm=v(a.get_actor_location()),rotation_pyr_deg=[round(q,3) for q in (r.pitch,r.yaw,r.roll)],scale=v(a.get_actor_scale3d()),
        collision_enabled=a.get_actor_enable_collision(),**box(*a.get_actor_bounds(False)))
    m=a.get_component_by_class(u.StaticMeshComponent)
    asset=m.static_mesh if m else None
    d['asset']=asset.get_path_name() if asset else (c.get_path_name() if c.get_path_name().startswith('/Game/') else None)
    if c.get_name()=='WiraEnemyCharacter':
        skin=a.mesh.get_skeletal_mesh_asset()
        if skin:d['asset']=skin.get_path_name()
    channels={}
    for p in a.get_components_by_class(u.PrimitiveComponent):
        k=p.get_collision_enabled().name+'/'+p.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN).name
        channels[k]=channels.get(k,0)+1
    d['primitive_modes_pawn']=channels
    if c.get_name()=='WiraFieldNode':
        # Read only reflected, explicitly permitted game data. No world object dumps.
        values=prop(a,'file')
        if values is not None:
            d['file']={}
            for key in ('evidence_id','case_id','objective_id','environment_group','suspect_id',
                        'title','short_description','analysis','report','completion','category','device','offline_label','online_label',
                        'inspect','required','requires_verification','puzzle_index','mount_reference','fault','scan_offset','scan_extent','focus_seconds','range_cm','highlight','scan_sound'):
                value=prop(values,key)
                if value is not None:d['file'][key]=value if isinstance(value,(bool,int,float)) else str(value)
        gateway=prop(a,'gateway')
        if gateway:d['gateway']=gateway.get_name()
    if c.get_name().startswith('Wira') or c.get_name() in ('Actor','NavMeshBoundsVolume'):
        d['boxes']=[dict(component=b.get_name(),at=v(b.get_world_location()),extent_cm=v(b.get_scaled_box_extent()),pitch_yaw_roll=[round(t,2) for t in (b.get_world_rotation().pitch,b.get_world_rotation().yaw,b.get_world_rotation().roll)],mode=b.get_collision_enabled().name,pawn=b.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN).name) for b in a.get_components_by_class(u.BoxComponent)]
        for k in ['codex_id','collectible_kind','puzzle_kind','entrance_number','collection_stage','clue_index','enemy_kind','required_codex','display_name','room_title','start_locked','hide_while_locked','detection_range','require_terminal']:
            value=prop(a,k)
            if value is not None:d[k]=str(value)
        for k in ['station','room','return_point','reward','session_gateway','patrol_points']:
            value=prop(a,k)
            if value is not None:d[k]=[j.get_name() for j in value if j] if k=='patrol_points' else value.get_name()
    return d
def run():
    if ed.get_game_world() or u.EditorLoadingAndSavingUtils.get_dirty_map_packages():raise RuntimeError('Use a clean separate editor process')
    ar=u.AssetRegistryHelpers.get_asset_registry()
    ar.search_all_assets(True)
    assets=[]
    for a in ar.get_assets_by_path('/Game',recursive=True):
        path=str(a.package_name)
        if '/__External' in path or '/Developers/' in path:continue
        d=dict(path=path,kind=str(a.asset_class_path.asset_name))
        if 'Blueprint' in d['kind']:
            obj=a.get_asset()
            try:d['parent']=obj.generated_class().get_super_class().get_path_name()
            except Exception:
                try:d['parent']=str(a.get_tag_value('ParentClass'))
                except Exception:pass
        assets.append(d)
    write('assets',assets)
    for n,path in maps.items():
        if not ls.load_level(path): raise RuntimeError(path)
        w=ed.get_editor_world()
        mode=prop(w.get_world_settings(),'default_game_mode')
        data=[record(a) for a in actors.get_all_level_actors()]
        write(n,dict(path=path,mode=mode.get_path_name() if mode else None,actors=data))
        u.log('CTX_EDITOR '+n+' '+str(len(data)))
if __name__=='__main__':run()

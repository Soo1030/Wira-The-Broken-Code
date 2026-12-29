"""Configure copied city maps in place. NEVER generates or switches a World.
Use in Wira_Clean_Project only. Existing world geometry/materials/lights stay intact.
"""
import math
from pathlib import Path
import unreal

TUTORIAL='/Game/Wira/Maps/Map_Level01'
LEVEL_ONE='/Game/Wira/Maps/Main'
TAG='WiraCleanCampaign'


def context():
    project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    if not (project/'WIRA_CLEAN_PROJECT.txt').is_file():
        raise RuntimeError('Use this tool only inside the NEW clean project. Old project unchanged.')
    editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    if editor.get_game_world(): raise RuntimeError('Stop Play/Simulate before setup.')
    if not hasattr(unreal.WiraMissionSetup,'configure_clean_mission'):
        raise RuntimeError('Build the NEW project and restart UE. Old binary detected.')
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem),editor.get_editor_world()


def route_points(start,end,training):
    """Pure authored route template. Does not infer roads or building entrances."""
    sx,sy,sz=start;ex,ey,ez=end
    distance=math.hypot(ex-sx,ey-sy)
    if distance<700: raise ValueError('Place route end at least 7 metres from PlayerStart.')
    dx,dy=(ex-sx)/distance,(ey-sy)/distance
    side=min(180,distance*.05)
    def at(t,offset):return (sx+(ex-sx)*t-dy*offset,sy+(ey-sy)*t+dx*offset,sz+(ez-sz)*t)
    enemies=[at(.48,0)] if training else [at(.25,0),at(.50,0),at(.75,0)]
    codex=[at(.70,side)] if training else [at(.32,side),at(.58,-side),at(.82,side)]
    return math.degrees(math.atan2(dy,dx)),enemies,codex


def configure(training):
    actors,world=context()
    expected=TUTORIAL if training else LEVEL_ONE
    if world.get_path_name().split('.')[0]!=expected:
        raise RuntimeError('Open '+expected+' first. This tool does not change maps.')
    current=list(actors.get_all_level_actors())
    if any(a.actor_has_tag(unreal.Name(TAG)) for a in current):
        raise RuntimeError('This map already has Clean gameplay. Adjust existing actors; no duplicate setup added.')
    selected=actors.get_selected_level_actors()
    starts=[a for a in selected if isinstance(a,unreal.PlayerStart)]
    ends=[a for a in selected if isinstance(a,unreal.TargetPoint)]
    if len(selected)!=2 or len(starts)!=1 or len(ends)!=1:
        raise RuntimeError('Ctrl-select exactly ONE PlayerStart and ONE TargetPoint at the route end/blue portal, then run again.')
    start=starts[0];finish=ends[0]
    if len([a for a in current if isinstance(a,unreal.PlayerStart)])!=1:
        raise RuntimeError('Keep exactly one PlayerStart in this new map before setup.')
    sl=start.get_actor_location();el=finish.get_actor_location()
    # PlayerStart is normally capsule-centre height, TargetPoint is placed on the road.
    yaw,enemy_points,codex_points=route_points((sl.x,sl.y,sl.z-100),(el.x,el.y,el.z),training)
    old_types=(unreal.WiraMissionSetup,unreal.WiraEnemyCharacter,unreal.WiraEvidencePickup,
               unreal.WiraEncounterSpawner,unreal.WiraLevelPortal,unreal.WiraSecurityTerminal,unreal.WiraCharacter)
    old=[a for a in current if isinstance(a,old_types)]
    created=[];unsnapped=[]
    settings=world.get_world_settings()
    previous_mode=settings.get_editor_property('default_game_mode')
    previous_rotation=start.get_actor_rotation()
    def spawn(cls,label,point,facing):
        a=actors.spawn_actor_from_class(cls,unreal.Vector(*point),unreal.Rotator(roll=0,pitch=0,yaw=facing))
        if not a: raise RuntimeError('Could not spawn '+label)
        created.append(a);a.set_actor_label(label)
        a.set_editor_property('tags',list(a.get_editor_property('tags'))+[unreal.Name(TAG)])
        return a
    # Geometry is not changed. Only previous mission actors are replaced, in the NEW project.
    with unreal.ScopedEditorTransaction('Configure Wira Clean city mission'):
        try:
            setup=spawn(unreal.WiraMissionSetup,'WIRA_MissionSetup',(sl.x,sl.y,sl.z),yaw)
            setup.configure_clean_mission(training)
            for i,point in enumerate(enemy_points):
                a=spawn(unreal.WiraEnemyCharacter,'WIRA_TrainingTarget' if training else 'WIRA_Suspect_'+str(i+1),point,yaw+180)
                a.set_editor_property('training_passive',training)
                a.set_editor_property('use_archetype_defaults',False)
                a.set_editor_property('max_health',200.0 if training else [100.0,120.0,140.0][i])
                a.set_editor_property('attack_damage',8.0)
                a.set_editor_property('windup_seconds',1.0)
                a.set_editor_property('detection_range',900.0)
                a.set_editor_property('use_navigation',not training)
                if not setup.snap_placement(a,100):unsnapped.append(a.get_actor_label())
            for i,point in enumerate(codex_points):
                a=spawn(unreal.WiraEvidencePickup,'WIRA_Codex_'+str(i+1),point,yaw)
                a.set_editor_property('codex_id',unreal.Name(('Tutorial_' if training else 'Level1_')+str(i+1)))
                if not setup.snap_placement(a,65):unsnapped.append(a.get_actor_label())
            if training:
                a=spawn(unreal.WiraLevelPortal,'WIRA_PortalTrigger',(el.x,el.y,el.z+140),yaw)
                a.get_editor_property('trigger').set_box_extent(unreal.Vector(100,130,150))
            settings.set_editor_property('default_game_mode',unreal.WiraGameMode.static_class())
            start.set_actor_rotation(unreal.Rotator(roll=0,pitch=0,yaw=yaw),False)
        except Exception:
            for a in reversed(created):actors.destroy_actor(a)
            settings.set_editor_property('default_game_mode',previous_mode)
            start.set_actor_rotation(previous_rotation,False)
            raise
        # Only after new setup exists. Editor transaction provides Undo if you dislike the placement.
        for a in old:
            if not actors.destroy_actor(a):unreal.log_warning('Could not remove old gameplay actor; check Outliner: '+a.get_actor_label())
    actors.set_selected_level_actors(created)
    unreal.log('Wira Clean: SETUP COMPLETE, NOT SAVED. Inspect highlighted actors and save the map.')
    unreal.log('World geometry, lighting and materials preserved. Old gameplay actors replaced: '+str(len(old)))
    if unsnapped:unreal.log_warning('No walkable collision detected below: '+', '.join(unsnapped)+'. Move these onto the road before Play.')
    if not training:unreal.log_warning('Level 1 enemies use NavMesh. Add/size NavMeshBoundsVolume around streets, Build Paths, then press P in viewport to verify green walkable areas.')
    unreal.log('This is a straight route placement template. Reposition suspects/Codex along the actual city paths and check walls/road collisions.')


def validate():
    actors,world=context();items=actors.get_all_level_actors();errors=[]
    name=world.get_path_name().split('.')[0]
    if name not in (TUTORIAL,LEVEL_ONE):errors.append('Not one of the two Clean campaign maps')
    setups=[a for a in items if isinstance(a,unreal.WiraMissionSetup)]
    if len(setups)!=1:errors.append('Need exactly one MissionSetup')
    pickups=[a for a in items if isinstance(a,unreal.WiraEvidencePickup)]
    ids=[str(a.get_editor_property('codex_id')) for a in pickups]
    expected=1 if name==TUTORIAL else 3
    if len(ids)!=expected or len(set(ids))!=expected or any(i in ('None','') for i in ids):errors.append('Codex IDs/count incorrect')
    if len([a for a in items if isinstance(a,unreal.WiraEnemyCharacter)])!=(1 if name==TUTORIAL else 3):errors.append('Enemy count incorrect')
    if len([a for a in items if isinstance(a,unreal.PlayerStart)])!=1:errors.append('Need exactly one PlayerStart')
    if name==TUTORIAL and len([a for a in items if isinstance(a,unreal.WiraLevelPortal)])!=1:errors.append('Tutorial needs one portal trigger')
    if errors:
        for e in errors:unreal.log_error('Wira Clean: '+e)
        raise RuntimeError('Map validation failed. See Output Log.')
    unreal.log('Wira Clean: configuration checks PASS. Still test movement, road/obstacle collision, NavMesh, interactions and portal in Play.')


def set_vr(enabled):
    actors,world=context()
    if world.get_path_name().split('.')[0] not in (TUTORIAL,LEVEL_ONE):raise RuntimeError('Open a Clean city map first')
    world.get_world_settings().set_editor_property('default_game_mode',unreal.WiraVRGameMode.static_class() if enabled else unreal.WiraGameMode.static_class())
    unreal.log('Current map mode changed to '+('VR' if enabled else 'PC')+'. Save. Repeat on the other city map; no Android packaging changes made.')

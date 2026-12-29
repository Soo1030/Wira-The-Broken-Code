"""Rooms06: current saved map only; transactional scene edits with explicit rollback.
Select Entry01, Entry02, Entry03 TargetPoints. No level loads and no map autosave.
"""
import math
from pathlib import Path
import importlib.util
TITLES=(('MARKET RECORD LOCK','WAREHOUSE POWER','SHIPMENT RECORDS'),
        ('COOLANT PRESSURE','MACHINE SIGNALS','CORE CARGO ROUTE'),
        ('FIREWALL NODES','CODEX SIGNAL','CODEX INTEGRITY'))

def _palette():
    spec=importlib.util.spec_from_file_location('wira_rooms_palette',Path(__file__).with_name('palette.py'))
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    return module.create()

def _context():
    import unreal as u
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    if editor.get_game_world():raise RuntimeError('Stop Play / Simulate first.')
    world=editor.get_editor_world()
    if not world or not world.get_path_name().startswith('/Game/'):
        raise RuntimeError('Open and SAVE the desired Level 1, 2 or 3 map first.')
    for name in ('WiraPuzzleRoom','WiraPuzzleGateway','WiraPuzzleStation','WiraMissionSetup','WiraEvidencePickup'):
        if not hasattr(u,name):raise RuntimeError('Install Rooms06, close UE, build WiraEditor, then reopen UE. Missing '+name)
    sub=u.get_editor_subsystem(u.EditorActorSubsystem)
    return u,sub,list(sub.get_all_level_actors())

def _kinds(u,stage):
    return ((u.WiraPuzzleKind.CODE_LOCK,u.WiraPuzzleKind.CIRCUIT,u.WiraPuzzleKind.RECORDS),
            (u.WiraPuzzleKind.PRESSURE,u.WiraPuzzleKind.TIMING,u.WiraPuzzleKind.CRANE),
            (u.WiraPuzzleKind.FIREWALL,u.WiraPuzzleKind.MEMORY,u.WiraPuzzleKind.INTEGRITY))[stage-1]

def _offset(u,actor,x,y,z=0):
    p=actor.get_actor_location();angle=math.radians(actor.get_actor_rotation().yaw)
    return u.Vector(p.x+x*math.cos(angle)-y*math.sin(angle),p.y+x*math.sin(angle)+y*math.cos(angle),p.z+z)

def build(stage):
    if stage not in (1,2,3):raise ValueError('Rooms06 supports campaign stages 1, 2 and 3 only')
    u,sub,actors=_context()
    if any(isinstance(a,(u.WiraPuzzleGateway,u.WiraPuzzleRoom)) for a in actors):
        raise RuntimeError('Rooms06 actors already exist. Run 04_Audit_Rooms.py; edit existing actors instead of generating duplicates.')
    markers=sorted(sub.get_selected_level_actors(),key=lambda a:a.get_actor_label())
    if len(markers)!=3 or not all(isinstance(a,u.TargetPoint) for a in markers):
        raise RuntimeError('Select exactly THREE TargetPoints named Entry01, Entry02, Entry03 in the Outliner.')
    if [a.get_actor_label() for a in markers]!=['Entry01','Entry02','Entry03']:
        raise RuntimeError('Rename selected TargetPoints exactly Entry01, Entry02, Entry03. Their order maps to puzzles 1, 2, 3.')
    for i,a in enumerate(markers):
        p=a.get_actor_location()
        for b in markers[:i]:
            q=b.get_actor_location()
            if (p.x-q.x)**2+(p.y-q.y)**2<700**2:
                raise RuntimeError('Entry markers must be at least 7 metres apart so trigger / return zones do not overlap.')
    setups=[a for a in actors if isinstance(a,u.WiraMissionSetup)]
    pickups=sorted((a for a in actors if isinstance(a,u.WiraEvidencePickup)),key=lambda a:a.get_actor_label())
    stations=[a for a in actors if isinstance(a,u.WiraPuzzleStation)]
    clues=[a for a in actors if isinstance(a,u.WiraPuzzleClue)]
    kinds=_kinds(u,stage)
    if len(setups)>1:raise RuntimeError('Only ONE WiraMissionSetup is allowed. Load all mission regions and remove duplicates first.')
    if setups and setups[0].get_editor_property('collection_stage') not in (-1,stage):
        raise RuntimeError('MissionSetup has a different CollectionStage. Check the selected map / level script.')
    if len(pickups) not in (0,3):raise RuntimeError('Need zero or exactly THREE existing pickups. Load all mission regions first.')
    if len({str(p.get_codex_id()) for p in pickups})!=len(pickups):raise RuntimeError('Existing pickup IDs must be unique.')
    if stations:
        if len(stations)!=3 or set(a.get_editor_property('puzzle_kind') for a in stations)!=set(kinds):
            raise RuntimeError('Existing puzzle panels must be the complete set of three for this level. Finish / remove partial old setup first.')
        stations=sorted(stations,key=lambda a:kinds.index(a.get_editor_property('puzzle_kind')))
        linked=[a.get_editor_property('reward') for a in stations]
        if len(pickups)!=3 or any(p not in pickups for p in linked) or len(set(p.get_path_name() for p in linked))!=3:
            raise RuntimeError('Existing stations need three distinct valid Reward links.')
        pickups=linked
    if clues:
        if stage!=1 or not stations or len(clues)!=3 or sorted(c.get_editor_property('clue_index') for c in clues)!=[0,1,2] or any(c.get_editor_property('station')!=stations[0] for c in clues):
            raise RuntimeError('Existing clues must be indices 0/1/2 linked to the CodeLock station.')
        clues=sorted(clues,key=lambda a:a.get_editor_property('clue_index'))
    expected=(u.WiraCollectibleKind.DATA_FRAGMENT,u.WiraCollectibleKind.DATA_CORE,u.WiraCollectibleKind.CODEX_SPHERE)[stage-1]
    if setups and setups[0].get_editor_property('collection_stage')==stage and any(p.get_effective_collectible_kind()!=expected for p in pickups):
        raise RuntimeError('Existing pickup types do not match this level. Use the appropriate Collections02 preset first.')
    # All preflight above is read-only. Palette is the only generated content asset.
    material=_palette()
    made=[];snapshots={};gateways=[];rooms=[]
    def remember(actor,props=()):
        if actor in made:return
        key=actor.get_path_name()
        if key not in snapshots:
            snapshots[key]=(actor,actor.get_actor_transform(),actor.get_actor_label(),actor.get_folder_path(),{})
            actor.modify()
        saved=snapshots[key][4]
        for prop in props:
            if prop not in saved:saved[prop]=actor.get_editor_property(prop)
    def setp(actor,key,value):
        remember(actor,(key,));actor.set_editor_property(key,value)
    def spawn(cls,loc,rot,label,folder):
        actor=sub.spawn_actor_from_class(cls,loc,rot)
        if not actor:raise RuntimeError('Could not spawn '+label)
        made.append(actor);actor.set_actor_label(label);actor.set_folder_path(folder);return actor
    def place(actor,loc,rot):
        remember(actor)
        if actor.set_actor_location_and_rotation(loc,rot,False,True) is None:raise RuntimeError('Could not position '+actor.get_actor_label())
    def persistent(actor,bridge):
        if not bridge.is_partitioned_world():return
        remember(actor,('is_spatially_loaded',));actor.modify();bridge.set_persistent_actor(actor,True)
    try:
        with u.ScopedEditorTransaction('Wira Rooms06 - three entrances and chambers'):
            setup=setups[0] if setups else spawn(u.WiraMissionSetup,markers[0].get_actor_location(),u.Rotator(),'WiraMissionSetup','Wira/Mission')
            for key,value in (('collection_stage',stage),('required_codex',3),('tutorial',False),('boss_mission',False),('require_terminal',True)):
                setp(setup,key,value)
            if not setups:
                setp(setup,'mission_title',u.Text('Level %d - Wira'%stage))
            points=[a.get_actor_location() for a in markers]
            center_x=sum(p.x for p in points)/3;center_y=sum(p.y for p in points)/3
            z=max(p.z for p in points)+15000
            for i,marker in enumerate(markers):
                label='L%d_%02d'%(stage,i+1)
                room=spawn(u.WiraPuzzleRoom,u.Vector(center_x+i*2200,center_y,z),u.Rotator(),label+'_Room','Wira/Rooms06/Chambers')
                rooms.append(room)
                for attempt in range(5):
                    if room.is_build_area_clear():break
                    place(room,u.Vector(center_x+i*2200,center_y,z+(attempt+1)*20000),u.Rotator())
                else:raise RuntimeError('Could not find empty space for chamber. No scene edits kept.')
                setp(room,'palette_material',material);setp(room,'collection_stage',stage);setp(room,'room_title',u.Text(TITLES[stage-1][i]))
                gate=spawn(u.WiraPuzzleGateway,marker.get_actor_location(),u.Rotator(pitch=0,yaw=marker.get_actor_rotation().yaw,roll=0),label+'_Entrance','Wira/Rooms06/Entrances')
                place(gate,marker.get_actor_location(),u.Rotator(pitch=0,yaw=marker.get_actor_rotation().yaw,roll=0))
                gateways.append(gate)
                if not setup.snap_placement(gate,0):raise RuntimeError(label+': no walkable collision below entrance marker. Put marker just above a road with collision.')
                setp(gate,'palette_material',material);setp(gate,'collection_stage',stage);setp(gate,'entrance_number',i+1);setp(gate,'room',room)
                ret=spawn(u.TargetPoint,_offset(u,gate,-330,0),gate.get_actor_rotation(),label+'_Return','Wira/Rooms06/Entrances')
                if not setup.snap_placement(ret,0):raise RuntimeError(label+': return point behind pad has no ground. Move/rotate marker and retry.')
                setp(gate,'return_point',ret)
                reward=pickups[i] if pickups else spawn(u.WiraEvidencePickup,_offset(u,gate,0,240,40),gate.get_actor_rotation(),label+'_Reward','Wira/Rooms06/Rewards')
                place(reward,_offset(u,gate,0,240,40),gate.get_actor_rotation())
                if not setup.snap_placement(reward,45):raise RuntimeError(label+': reward beside pad has no ground. Leave enough clear pavement beside the marker.')
                if not pickups:setp(reward,'codex_id',u.Name('L%d_%s_%02d'%(stage,('Fragment','Core','Sphere')[stage-1],i+1)))
                setp(reward,'fallback_material',material);setp(reward,'collectible_kind',expected);setp(reward,'start_locked',True);setp(reward,'hide_while_locked',True)
                reward.refresh_collection_visual()
                station=stations[i] if stations else spawn(u.WiraPuzzleStation,_offset(u,room,350,0,145),u.Rotator(pitch=0,yaw=180,roll=0),label+'_Console','Wira/Rooms06/Consoles')
                place(station,_offset(u,room,350,0,145),u.Rotator(pitch=0,yaw=180,roll=0))
                station.set_actor_scale3d(u.Vector(1,1,1))
                setp(station,'puzzle_kind',kinds[i]);setp(station,'reward',reward);setp(station,'palette_material',material);setp(station,'session_gateway',gate)
                setp(gate,'station',station);setp(room,'station',station)
                room_clues=[]
                if stage==1 and i==0:
                    for j,(x,y,yaw) in enumerate(((350,-350,180),(0,-550,90),(-350,0,0))):
                        c=clues[j] if clues else spawn(u.WiraPuzzleClue,_offset(u,room,x,y,145),u.Rotator(pitch=0,yaw=yaw,roll=0),label+'_Clue%d'%(j+1),'Wira/Rooms06/Clues')
                        place(c,_offset(u,room,x,y,145),u.Rotator(pitch=0,yaw=yaw,roll=0))
                        c.set_actor_scale3d(u.Vector(1,1,1))
                        setp(c,'station',station);setp(c,'clue_index',j);setp(c,'palette_material',material)
                        c.refresh_room_style();persistent(c,room);room_clues.append(c)
                setp(room,'clues',room_clues)
                for actor in (room,gate,ret,reward,station,setup):persistent(actor,room)
                room.refresh_appearance();station.refresh_room_style();gate.refresh_appearance()
            # Required mission state must not unload while the player visits a remote chamber.
            for actor in actors:
                if isinstance(actor,(u.WiraEnemyCharacter,u.WiraEncounterSpawner,u.WiraSecurityTerminal,u.WiraLevelPortal)):
                    persistent(actor,rooms[0])
    except Exception:
        failures=[]
        for actor,transform,label,folder,props in reversed(list(snapshots.values())):
            try:
                for key,value in props.items():actor.set_editor_property(key,value)
                actor.set_actor_transform(transform,False,True);actor.set_actor_label(label);actor.set_folder_path(folder)
                if hasattr(actor,'refresh_room_style'):actor.refresh_room_style()
                if hasattr(actor,'refresh_collection_visual'):actor.refresh_collection_visual()
            except Exception as err:failures.append(str(err))
        for actor in reversed(made):
            try:sub.destroy_actor(actor)
            except Exception as err:failures.append(str(err))
        sub.set_selected_level_actors(markers)
        if failures:u.log_error('Rollback could not finish: '+repr(failures)+'. Reopen the map WITHOUT saving; use your pre-run backup.')
        raise
    sub.set_selected_level_actors(gateways)
    u.log('Rooms06 built: three entrances, three chambers, three rewards. Main city meshes were not moved. Save All after checking.')
    u.log_warning('Assign local guards to each linked Station.Guards before testing. Return points must have capsule clearance. World Partition: all mission regions must be loaded when running tools.')
    u.log_warning('Set MissionSetup.NextLevel, add/use WiraExitTerminal, and run 04_Audit_Rooms.py. This tool does not configure those destinations.')
    return gateways


def audit():
    u,sub,actors=_context();errors=[];warnings=[]
    setups=[a for a in actors if isinstance(a,u.WiraMissionSetup)]
    gates=[a for a in actors if isinstance(a,u.WiraPuzzleGateway)]
    rooms=[a for a in actors if isinstance(a,u.WiraPuzzleRoom)]
    stations=[a for a in actors if isinstance(a,u.WiraPuzzleStation)]
    pickups=[a for a in actors if isinstance(a,u.WiraEvidencePickup)]
    stage=setups[0].get_editor_property('collection_stage') if len(setups)==1 else -1
    if stage not in (1,2,3):errors.append('Need exactly one MissionSetup, CollectionStage 1/2/3')
    for name,items in (('gateways',gates),('rooms',rooms),('stations',stations),('pickups',pickups)):
        if len(items)!=3:errors.append('Need exactly 3 '+name)
    if len({str(a.get_codex_id()) for a in pickups})!=len(pickups):errors.append('Duplicate pickup IDs')
    used=[];linked_rooms=[];rewards=[]
    for gate in gates:
        name=gate.get_actor_label();s=gate.get_editor_property('station');r=gate.get_editor_property('room');ret=gate.get_editor_property('return_point')
        if s not in stations or r not in rooms or ret not in actors:errors.append(name+': missing room/station/return link');continue
        used.append(s);linked_rooms.append(r)
        if s.get_editor_property('session_gateway')!=gate or r.get_editor_property('station')!=s:errors.append(name+': broken reverse link')
        for a in (gate,r,s):
            if not a.get_editor_property('palette_material'):errors.append(a.get_actor_label()+': missing palette material')
        if stage in (1,2,3) and s.get_editor_property('puzzle_kind') not in _kinds(u,stage):errors.append(name+': wrong puzzle for this stage')
        reward=s.get_editor_property('reward');rewards.append(reward)
        if reward not in pickups:errors.append(name+': missing reward')
        elif not reward.get_editor_property('start_locked') or not reward.get_editor_property('hide_while_locked'):errors.append(name+': reward must start locked and hidden')
        elif stage in (1,2,3) and reward.get_effective_collectible_kind()!=setups[0].get_required_collectible_kind():errors.append(name+': wrong collectible type')
        guards=list(s.get_editor_property('guards'))
        if not guards:warnings.append(name+': Guards empty - entrance is accessible immediately. Assign local enemies to require arrests.')
        if any(g not in actors for g in guards):errors.append(name+': missing/unloaded guard reference')
        p=gate.get_actor_location();q=ret.get_actor_location()
        if (p.x-q.x)**2+(p.y-q.y)**2<260**2:errors.append(name+': return point too close to trigger')
        if r.is_partitioned_world():
            for a in (gate,r,s,ret,reward):
                if a and a.get_editor_property('is_spatially_loaded'):errors.append(a.get_actor_label()+': Spatially Loaded must be OFF')
    for name,items in (('station',used),('room',linked_rooms),('reward',[a for a in rewards if a])):
        if len(set(a.get_path_name() for a in items))!=len(items):errors.append('Two gateways share a '+name)
    if stage in (1,2,3) and set(a.get_editor_property('puzzle_kind') for a in stations)!=set(_kinds(u,stage)):errors.append('Missing/duplicate puzzle kinds')
    if stage==1:
        clues=[a for a in actors if isinstance(a,u.WiraPuzzleClue)]
        code=[s for s in stations if s.get_editor_property('puzzle_kind')==u.WiraPuzzleKind.CODE_LOCK]
        if len(code)!=1 or len(clues)!=3 or sorted(c.get_editor_property('clue_index') for c in clues)!=[0,1,2] or any(c.get_editor_property('station')!=code[0] for c in clues):errors.append('CodeLock needs exactly 3 linked clues with indices 0/1/2')
    if len(setups)==1:
        if not setups[0].get_editor_property('next_level') and not setups[0].get_editor_property('final_mission'):warnings.append('MissionSetup.NextLevel is empty: choose the next actual map.')
        if setups[0].get_editor_property('require_terminal') and not any(isinstance(a,u.WiraExitTerminal) for a in actors):warnings.append('Place one WiraExitTerminal at the exit console for E upload + travel.')
    for msg in errors:u.log_error(msg)
    for msg in warnings:u.log_warning(msg)
    u.log('Rooms06 audit: %d errors, %d warnings. Loaded actors only; no changes.'%(len(errors),len(warnings)))
    return errors,warnings

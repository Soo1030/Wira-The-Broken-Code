"""Current-map only. No map loading, auto-saving, geometry replacement, or global World references."""

def place(kind):
    import unreal
    import math
    editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    if editor.get_game_world(): raise RuntimeError('Stop Play/Simulate first.')
    world=editor.get_editor_world()
    if not world or not world.get_path_name().startswith('/Game/'):
        raise RuntimeError('Open and save the Level 1 map first.')
    if not hasattr(unreal,'WiraPuzzleStation'):
        raise RuntimeError('Install Puzzles 03, close UE, build WiraEditor and reopen UE first.')
    subsystem=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors=list(subsystem.get_all_level_actors())
    setups=[a for a in actors if isinstance(a,unreal.WiraMissionSetup)]
    if len(setups)!=1 or setups[0].get_editor_property('collection_stage')!=1:
        raise RuntimeError('Requires exactly one MissionSetup with Collection Stage 1. Run Collections02/02_Level1_Fragments.py first.')
    selected=list(subsystem.get_selected_level_actors())
    rewards=[a for a in selected if isinstance(a,unreal.WiraEvidencePickup)]
    markers=[a for a in selected if isinstance(a,unreal.TargetPoint)]
    if len(selected)!=2 or len(rewards)!=1 or len(markers)!=1:
        raise RuntimeError('Select exactly ONE WiraEvidencePickup and ONE TargetPoint (panel center) with Ctrl in Outliner.')
    reward,marker=rewards[0],markers[0]
    pickups=[a for a in actors if isinstance(a,unreal.WiraEvidencePickup)]
    if len(pickups)!=3 or len({str(a.get_codex_id()) for a in pickups})!=3:
        raise RuntimeError('Load all mission regions. Level 1 needs exactly 3 pickups with distinct IDs.')
    if reward.get_effective_collectible_kind()!=setups[0].get_required_collectible_kind():
        raise RuntimeError('Selected pickup is not the Level 1 fragment type.')
    stations=[a for a in actors if isinstance(a,unreal.WiraPuzzleStation)]
    kinds=(unreal.WiraPuzzleKind.CODE_LOCK,unreal.WiraPuzzleKind.CIRCUIT,unreal.WiraPuzzleKind.RECORDS)
    if not 0<=kind<=2: raise ValueError('Invalid kind')
    for station in stations:
        if station.get_editor_property('reward')==reward or station.get_editor_property('puzzle_kind')==kinds[kind]:
            raise RuntimeError('This reward or puzzle kind already has a station. Edit the existing station; no duplicates added.')
    old_lock=reward.get_editor_property('start_locked')
    old_hide=reward.get_editor_property('hide_while_locked')
    made=[]
    with unreal.ScopedEditorTransaction('Place Wira Level 1 puzzle'):
        try:
            # Copy transform values only; never change the marker or existing scene actors.
            location,rotation=marker.get_actor_location(),marker.get_actor_rotation()
            station=subsystem.spawn_actor_from_class(unreal.WiraPuzzleStation,location,rotation)
            if not station: raise RuntimeError('Panel spawn failed')
            made.append(station)
            station.set_actor_label(('L1_Puzzle_01_Code','L1_Puzzle_02_Circuit','L1_Puzzle_03_Records')[kind])
            station.set_editor_property('puzzle_kind',kinds[kind])
            station.set_editor_property('reward',reward)
            # Clues initially placed near the board for smoke testing. User relocates them to three clue sites.
            if kind==0:
                for index in range(3):
                    offset=190+index*160
                    angle=math.radians(rotation.yaw)
                    clue=subsystem.spawn_actor_from_class(unreal.WiraPuzzleClue,
                        unreal.Vector(location.x-math.sin(angle)*offset,location.y+math.cos(angle)*offset,location.z),rotation)
                    if not clue: raise RuntimeError('Clue spawn failed')
                    made.append(clue)
                    clue.set_actor_label('L1_Clue_%02d_%s' % (index+1,('Delivery','Roster','Receipt')[index]))
                    clue.set_editor_property('station',station)
                    clue.set_editor_property('clue_index',index)
            reward.modify()
            reward.set_editor_property('start_locked',True)
            reward.set_editor_property('hide_while_locked',True)
        except Exception:
            reward.set_editor_property('start_locked',old_lock)
            reward.set_editor_property('hide_while_locked',old_hide)
            for actor in reversed(made): subsystem.destroy_actor(actor)
            raise
    subsystem.set_selected_level_actors([station])
    unreal.log('Puzzle placed. Save All after inspection. Panel front is local +X (red axis). Marker is panel center about 120 cm above the floor.')
    unreal.log('Move the three clues to reachable places; assign this area guards to Station.Guards. No enemies were spawned.')
    unreal.log_warning('Load all mission regions for setup/audit. On World Partition, keep mission setup, rewards, panels, clues and required guards loaded for the whole mission.')


def audit():
    import unreal
    editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    if editor.get_game_world(): raise RuntimeError('Stop Play/Simulate first.')
    actors=list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())
    stations=[a for a in actors if isinstance(a,unreal.WiraPuzzleStation)]
    clues=[a for a in actors if isinstance(a,unreal.WiraPuzzleClue)]
    pickups=[a for a in actors if isinstance(a,unreal.WiraEvidencePickup)]
    setups=[a for a in actors if isinstance(a,unreal.WiraMissionSetup)]
    errors=[];warnings=[]
    if len(setups)!=1 or setups[0].get_editor_property('collection_stage')!=1: errors.append('Need one Level 1 MissionSetup')
    if len(pickups)!=3 or len({str(a.get_codex_id()) for a in pickups})!=3: errors.append('Need 3 loaded pickups with unique IDs')
    if len(stations)!=3: errors.append('Need 3 stations')
    if len({str(a.get_editor_property('puzzle_kind')) for a in stations})!=3: errors.append('Need one CodeLock, one Circuit, one Records')
    rewards=[]
    for station in stations:
        name=station.get_actor_label(); reward=station.get_editor_property('reward')
        if not reward or reward not in pickups: errors.append(name+': missing/foreign Reward'); continue
        rewards.append(reward)
        if not reward.get_editor_property('start_locked'): errors.append(name+': Reward.StartLocked must be on')
        if len(setups)==1 and reward.get_effective_collectible_kind()!=setups[0].get_required_collectible_kind(): errors.append(name+': wrong reward type')
        if station.get_editor_property('puzzle_kind')==unreal.WiraPuzzleKind.CODE_LOCK:
            indices=sorted(c.get_editor_property('clue_index') for c in clues if c.get_editor_property('station')==station)
            if indices!=[0,1,2]: errors.append(name+': need exactly 3 linked clues with indices 0,1,2')
        guards=list(station.get_editor_property('guards'))
        if not guards: warnings.append(name+': Guards empty; can investigate during combat')
        if any(not g for g in guards): errors.append(name+': empty guard entry')
    if len({a.get_path_name() for a in rewards})!=len(rewards): errors.append('Two stations share a reward')
    if len(setups)==1:
        if not setups[0].get_editor_property('require_terminal'): warnings.append('Enable MissionSetup.RequireTerminal for terminal exit flow')
        if not setups[0].get_editor_property('next_level'): warnings.append('NextLevel empty; Level 2 travel needs a destination')
    for error in errors: unreal.log_error(error)
    for warning in warnings: unreal.log_warning(warning)
    unreal.log('Puzzles03 audit: %d errors, %d warnings. Loaded actors only; no changes made.' % (len(errors),len(warnings)))
    return errors,warnings

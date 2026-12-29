"""Explicit current-map collection configuration. No loading/switching maps or spawning actors."""
PRESETS={0:(1,'Data Fragment','TUT'),1:(3,'Data Fragment','L01'),2:(3,'Data Core','L02'),3:(3,'Codex Sphere','L03'),4:(0,'Codex','BOSS')}


def apply(stage):
    import unreal
    if stage not in PRESETS: raise ValueError('Unknown collection stage')
    editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    if editor.get_game_world(): raise RuntimeError('Stop Play/Simulate first.')
    world=editor.get_editor_world()
    if not world or not world.get_path_name().startswith('/Game/'):
        raise RuntimeError('Open and SAVE the intended map under Content first.')
    if not hasattr(unreal.WiraMissionSetup,'configure_collection_stage'):
        raise RuntimeError('Build Collections 02 and restart UE before running this script.')
    actors=list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())
    setups=[a for a in actors if isinstance(a,unreal.WiraMissionSetup)]
    if len(setups)!=1: raise RuntimeError('Place exactly ONE WiraMissionSetup in this map first. Nothing changed.')
    pickups=sorted([a for a in actors if isinstance(a,unreal.WiraEvidencePickup)],key=lambda a:a.get_path_name())
    count,name,prefix=PRESETS[stage]
    if len(pickups)!=count:
        raise RuntimeError('This preset needs exactly %d loaded WiraEvidencePickup actors; found %d. Nothing changed. Load all mission regions first.' % (count,len(pickups)))
    setup=setups[0]
    setup_keys=('collection_stage','required_codex','tutorial','boss_mission')
    pickup_keys=('codex_id','collectible_kind','display_name')
    original_setup={k:setup.get_editor_property(k) for k in setup_keys}
    original_pickups=[{k:a.get_editor_property(k) for k in pickup_keys} for a in pickups]
    with unreal.ScopedEditorTransaction('Set Wira collection stage %d' % stage):
        try:
            setup.modify()
            if not setup.configure_collection_stage(stage): raise RuntimeError('Native stage setup failed')
            kind=setup.get_required_collectible_kind()
            for index,pickup in enumerate(pickups,1):
                pickup.modify()
                pickup.set_editor_property('codex_id',unreal.Name('%s_%02d' % (prefix,index)))
                pickup.set_editor_property('collectible_kind',kind)
                pickup.set_editor_property('display_name',unreal.Text(name))
        except Exception:
            for k,v in original_setup.items():setup.set_editor_property(k,v)
            for pickup,props in zip(pickups,original_pickups):
                for k,v in props.items():pickup.set_editor_property(k,v)
            raise
    unreal.log('Wira: %s -> %d x %s. Inspect and Save All; not automatically saved.' % (world.get_path_name(),count,name))
    unreal.log('Positions, lights, geometry, custom meshes, GameMode and Next Level were preserved.')
    unreal.log('Optional: assign MissionSetup.CollectionMesh for the shared stage visual (applied at Play); explicit PickupMesh has priority.')
    unreal.log_warning('Only loaded actors were configured. Load all task regions before setup/audit on a partitioned map.')

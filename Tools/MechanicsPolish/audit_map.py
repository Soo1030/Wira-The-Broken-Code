"""Read-only audit of currently LOADED actors. No world/asset loading or mutation."""
from collections import Counter


def assess(data):
    errors, warnings = [], []
    if not data['map'].startswith('/Game/'):
        errors.append('Save the level under Content before configuring its mission.')
    if data['setups'] != 1:
        errors.append('Exactly ONE WiraMissionSetup is required; found %d.' % data['setups'])
    if data['starts'] != 1:
        errors.append('Keep exactly ONE PlayerStart for a predictable spawn; found %d.' % data['starts'])
    if not data['wira_mode']:
        warnings.append('Confirm World Settings > GameMode Override is WiraGameMode or WiraVRGameMode (or a child).')
    stage=data.get('collection_stage',-1)
    if stage>=0:
        expected=1 if stage==0 else 0 if stage==4 else 3
        if data.get('matching_pickups',0)!=expected:
            errors.append('Collection stage %d needs exactly %d matching pickups; found %d.' % (stage,expected,data.get('matching_pickups',0)))
        if len(data['pickup_ids'])!=expected:
            errors.append('Collection stage has extra or missing pickups; run the correct Collections02 preset after fixing the count.')
    ids = data['pickup_ids']
    for key, count in Counter(ids).items():
        if key in ('', 'None'):
            warnings.append('Assign explicit, unique Codex IDs to all pickups (example L02_01).')
        elif count > 1:
            errors.append('Duplicate Codex ID: %s (%d pickups).' % (key, count))
    if data['setups'] == 1:
        required = 0 if data['boss'] else data['required']
        if len(ids) < required:
            errors.append('Need %d pickups; found %d.' % (required, len(ids)))
        if len(ids) > required and not data['boss']:
            warnings.append('Runtime requires ALL placed pickups, even beyond Required Codex.')
        if data['boss'] and ids:
            warnings.append('Boss missions do not allow Codex collection; remove unintended pickups.')
        if not data['boss'] and required == 0 and data['enemies'] == 0 and not data['spawners']:
            errors.append('Empty mission cannot complete. Add objectives.')
        if data['tutorial'] and (data['enemies'] == 0 or not ids):
            errors.append('Tutorial requires a suspect to arrest and a pickup to finish its nine actions.')
    if data['enemies'] == 0:
        warnings.append('No placed suspects. If using encounters, verify their spawn configuration in Play.')
    if data['nav_enemies'] and not data['nav_volumes']:
        warnings.append('Navigation enemies need a NavMeshBoundsVolume and a generated walkable NavMesh.')
    if not data['portals']:
        warnings.append('No WiraLevelPortal. Continue can still work if MissionSetup.NextLevel is configured.')
    if data['placed_players']:
        warnings.append('Placed Wira character(s) found. Check Auto Possess to avoid a second player at PlayerStart.')
    return errors, warnings


def run():
    import unreal
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    if editor.get_game_world():
        raise RuntimeError('Stop Play / Simulate before running the map audit.')
    world = editor.get_editor_world()
    if not world:
        raise RuntimeError('Open a map first.')
    actors = list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())
    def of_type(cls): return [a for a in actors if isinstance(a, cls)]
    setups = of_type(unreal.WiraMissionSetup)
    pickups = of_type(unreal.WiraEvidencePickup)
    enemies = of_type(unreal.WiraEnemyCharacter)
    setup = setups[0] if len(setups) == 1 else None
    mode = world.get_world_settings().get_editor_property('default_game_mode')
    # A child Blueprint may not contain Wira in its name, hence this is only advisory.
    mode_name = mode.get_name() if mode else ''
    data = dict(map=world.get_path_name().split('.')[0], setups=len(setups),
        starts=len(of_type(unreal.PlayerStart)), wira_mode='Wira' in mode_name,
        pickup_ids=[str(a.get_editor_property('codex_id')) for a in pickups],
        required=int(setup.get_editor_property('required_codex')) if setup else 0,
        boss=bool(setup.get_editor_property('boss_mission')) if setup else False,
        tutorial=bool(setup.get_editor_property('tutorial')) if setup else False,
        enemies=len(enemies), spawners=len(of_type(unreal.WiraEncounterSpawner)),
        nav_enemies=sum(bool(a.get_editor_property('use_navigation')) and not bool(a.get_editor_property('training_passive')) for a in enemies),
        nav_volumes=len(of_type(unreal.NavMeshBoundsVolume)),
        portals=len(of_type(unreal.WiraLevelPortal)), placed_players=len(of_type(unreal.WiraCharacter)))
    if setup and hasattr(setup,'get_required_collectible_kind'):
        data['collection_stage']=int(setup.get_editor_property('collection_stage'))
        required_kind=setup.get_required_collectible_kind()
        data['matching_pickups']=sum(a.get_effective_collectible_kind()==required_kind for a in pickups) if data['collection_stage']!=4 else 0
    errors, warnings = assess(data)
    unreal.log('Wira mechanics audit: '+data['map'])
    for message in errors: unreal.log_error(message)
    for message in warnings: unreal.log_warning(message)
    for pickup in pickups:
        unreal.log('Pickup: %s | ID=%s' % (pickup.get_actor_label(),pickup.get_editor_property('codex_id')))
    unreal.log('Result: %d configuration error(s), %d warning(s). Nothing was changed or saved.' % (len(errors),len(warnings)))
    unreal.log('Only loaded actors were checked. Also test road collision, blocked attacks, enemy navigation, collection, arrest, death/retry and level travel in Play.')
    return errors, warnings

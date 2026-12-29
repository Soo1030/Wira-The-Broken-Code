"""Disposable PIE world: configure a file via editor APIs with no package saves."""
import unreal as u,time,traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
ls=u.get_editor_subsystem(u.LevelEditorSubsystem)
sub=u.get_editor_subsystem(u.EditorActorSubsystem)
G=u.GameplayStatics
V=u.Vector
def run():
    assert not ed.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
    assert ls.load_level('/Game/Maps/Main')
    yield .5
    # The QA panel faces Main's existing spawn. No production actor is touched.
    p=sub.spawn_actor_from_class(u.WiraFieldNode,V(40,2000,173),u.Rotator(yaw=90))
    data=p.get_editor_property('file')
    for k,v in dict(evidence_id="QA.Optional",case_id="QA",objective_id="Trace",title="QA file",
                    short_description="Routing test",analysis="Trace matched",report="Optional file only",
                    focus_seconds=.65,inspect=False,required=False).items():
        data.set_editor_property(k,v)
    p.set_editor_property('file',data)
    gate=next(a for a in sub.get_all_level_actors() if isinstance(a,u.WiraPuzzleGateway))
    p.set_editor_property('gateway',gate)
    ls.editor_request_begin_play()
    for _ in range(120):
        yield .25
        if ed.get_game_world() and G.get_player_pawn(ed.get_game_world(),0):break
    yield 1.4
    w=ed.get_game_world()
    m=G.get_game_mode(w)
    pc=G.get_player_controller(w,0)
    pawn=G.get_player_pawn(w,0)
    scanner=pawn.get_component_by_class(u.WiraDetectiveComponent)
    test,=[a for a in G.get_all_actors_of_class(w,u.WiraFieldNode) if str(a.get_editor_property('file').get_editor_property('evidence_id'))=='QA.Optional']
    assert test.get_editor_property('gateway') and pc.get_menu_screen()==0
    eye=pc.player_camera_manager.get_camera_location()
    pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(eye,test.get_actor_location()))
    scanner.set_editor_property('filter_strength',0.0)
    scanner.toggle()
    yield .4
    assert scanner.focus_actor()==test and 0<scanner.analysis_progress()<1
    pc.toggle_pause_menu()
    frac=scanner.analysis_progress()
    yield .8
    assert scanner.analysis_progress()==frac
    pc.resume_or_start()
    yield .75
    assert scanner.analysis_progress()==0 and scanner.focus_actor()==test
    assert m.get_arrested_count()==0 and m.get_evidence_collected()==0
    scanner.toggle()
    yield .5
    assert not scanner.is_enabled()
    u.log('LENS_CONFIG_PASS optional file, gateway, no filter, pause and counters')
    ls.editor_request_end_play()
    yield .6
def tick(dt):
    global until
    if seq.gi_running or time.monotonic()<until:return
    try:
        until=time.monotonic()+next(seq)
        return
    except StopIteration:pass
    except Exception:u.log_error('LENS_CONFIG_FAILED '+traceback.format_exc())
    if ls.is_in_play_in_editor():ls.editor_request_end_play()
    u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)
seq=run()
until=0
u.EditorPythonScripting.set_keep_python_script_alive(True)
handle=u.register_slate_post_tick_callback(tick)

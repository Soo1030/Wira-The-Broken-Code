"""UE Editor preview of baked animation samples. Dedicated process only. Never saves a level."""
import time,traceback,unreal as u
from pathlib import Path
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
ls=u.get_editor_subsystem(u.LevelEditorSubsystem)
lib=u.EditorAssetLibrary
saved=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'CombatArt'
gaits_only='-WiraGaits' in u.SystemLibrary.get_command_line()
out=saved/('PoseReviewGaits' if gaits_only else 'PoseReviewFinal')
out.mkdir(parents=True,exist_ok=True)
def job():
    assert ls.load_level('/Engine/Maps/Templates/Template_Default')
    yield 1
    world=ed.get_editor_world()
    assert world.get_name()=='Template_Default'
    ed.set_level_viewport_camera_info(u.Vector(0,-600,110),u.Rotator(0,0,90))
    yield 1.5
    cam=actors.spawn_actor_from_class(u.SceneCapture2D,u.Vector(0,-600,110),u.Rotator(0,0,90),transient=True)
    cap=cam.get_component_by_class(u.SceneCaptureComponent2D)
    cap.set_editor_property('fov_angle',60)
    rt=u.RenderingLibrary.create_render_target2d(world,1200,480,u.TextureRenderTargetFormat.RTF_RGBA8)
    rt.set_editor_property('target_gamma',2.2)
    cap.set_editor_property('texture_target',rt)
    cap.set_editor_property('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    cap.set_editor_property('capture_every_frame',False)
    row=[]
    for x in (212,0,-212):
        actor=actors.spawn_actor_from_class(u.SkeletalMeshActor,u.Vector(x,0,1),u.Rotator(0,0,-135),transient=True)
        c=actor.get_component_by_class(u.SkeletalMeshComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_update_animation_in_editor(True)
        row.append(c)
    matroot='/Game/Wira/Campaign/Characters/MatRempit/'
    files=[] if gaits_only else sorted((saved/'Continuous').glob('A_*.txt'))
    files.extend(Path('A_Rempit_'+clip+'.txt') for clip in ['Idle','Walk','Jog'])
    for f in files:
        old=f.stem.startswith('A_Rempit_')
        if old:
            mesh=lib.load_asset(matroot+'SK_MatRempit')
            a=lib.load_asset(matroot+f.stem)
            u.AnimPoseExtensions.get_anim_pose_at_time(a,a.get_play_length()*.32,u.AnimPoseEvaluationOptions())
            yield 1.1
        else:
            a=lib.load_asset('/Game/Wira/Campaign/Combat/Takes/'+f.stem)
            with f.open(encoding='utf-8-sig') as fp:mesh=lib.load_asset(fp.readline().strip())
        mid={'A_Palm':.46,'A_Disruptor':.2,'A_Down':.23,'A_Rush':.82,'A_Voltage':.89,'A_StreetPunch':.76,'A_Brawler':.72}.get(f.stem,.41)
        for c,t in zip(row,(max(0.,mid-.32),mid,.96)):
            c.set_animation_mode(u.AnimationMode.ANIMATION_BLUEPRINT)
            c.set_skeletal_mesh_asset(mesh)
            c.set_editor_property('visibility_based_anim_tick_option',u.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
            c.set_material(0,lib.load_asset(matroot+'M_Rempit') if mesh.get_name()=='SK_MatRempit' else None)
            c.override_animation_data(a,False,False,a.get_play_length()*t,1.)
            c.set_animation(a)
            c.set_position(a.get_play_length()*t,False)
            c.override_animation_data(a,False,False,a.get_play_length()*t,1.)
        yield .55
        if old:
            for c,t in zip(row,(max(0.,mid-.32),mid,.96)):
                c.set_animation_mode(u.AnimationMode.ANIMATION_BLUEPRINT)
                c.override_animation_data(a,False,False,a.get_play_length()*t,1.)
            yield .55
        for c,t in zip(row,(max(0.,mid-.32),mid,.96)):
            pose=u.AnimPoseExtensions.get_anim_pose_at_time(a,a.get_play_length()*t,u.AnimPoseEvaluationOptions())
            for key in ('Hips','LeftHand','RightFoot','Head'):
                expected=u.AnimPoseExtensions.get_bone_pose(pose,key,u.AnimPoseSpaces.WORLD).translation
                actual=c.get_socket_transform(key,u.RelativeTransformSpace.RTS_COMPONENT).translation
                delta=(actual-expected).length()
                if delta>3:u.log_warning(f'RIG_VIEW_MISMATCH {f.stem} {key} {t} {delta}')
        cap.capture_scene()
        yield .12
        u.RenderingLibrary.export_render_target(world,rt,str(out),f.stem+'.png')
        u.log('RIG_VIEW '+f.stem+' '+str(mid))
    u.log('RIG_VIEW_OK')
def tick(dt):
    global ready
    if task.gi_running or time.monotonic()<ready:return
    try:
        ready=time.monotonic()+next(task)
        return
    except StopIteration:pass
    except Exception:u.log_error(traceback.format_exc())
    u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)
    u.SystemLibrary.quit_editor()
if ed.get_game_world() or u.EditorLoadingAndSavingUtils.get_dirty_map_packages():raise RuntimeError('Dedicated clean process required')
task=job()
ready=0
u.EditorPythonScripting.set_keep_python_script_alive(True)
handle=u.register_slate_post_tick_callback(tick)

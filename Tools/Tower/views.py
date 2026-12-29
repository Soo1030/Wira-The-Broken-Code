import unreal as u,sys,time,json,traceback
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(root/'Wira_Context_Tools'))
from survey import ls,ed,actors
out=root/'Saved/TowerQA'
def job():
    assert ls.load_level('/Game/FirstPerson/Lvl_FirstPerson')
    yield 1.5
    w=ed.get_editor_world()
    V=u.Vector
    def trace(x,y,z,c):
        h=u.SystemLibrary.line_trace_single(w,V(x,y,z),V(x,y,1450),u.TraceTypeQuery.TRACE_TYPE_QUERY1,c,[],u.DrawDebugTrace.NONE,True)
        if not h:return None
        info=h.to_tuple()
        a=next((v for v in info if isinstance(v,u.Actor)),None)
        return [round(info[4].z,1),a.get_actor_label() if a else '?']
    grid=[[x,y,trace(x,y,3450 if y>-880 else 2530,False),trace(x,y,3450 if y>-880 else 2530,True)] for y in range(-1750,3800,50) for x in range(-1750,1800,50)]
    (out/'grid.json').write_text(json.dumps(grid))
    u.log('TOWER_GRID '+str(len(grid)))
    cam=actors.spawn_actor_from_class(u.SceneCapture2D,V(0,0,3200),u.Rotator(),transient=True)
    c=cam.get_component_by_class(u.SceneCaptureComponent2D)
    c.set_editor_property('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    c.set_editor_property('capture_every_frame',False)
    c.set_editor_property('always_persist_rendering_state',True)
    c.set_editor_property('fov_angle',85)
    c.set_editor_property('show_flag_settings',[u.EngineShowFlagsSetting(show_flag_name=k,enabled=False) for k in ('Lighting','Fog','Atmosphere','VolumetricFog','EyeAdaptation','MotionBlur','Bloom','DepthOfField','Cloud','SkyLighting')])
    for name,p,yaw,pitch in [('Overview',(0,1000,3600),0,-90),('Entry',(-1599,-1380,1870),0,0),('Core',(32,50,2340),82,-13),('Aisle',(1670,-510,2310),100,-5),('Servers',(1410,3170,2620),175,0),('Exit',(-1400,2060,2940),-90,0)]:
        top=name=='Overview'
        cam.set_actor_location_and_rotation(V(*p),u.Rotator(0,pitch,yaw),False,False)
        c.set_editor_property('projection_type',u.CameraProjectionMode.ORTHOGRAPHIC if top else u.CameraProjectionMode.PERSPECTIVE)
        if top:c.set_editor_property('ortho_width',5800)
        rt=u.RenderingLibrary.create_render_target2d(w,1320,860 if top else 744,u.TextureRenderTargetFormat.RTF_RGBA8)
        c.set_editor_property('texture_target',rt)
        for _ in range(3):
            c.capture_scene()
            yield .55
        u.RenderingLibrary.export_render_target(w,rt,str(out),name+'.png')
        u.log('TOWER_VIEW '+name)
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

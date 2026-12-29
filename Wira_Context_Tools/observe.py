"""Offscreen UE inspection. Temporary camera in this process only. No saves."""
import sys,time,traceback,math
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(root/'Wira_Context_Tools'))
from survey import out,ls,ed,actors,maps,v,record,write,prop,run as inspect_maps
V=u.Vector
G=u.GameplayStatics
N=u.NavigationSystemV1
# orthographic width spans screen horizontal, top faces +X with +Y to right
def views(n):
    x,y,z,width,depth,h={'Tutorial':(670,1190,1750,7600,14900,6000),'Level1':(900,0,3700,18500,15800,11200),'Level2':(0,781,1800,17000,9000,5600)}[n]
    side=max(width,depth)
    def top(k,X,Y,w,d):return (k,(X,Y,h),(-90,0),w,round(1520*w/max(w,d)),round(1520*d/max(w,d)))
    yield ('Bird_Eye_View',(x-side*.84,y-side*.48,z+side*.84),(-42,30),0,1420,1024)
    yield top('Top_View',x,y,width,depth)
    yield ('Side_View',(x-side,y,z),(0,0),width,1440,round(1440*max(.62,(z+2600)*2/width)))
    if n=='Tutorial':
        for i,c in enumerate([-1800,2250,5500]):yield top('Route_'+str(i+1),c,770,4800,5600)
    elif n=='Level1':
        for i,c in enumerate([-1300,1500]):yield top('Route_'+str(i+1),0,c,4300,4900)
    else:
        for i,c in enumerate([-3800,700,5200]):yield top('Route_'+str(i+1),-400,c,6400,8500)
def capture(w,cam,view):
    k,pos,(pitch,yaw),width,sx,sy=view
    c=cam.get_component_by_class(u.SceneCaptureComponent2D)
    cam.set_actor_location_and_rotation(V(*pos),u.Rotator(pitch=pitch,yaw=yaw),False,False)
    c.set_editor_property('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    c.set_editor_property('projection_type',u.CameraProjectionMode.ORTHOGRAPHIC if width else u.CameraProjectionMode.PERSPECTIVE)
    if width:c.set_editor_property('ortho_width',width)
    c.set_editor_property('fov_angle',65)
    rt=u.RenderingLibrary.create_render_target2d(w,sx,sy,u.TextureRenderTargetFormat.RTF_RGBA8)
    c.set_editor_property('texture_target',rt)
    c.set_editor_property('capture_every_frame',False)
    c.set_editor_property('capture_on_movement',False)
    c.set_editor_property('show_flag_settings',[u.EngineShowFlagsSetting(show_flag_name=k,enabled=False) for k in ('Lighting','Fog','Atmosphere','VolumetricFog','EyeAdaptation','MotionBlur','Bloom','DepthOfField','Cloud','SkyLighting')])
    c.set_editor_property('lod_distance_factor',0.05)
    c.set_editor_property('max_view_distance_override',100000)
    c.set_editor_property('always_persist_rendering_state',True)
    return rt
def nav(w,n,origin):
    x0,x1,y0,y1=dict(Tutorial=(-6400,7800,-2300,4700),Level1=(-6800,8500,-9000,9000),Level2=(-4100,4100,-7300,8900))[n]
    grid=[]
    # UE 5.7 Editor asks ProcessEvent's receiver for GetWorld during PIE.
    # The static Python wrapper uses a CDO, which has no UWorld outer.
    # Dispatch the reflected queries on this PIE world's live manager.
    manager=next((obj for obj in u.ObjectIterator(N) if obj.get_outer()==w),None)
    if not manager:raise RuntimeError('PIE navigation manager unavailable')
    def project(at,extent):
        return manager.call_method('K2_ProjectPointToNavigation',(w,at,None,None,extent))
    base=project(origin,V(140,140,250))
    if base is None:raise RuntimeError('No start projection')
    def test(p):
        path=manager.call_method('FindPathToLocationSynchronously',(w,base,p,None,None))
        return int(bool(path and path.is_valid() and not path.is_partial() and len(path.path_points)>0))
    for x in range(x0,x1,100):
        for y in range(y0,y1,100):
            p=project(V(x,y,75),V(18,18,170))
            if p and abs(p.x-x)<=20 and abs(p.y-y)<=20:grid.append([x,y,round(p.z,1),test(p)])
    write(n+'_nav',dict(start=v(base),grid=grid,sampling_window=[x0,x1,y0,y1],step_cm=100))
    u.log('CTX_NAV '+n+' '+str(len(grid)))
def observe(w,n):
    keep=[]
    for a in G.get_all_actors_of_class(w,u.Actor):
        cls=a.get_class().get_name()
        if cls.startswith(('Wira','BP_Wira')) or cls in ('TargetPoint','PlayerStart','NavMeshBoundsVolume','RecastNavMesh') or (cls=='Actor' and a.get_component_by_class(u.BoxComponent)) or (cls=='StaticMeshActor' and v(a.get_actor_location())==[51,-1360,66]):
            keep.append(record(a))
    pawn=G.get_player_pawn(w,0)
    origin=pawn.get_actor_location()
    write(n+'_runtime',dict(origin=v(origin),actors=keep,mode=G.get_game_mode(w).get_class().get_name()))
    u.log('CTX_PIE '+n+' '+str(len(keep)))
    if G.get_all_actors_of_class(w,u.RecastNavMesh):nav(w,n,origin)
    else:u.log_warning('CTX_NO_RECAST '+n)
def job():
    yield .4
    inspect_maps()
    yield .2
    for n,path in maps.items():
        if not ls.load_level(path):raise RuntimeError(path)
        w=ed.get_editor_world()
        u.log('CTX_MAP '+n)
        # Inventory light component mobility on the loaded map, before any PIE actors exist.
        lights=[]
        for actor in G.get_all_actors_of_class(w,u.Light):
            component=actor.get_component_by_class(u.LightComponent)
            if component:
                lights.append(dict(name=actor.get_name(),label=actor.get_actor_label(),
                                  mobility=str(prop(component,'mobility')),kind=component.get_class().get_name(),
                                  cast_static_shadows=prop(component,'cast_static_shadows')))
        write(n+'_lights',lights)
        u.log('HOLO_MAP_LIGHTS '+n+' '+str(len(lights)))
        yield 1.2
        if not (out/'no_views').exists():
            try:
                cam=actors.spawn_actor_from_class(u.SceneCapture2D,V(0,0,9000),u.Rotator(),True)
                shots=list(views(n))
                write(n+'_views',shots)
                for view in shots+[shots[0]]:
                    rt=capture(w,cam,view)
                    for _ in range(3):
                        cam.get_component_by_class(u.SceneCaptureComponent2D).capture_scene()
                        yield .5
                    u.RenderingLibrary.export_render_target(w,rt,str(out),n+'_'+view[0]+'.png')
                    u.log('CTX_VIEW '+n+' '+view[0])
                    yield .05
                cam.get_component_by_class(u.SceneCaptureComponent2D).set_editor_property('capture_every_frame',False)
            except Exception:u.log_warning('CTX_CAMERA '+traceback.format_exc())
        if (out/'no_pie').exists():continue
        if u.EditorLoadingAndSavingUtils.get_dirty_map_packages():
            u.log_warning('CTX_DIRTY skip PIE and stop without saving')
            break
        ls.editor_request_begin_play()
        for _ in range(80):
            yield .25
            if ed.get_game_world() and G.get_player_pawn(ed.get_game_world(),0):break
        if n=='Tutorial' and ed.get_game_world():
            yield 1.5
            pc=G.get_player_controller(ed.get_game_world(),0)
            u.log('CTX_TUT controller='+str(pc)+' methods='+str([m for m in dir(pc) if 'start' in m or 'resume' in m]))
            if pc and hasattr(pc,'resume_or_start') and pc.get_menu_screen()==2:
                pc.resume_or_start()
                yield 3
        yield 2.2
        try:
            gw=ed.get_game_world()
            if not gw:raise RuntimeError('No PIE world')
            for _ in range(35):
                if not G.get_all_actors_of_class(gw,u.RecastNavMesh):
                    yield .3
                    continue
                break
            observe(gw,n)
        except Exception:u.log_warning('CTX_RUNTIME '+traceback.format_exc())
        finally:
            if ls.is_in_play_in_editor():ls.editor_request_end_play()
        yield 1
        for _ in range(60):
            if not ed.get_game_world():break
            yield .25
        if ed.get_game_world():raise RuntimeError('PIE end pending')
    u.log('CTX_FINISH')
def tick(dt):
    global wait_until
    if seq.gi_running or time.monotonic()<wait_until:return
    try:
        wait_until=time.monotonic()+next(seq)
        return
    except StopIteration:pass
    except Exception:u.log_error('CTX_FAILED '+traceback.format_exc())
    if ls.is_in_play_in_editor():ls.editor_request_end_play()
    u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)
if ed.get_game_world() or u.EditorLoadingAndSavingUtils.get_dirty_map_packages():raise RuntimeError('Dedicated clean process required')
seq=job()
wait_until=0
u.EditorPythonScripting.set_keep_python_script_alive(True)
handle=u.register_slate_post_tick_callback(tick)

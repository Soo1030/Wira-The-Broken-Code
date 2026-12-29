"""Staging only. Transient preview grid, never save the editor world."""
import unreal as u, json,traceback,time
from pathlib import Path
out=Path('E:/Wira_Clean_Project/Saved/Visual')
fx=json.loads((out.parent/'Library/fx.json').read_text())
selection='''P_Crunch_Primary_Impact P_Chains_ShockPunch_Impact_Burst P_ShieldBashImpact P_LightStrikeImpact
P_Chains_ShockPunch_Activation P_Kwang_Sword_Bolts P_FengMao_Ultimate_JumpDust P_FengMao_Dash_Trail_Mesh
P_Mudang_Primary_Impact P_Mudang_AttackWolves_Impact P_Steel_EmoteFX_ShieldSparks P_Chains_Melee_Impact'''.split()
paths=[next(p for p in fx if p.endswith('/'+n)) for n in selection]
(out/'preview.json').write_text(json.dumps(paths,indent=2))
world=u.EditorLoadingAndSavingUtils.new_blank_map(False)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
cam=actors.spawn_actor_from_class(u.SceneCapture2D,u.Vector(-1000,0,20000),u.Rotator(),False)
view=cam.get_component_by_class(u.SceneCaptureComponent2D)
rt=u.RenderingLibrary.create_render_target2d(world,1280,960,u.TextureRenderTargetFormat.RTF_RGBA8)
for key,v in dict(texture_target=rt,fov_angle=77.32,capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,capture_every_frame=True,capture_on_movement=False).items():view.set_editor_property(key,v)
assets=[u.load_asset(p) for p in paths]
assert all(assets)
u.log('FX_GRID_LOADED')
props=[]
for i,a in enumerate(assets):
 p=actors.spawn_actor_from_class(u.Emitter,u.Vector(0,(i%4-1.5)*400,20000+(1-i//4)*400),u.Rotator(),False)
 c=p.get_component_by_class(u.ParticleSystemComponent)
 c.set_template(a)
 c.set_world_scale3d(u.Vector(.55,.55,.55))
 c.set_editor_property('tick_in_editor',True) if False else None
 props.append(c)
play=u.get_editor_subsystem(u.LevelEditorSubsystem)
play.editor_play_simulate()
state={'frame':0,'wait':0}
def update(dt):
 global world,view,props
 try:
  if state['frame']==0:
   state['wait']+=1
   assert state['wait']<1200
   w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
   if not w or state['wait']<40:return
   world=w
   props=[a.get_component_by_class(u.ParticleSystemComponent) for a in u.GameplayStatics.get_all_actors_of_class(w,u.Emitter) if a.get_actor_location().z>19000]
   view=next(a.get_component_by_class(u.SceneCaptureComponent2D) for a in u.GameplayStatics.get_all_actors_of_class(w,u.SceneCapture2D) if a.get_actor_location().z>19000)
   view.set_editor_property('texture_target',rt)
   u.GameplayStatics.set_game_paused(world,False)
   u.GameplayStatics.set_global_time_dilation(world,.65)
   u.SystemLibrary.execute_console_command(world,'r.EyeAdaptationQuality 0')
   camSettings=view.get_editor_property('post_process_settings')
   camSettings.set_editor_property('override_auto_exposure_bias',True)
   camSettings.set_editor_property('auto_exposure_bias',1.)
   view.set_editor_property('post_process_settings',camSettings)
   u.log('PIE PARTICLES '+str(len(props)))
   assert len(props)==12
  state['frame']+=1
  n=state['frame']
  if n in (320,520,720):
   for c in props:
    c.set_template(None)
    c.set_template(assets[sorted(props,key=lambda e:(-e.get_world_location().z,e.get_world_location().y)).index(c)])
    c.activate(True)
  if n in [322,330,342,365,382,410,448,490,528,551,588,643,730,748,772,810]:
   u.log('view: '+str((view.get_world_location(),view.get_world_rotation(),props[0].get_world_location(),props[0].is_active())))
   u.RenderingLibrary.export_render_target(world,rt,str(out),'ready%d.png'%n)
   u.log('GRID_FRAME '+str(n))
  if n<820:return
 except Exception:u.log_error(traceback.format_exc())
 u.unregister_slate_post_tick_callback(state['cb'])
 play.editor_request_end_play()
 keep.set_keep_python_script_alive(False)
keep=getattr(u,'EditorPythonScripting',None) or getattr(u,'EditorPythonScriptingLibrary')
state['cb']=u.register_slate_post_tick_callback(update)
keep.set_keep_python_script_alive(True)

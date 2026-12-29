"""Behavioral tests for the actual editor setup script against a minimal Unreal double.
Does not validate UE reflection, collision, rendering or Windows/Quest execution.
"""
import ast,importlib.util,sys,types,math
from pathlib import Path
r=Path(__file__).parents[1]
class Vector:
 def __init__(self,x=0,y=0,z=0):self.x=x;self.y=y;self.z=z
class Rotator:
 def __init__(self,*args,roll=0,pitch=0,yaw=0):
  assert not args,'Use named rotation arguments; Python order differs from C++'
  self.roll=roll;self.pitch=pitch;self.yaw=yaw
class Actor:
 def __init__(self):self.props={'tags':[]};self.loc=Vector();self.rot=Rotator();self.label='';self.destroyed=False
 def get_actor_location(self):return self.loc
 def get_actor_rotation(self):return self.rot
 def set_actor_rotation(self,r,sweep):self.rot=r
 def set_actor_label(self,s):self.label=s
 def get_actor_label(self):return self.label
 def get_editor_property(self,n):return self.props[n]
 def set_editor_property(self,n,v):self.props[n]=v
 def actor_has_tag(self,tag):return tag in self.props['tags']
 @classmethod
 def static_class(cls):return cls
class Setup(Actor):
 def configure_clean_mission(self,training):self.props.update(required_codex=1 if training else 3,tutorial=training,next_level='/Game/Wira/Maps/Main' if training else '')
 def snap_placement(self,a,height):a.loc.z=height;return True
class Box:
 def set_box_extent(self,v):self.extent=v
class ActorSubsystem:
 def get_all_level_actors(self):return items[:]
 def get_selected_level_actors(self):return selected[:]
 def spawn_actor_from_class(self,c,l,rot):
  a=c();a.loc=l;a.rot=rot
  if c is u.WiraLevelPortal:a.props['trigger']=Box()
  items.append(a);return a
 def destroy_actor(self,a):a.destroyed=True;items.remove(a);return True
 def set_selected_level_actors(self,a):selected[:]=a
class World:
 def get_path_name(self):return mapname+'.'+mapname.rsplit('/',1)[1]
 def get_world_settings(self):return settings
class Editor:
 def get_editor_world(self):return World()
 def get_game_world(self):return None
class Transaction:
 def __init__(self,*a):pass
 def __enter__(self):return self
 def __exit__(self,*a):pass
u=types.ModuleType('unreal');u.Vector=Vector;u.Rotator=Rotator;u.Name=str
for n in ['PlayerStart','TargetPoint','WiraEnemyCharacter','WiraEvidencePickup','WiraEncounterSpawner','WiraLevelPortal','WiraSecurityTerminal','WiraCharacter','WiraGameMode','WiraVRGameMode']:
 setattr(u,n,type(n,(Actor,),{}))
u.WiraMissionSetup=Setup;u.EditorActorSubsystem=ActorSubsystem;u.UnrealEditorSubsystem=Editor
instances={ActorSubsystem:ActorSubsystem(),Editor:Editor()}
u.get_editor_subsystem=lambda c:instances[c]
u.ScopedEditorTransaction=Transaction
u.Paths=types.SimpleNamespace(project_dir=lambda:str(r),convert_relative_path_to_full=lambda p:p)
u.log=lambda t:None;u.log_warning=lambda t:None;u.log_error=lambda t:None
# Any asset/world generation request is a failure: these tools must use existing cities only.
def forbidden(*a,**kw):raise AssertionError('World loading/generation is forbidden')
u.load_asset=forbidden
sys.modules['unreal']=u
spec=importlib.util.spec_from_file_location('clean_maps',r/'Tools/clean_maps.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
for training,mapname in [(True,m.TUTORIAL),(False,m.LEVEL_ONE)]:
 settings=Actor();settings.props['default_game_mode']=None
 start=u.PlayerStart();start.loc=Vector(1000,500,100)
 end=u.TargetPoint();end.loc=Vector(1000,3500,0)
 geometry=Actor();geometry.label='OriginalCityBuilding';geometry.loc=Vector(1500,2000,0)
 old=Setup();items=[geometry,start,end,old];selected=[start,end]
 m.configure(training)
 assert geometry in items and geometry.loc.x==1500 and geometry.label=='OriginalCityBuilding'
 assert old.destroyed
 setups=[a for a in items if isinstance(a,Setup)];assert len(setups)==1
 enemies=[a for a in items if isinstance(a,u.WiraEnemyCharacter)]
 pickups=[a for a in items if isinstance(a,u.WiraEvidencePickup)]
 assert len(enemies)==(1 if training else 3) and len(pickups)==(1 if training else 3)
 assert len(set(a.props['codex_id'] for a in pickups))==len(pickups)
 assert all(a.rot.roll==0 and a.rot.pitch==0 for a in items)
 assert abs(start.rot.yaw-90)<.0001
 assert all(a.props['training_passive']==training for a in enemies)
 assert all(a.props['use_navigation']==(not training) for a in enemies)
 m.validate()
 before=list(items)
 try:m.configure(training)
 except RuntimeError as e:assert 'already' in str(e)
 else:raise AssertionError('Repeat setup must not overwrite authored gameplay')
 assert before==items
 m.set_vr(True);assert settings.props['default_game_mode']==u.WiraVRGameMode
 m.set_vr(False);assert settings.props['default_game_mode']==u.WiraGameMode
# Route validation and keyword-rotation regression.
try:m.route_points((0,0,0),(10,0,0),True)
except ValueError:pass
else:raise AssertionError('Too-short route accepted')
for p in (r/'Tools').glob('*.py'):
 tree=ast.parse(p.read_text())
 for n in ast.walk(tree):
  if isinstance(n,ast.Call) and isinstance(n.func,ast.Attribute) and n.func.attr=='Rotator':assert not n.args
print('PASS: correct city routes, geometry preservation, one-time setup, target counts, unique Codex, passive training, VR/PC switch, named rotations, no World loading')

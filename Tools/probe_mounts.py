"""Editor-only visibility samples. No transactions, saves or actor changes."""
import unreal as u
import json
from pathlib import Path

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
ls=u.get_editor_subsystem(u.LevelEditorSubsystem)
def xyz(v):
    return [round(t,1) for t in (v.x,v.y,v.z)]
def probe(a,b):
    hit=u.SystemLibrary.line_trace_single(world,u.Vector(*a),u.Vector(*b),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],u.DrawDebugTrace.NONE,False)
    if not hit:return
    info=hit.to_tuple()
    p=info[4]
    if not isinstance(p,u.Vector):raise ValueError(str(info))
    who=next((v for v in info if isinstance(v,u.Actor)),None)
    if not who:
        c=next((v for v in info if isinstance(v,u.PrimitiveComponent)),None)
        if c:who=c.get_owner()
    rows.append([a,b,xyz(p),who.get_actor_label() if who else '?'])
if ed.get_game_world() or u.EditorLoadingAndSavingUtils.get_dirty_map_packages():raise RuntimeError('Clean process required')
import time,traceback
def job():
    global world,rows
    yield .6
    for m,path in enumerate(['/Game/Maps/TutorialMap','/Game/Maps/Main','/Game/FirstPerson/Lvl2']):
        if not ls.load_level(path):raise RuntimeError(path)
        yield 1.5
        ls.editor_request_begin_play()
        for _ in range(100):
            yield .2
            world=ed.get_game_world()
            if world and u.GameplayStatics.get_player_pawn(world,0):break
        yield 3
        world=ed.get_game_world()
        rows=[]
        if not m:
            for x in range(700,1651,25):
                for z in (130,165,195,225,260):
                    for y in (-250,730):probe((x,240,z),(x,y,z))
        elif m==1:
            for y in range(440,2251,10):
                for z in (70,120,165,205,260,328):
                    for x in (-620,680):probe((0,y,z),(x,y,z))
        else:
            for y in range(1020,3751,10):
                for z in (60,115,145,180,240,325,385):
                    probe((-1460,y,z),(-2250,y,z))
                    probe((-120,y,z),(620,y,z))
            for x in range(-1640,360,20):
                for z in (70,130,185,230):probe((x,3070,z),(x,3790,z))
        (root/f'Mounts{m}.json').write_text(json.dumps(rows))
        u.log('MOUNT_RAYS '+path+' '+str(len(rows))+' '+str(rows[:1]))
        ls.editor_request_end_play()
        yield 1.5
        for _ in range(60):
            if not ed.get_game_world():break
            yield .2
it=job()
due=0
def tick(dt):
    global due
    if time.monotonic()<due:return
    try:due=time.monotonic()+next(it)
    except Exception as e:
        if not isinstance(e,StopIteration):u.log_error(traceback.format_exc())
        u.unregister_slate_post_tick_callback(token)
        if ls.is_in_play_in_editor():ls.editor_request_end_play()
        u.EditorPythonScripting.set_keep_python_script_alive(False)
u.EditorPythonScripting.set_keep_python_script_alive(True)
token=u.register_slate_post_tick_callback(tick)

"""Apply the reviewed ones only, after hash comparison to our fresh bake."""
from pathlib import Path
import unreal as u
import hashlib,json,shutil
saved=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
out=saved/'Library'
approved=json.loads((out/'approved_takes.json').read_text())
takes=saved.parent/'Content/Wira/Campaign/Combat/Takes'
review=json.loads((out/'smooth.json').read_text())
assert set(review)=={f.stem for f in (out/'Refine').glob('A_Lib_*.txt')}
assert len(review)==14 and '-WiraRefineKeys' in u.SystemLibrary.get_command_line()
for name in review:
    assert name.startswith('A_Lib_') and '/' not in name
    assert hashlib.sha256((takes/(name+'.uasset')).read_bytes()).hexdigest()==approved[name],name
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
u.SystemLibrary.execute_console_command(world,'Wira.BakePerformances')
u.log('LIB_REFINE_CALLED '+str(len(review)))

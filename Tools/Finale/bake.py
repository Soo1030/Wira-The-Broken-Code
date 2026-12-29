"""UE Editor startup script. Use -ExecutePythonScript. Never save map packages."""
import unreal as u
from pathlib import Path
folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Finale/Keys'
# On the first bake, UE has not yet run PostLoad on newly duplicated Montages.
# Run a second time in a fresh editor process to verify persistent duration.
first=any(not u.EditorAssetLibrary.does_asset_exist('/Game/Wira/Campaign/Combat/Takes/M_'+f.stem)
          for f in folder.glob('A_Fin_*.txt'))
if first:
    u.SystemLibrary.execute_console_command(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),'Wira.BakePerformances')
names=[f.stem for f in folder.glob('A_Fin_*.txt')]
assert len(names)>0
for n in names:
    for p in ('','M_'):
        obj=u.load_asset('/Game/Wira/Campaign/Combat/Takes/'+p+n)
        u.log('VERIFY_TAKE '+p+n+' '+str(obj.get_play_length() if obj else 'unloaded'))
        assert obj and ((first and p) or obj.get_play_length()>.1),p+n
u.log(('FIN_RELOAD_REQUIRED ' if first else 'FIN_MONTAGES_OK ')+str(len(names)))

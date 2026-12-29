"""Run in a new editor process after bake and prop import. Only add missing sockets on the new rifle."""
from pathlib import Path
import unreal as u
import math
lib=u.EditorAssetLibrary
base='/Game/Wira/Campaign/Combat/'
gun=lib.load_asset(base+'SM_FinBullpup')
assert gun
modified=False
for name,loc in [('Muzzle',(27.6,0,6.8)),('Grip',(0,0,0)),('Support',(16,0,1))]:
    if not gun.find_socket(name):
        s=u.new_object(u.StaticMeshSocket,outer=gun)
        s.set_editor_property('socket_name',name)
        s.set_editor_property('relative_location',u.Vector(*loc))
        gun.add_socket(s)
        modified=True
    assert gun.find_socket(name)
    u.log('BULLPUP_SOCKET '+name+' '+str(gun.find_socket(name).get_editor_property('relative_location')))
if modified:assert lib.save_loaded_asset(gun,False)
folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Finale/Keys'
files=sorted(folder.glob('A_Fin_*.txt'))
assert len(files)==77
for f in files:
    sequence=lib.load_asset(base+'Takes/'+f.stem)
    track=lib.load_asset(base+'Takes/M_'+f.stem)
    with f.open() as handle:
        body=u.load_asset(handle.readline().strip())
        expected=handle.readline().split()
    assert track.get_editor_property('skeleton')==sequence.get_editor_property('skeleton')==body.get_editor_property('skeleton')
    length=sequence.get_play_length()
    assert length>.1 and abs(track.get_play_length()-length)<.01
    frames=[]
    for phase in [0,.19,.4,.46,.7,.98]:
        pose=u.AnimPoseExtensions.get_anim_pose_at_time(sequence,length*phase,u.AnimPoseEvaluationOptions())
        names=u.AnimPoseExtensions.get_bone_names(pose)
        assert list(map(str,names))==expected
        coords=[]
        for n in names:
            tr=u.AnimPoseExtensions.get_bone_pose(pose,n,u.AnimPoseSpaces.WORLD)
            coords.extend([tr.translation.x,tr.translation.y,tr.translation.z])
        assert all(math.isfinite(c) and abs(c)<800 for c in coords),f.stem
        frames.append(coords)
    delta=max(abs(a-b) for fr in frames[1:] for a,b in zip(fr,frames[0]))
    assert delta>.01,f.stem
    u.log('FIN_SAMPLE '+f.stem+' travel_cm='+str(round(delta,3)))
u.log('FIN_SAMPLES_OK '+str(len(files)))

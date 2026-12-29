"""Headless Blender. Derivatives only. Common landmarks, native proportions, normalized skin."""
import sys,bpy,numpy as np, json, shutil, math, bmesh
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from audit import source,points,out
from mathutils import Vector,Matrix
dest=out/'Build'
dest.mkdir(exist_ok=True)
def export(name):
    bpy.ops.export_scene.fbx(filepath=str(dest/(name+'.fbx')),use_selection=True,object_types={'MESH','ARMATURE'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',use_armature_deform_only=True,add_leaf_bones=False,axis_forward='-Y',axis_up='Z',bake_anim=False,use_mesh_modifiers=False,mesh_smooth_type='FACE',path_mode='STRIP')
def build(label,height):
    o=source(label)
    hero=label=='Hero'
    if bpy.context.mode!='OBJECT':bpy.ops.object.mode_set(mode='OBJECT')
    v=points(o)
    zmin=v[:,2].min()
    scale=v[:,2].max()-zmin
    v[:,2]-=zmin
    v/=scale
    joints={}
    def bone(n,p,h,t):
        joints[n]=(p,np.array(h),np.array(t))
    chain=[(0,0,.535),(0,0,.594),(0,0,.68),(0,0,.736),(0,0,.844),(0,-.005,.895),(0,-.01,.99)]
    par=None
    for i,n in enumerate(('Hips','Spine','Spine1','Spine2','Neck','Head')):
        bone(n,par,chain[i],chain[i+1]);par=n
    for s,side in ((1,'Left'),(-1,'Right')):
        x=1 if label!='VIP' else .94
        u={'Cable':(.105,.798,.172,.697,.224,.581,.247,.513),
           'VIP':(.119,.792,.194,.687,.228,.531,.247,.465),
           'Rover':(.101,.79,.169,.676,.246,.546,.278,.449),
           'Hero':(.124,.778,.176,.68,.264,.584,.296,.496)}[label]
        arm=[(.038,.008,.793)]+[(s*u[i],(.013,.015,-.013,-.035)[i//2],u[i+1]) for i in range(0,8,2)]
        arm[0]=(s*.038,.008,.793)
        par='Spine2'
        for i,n in enumerate(('Shoulder','Arm','ForeArm','Hand')):
            bone(side+n,par,arm[i],arm[i+1]);par=side+n
        leg=[(s*.052,0,.512),(s*.075,-.014,.28),(s*.092,.006,.062),(s*.098,-.058,.027),(s*.1,-.082,.022)]
        if label=='Rover':leg=[(a*1.22,b,c) for a,b,c in leg]
        par='Hips'
        for i,n in enumerate(('UpLeg','Leg','Foot','ToeBase')):
            bone(side+n,par,leg[i],leg[i+1]);par=side+n
    names=list(joints)
    D=[]
    for n,(p,a,b) in joints.items():
        r=b-a
        closest=a+np.clip(((v-a)@r)/(r@r),0,1)[:,None]*r
        d=np.sum((v-closest)**2,axis=1)
        # Keep the backpack with the chest, the welding unit and cybernetic armour with their arm.
        if n.endswith(('Arm','Hand','Shoulder')):
            sign=1 if n.startswith('Left') else -1
            cutoff=np.interp(v[:,2],[.45,.55,.69,.77,.81],[.173,.163,.128,.116,.073])
            d+=np.maximum(0,cutoff-sign*v[:,0])*.48
            if label=='Rover':d+=np.maximum(0,v[:,1]-.072)*.5
        elif n in ('Hips','Spine','Spine1','Spine2'):d-=.0013
        elif 'Leg' in n:d+=np.maximum(0,(-1 if n.startswith('Left') else 1)*v[:,0])*.2
        D.append(d)
    d=np.array(D).T
    w=np.exp(-(d-d.min(1)[:,None])/.00074)
    if hero:
        # Transfer actual deform weights. Collapse Rigify twist segments into their parent limb.
        table={'spine':'Hips','spine.001':'Spine','spine.002':'Spine1','spine.003':'Spine2','spine.004':'Neck','spine.005':'Neck','spine.006':'Head'}
        for end,side in [('L','Left'),('R','Right')]:
            for key,p in zip(['thigh','shin','foot','toe','shoulder','upper_arm','forearm','hand','pelvis','breast'],['UpLeg','Leg','Foot','ToeBase','Shoulder','Arm','ForeArm','Hand','Hips','Spine2']):
                table[key+'.'+end]=side+p if key not in ('pelvis','breast') else p
        idx={g.index:names.index(table[g.name[4:].split('.001')[0] if g.name.endswith(('.L.001','.R.001')) else g.name[4:]]) for g in o.vertex_groups if g.name.startswith('DEF-')}
        old=np.zeros_like(w)
        for vert in o.data.vertices:
            for g in vert.groups:
                if g.group in idx:old[vert.index,idx[g.group]]+=g.weight
        ok=old.sum(1)>.1
        print('WEIGHT_TRANSFER',ok.sum(),len(ok))
        w[ok]=old[ok]
        for k,tex in zip(('Base','ORM','Normal'),('Image_0','Image_1','Image_2')):
            b=bpy.data.images[tex].packed_file.data
            suffix='png' if b.startswith(b'\x89PNG') else 'jpg'
            (dest/f'T_{label}_{k}.{suffix}').write_bytes(b)
    else:
        for k,suf in zip(('Base','Normal','Rough','Metal'),('map','normalMap','roughnessMap','metalnessMap')):
            shutil.copyfile(out/label/f'conversion_material_0_{suf}.png',dest/f'T_{label}_{k}.png')
    # Weld weights across coincident UV seam duplicates and smooth transitions along triangle adjacency.
    w/=w.sum(1)[:,None]
    unique,inv=np.unique(np.round(v,5),axis=0,return_inverse=True)
    inv=inv.ravel()
    edge=np.array([e.vertices[:] for e in o.data.edges])
    a,b=inv[edge.T]
    for _ in range(3 if hero else 15):
        sums=np.zeros((len(unique),len(names)))
        np.add.at(sums,inv,w)
        merged=sums/np.bincount(inv)[:,None]
        nbr=np.zeros_like(merged)
        np.add.at(nbr,a,merged[b]);np.add.at(nbr,b,merged[a])
        avg=nbr/np.maximum(1,np.bincount(np.concatenate((a,b)),minlength=len(unique)))[:,None]
        w=(.66*merged+.34*avg)[inv]
    w[w<.012]=0
    w[np.arange(len(v))[:,None],np.argsort(w,axis=1)[:,:-4]]=0
    w/=w.sum(1)[:,None]
    assert np.isfinite(w).all() and np.max(np.abs(w.sum(1)-1))<1e-5
    bpy.ops.object.select_all(action='DESELECT')
    o.modifiers.clear();o.vertex_groups.clear();o.parent=None;o.matrix_world=Matrix.Identity(4)
    o.data.vertices.foreach_set('co',np.ascontiguousarray(v*height,dtype=np.float32).ravel())
    o.data.update()
    o.data.materials.clear();o.data.materials.append(bpy.data.materials.new('Uniform'))
    for i,n in enumerate(names):
        g=o.vertex_groups.new(name=n)
        for j in np.flatnonzero(w[:,i]):g.add([int(j)],float(w[j,i]),'REPLACE')
    for obj in bpy.data.objects:
        if obj.type=='ARMATURE':obj.name='SourceOnly'
    bpy.context.scene.unit_settings.system='METRIC'
    bpy.context.scene.unit_settings.scale_length=.01
    bpy.ops.object.armature_add(enter_editmode=True)
    rig=bpy.context.object
    rig.name='Armature';rig.data.edit_bones.remove(rig.data.edit_bones[0])
    for n,(parent,a,b) in joints.items():
        bone=rig.data.edit_bones.new(n)
        bone.head=Vector(a*height);bone.tail=Vector(b*height)
        if parent:bone.parent=rig.data.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    o.parent=rig;o.modifiers.new('Skin','ARMATURE').object=rig
    o.select_set(True);o.name='Skin'+label
    bpy.context.view_layer.update()
    export('SK_'+label)
    # Finite deformed vertices, no separated UV seam, no inversion due to unnormalized influence.
    for n in ['LeftForeArm','RightArm','RightLeg','Spine2']:
        b=rig.pose.bones[n];b.rotation_mode='XYZ';b.rotation_euler.x=.68
    bpy.context.view_layer.update()
    test=points(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    dilation=np.linalg.norm(test[edge[:,0]]-test[edge[:,1]],axis=1)/np.maximum(.5,np.linalg.norm((v[edge[:,0]]-v[edge[:,1]])*height,axis=1))
    assert np.isfinite(test).all() and np.max(np.abs(test-v*height))>2
    print('SKIN_AUDIT',label,len(v),'influences',int((w>0).sum(1).max()),'stretch99,max',np.quantile(dilation,.99),dilation.max(),flush=True)
    for b in rig.pose.bones:b.matrix_basis=Matrix.Identity(4)
    if hero:
        # Dedicated owner-only mesh omits torso, cape and head. Hand close with a soft bend in hand space.
        bm=bmesh.new();bm.from_mesh(o.data);bm.verts.ensure_lookup_table()
        weight=w[:,[i for i,n in enumerate(names) if n.endswith(('Arm','Hand','Leg','Foot','ToeBase'))]].sum(1)
        bmesh.ops.delete(bm,geom=[p for p in bm.verts if weight[p.index]<.44 or (v[p.index,2]<.47 and abs(v[p.index,0])>.15)],context='VERTS')
        for p in bm.verts:
            if abs(p.co.x)>height*.256 and p.co.z>height*.45:
                curl=min(1,max(0,(.567*height-p.co.z)/(.067*height)))
                p.co.x*=1-.105*curl*curl
                p.co.z+=height*.046*curl*curl
        bm.to_mesh(o.data);bm.free()
        export('SK_Guard')
for n,h in [('Cable',181),('Rover',184),('VIP',208),('Hero',181)]:
    if '--' not in sys.argv or n in sys.argv:build(n,h)

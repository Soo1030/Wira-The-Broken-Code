"""UE 5.7. New project-local additive materials, no shared material edits."""
import unreal as u
from pathlib import Path
import json
root='/Game/Wira/Campaign/Combat'
v=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Visual'
ed=u.MaterialEditingLibrary
def setp(o,**kw):
 for k,x in kw.items():o.set_editor_property(k,x)
 return o
def node(n,x,y,**kw):return setp(ed.create_material_expression(mat,getattr(u,'MaterialExpression'+n),x,y),**kw)
common="""
float2 p=Tex*2-1;
float u=Tex.x;
float v=Tex.y;
float t=Clock;
float glow=0.0;
float beat=0.5+0.5*cos(6.283*(t*1.6+Advance*Advance*1.8));
float3 col=Hue.rgb;
"""
profiles={
 'Perimeter':"""
 float r=length(p);
 float theta=atan2(p.y,p.x)*0.159155+0.5;
 float dash=smoothstep(.07,.13,frac(theta*24-t*.36));
 float tick=smoothstep(.89,.93,frac(theta*48));
 float scan=frac(t*.76+Advance*.2);
 float rings=.78*exp(-abs(r-.967)*88)+.27*exp(-abs(r-.974)*18);
 rings+=.95*dash*exp(-abs(r-.91)*52)+tick*smoothstep(.75,.91,r)*step(r,.94);
 float wave=exp(-abs(r-(.88-.6*scan))*39)*(1-scan);
 float arrow=abs(frac(theta*8+.5)-.5);
 float mark=(1-smoothstep(.009,.028,abs(r-.62-arrow*.63)))*(1-smoothstep(.22,.32,arrow));
 glow=(rings+mark*(.24+.48*beat)+wave*.56+.045*r)*step(r,1);
 """,
 'Lane':"""
 float y=abs(p.y);
 float x=abs(p.x);
 float stripes=smoothstep(.14,.21,frac(12*u-2*t));
 float edge=.88*exp(-abs(y-.953)*43)+.35*exp(-abs(y-.925)*12);
 float f=abs(frac(4*u+.28*y-t*1.28)-.5);
 float chev=(1-smoothstep(.018,.055,f))*(1-smoothstep(.55,.77,y));
 glow=edge+chev*(.49+.52*beat)+stripes*.65*exp(-abs(y-.806)*38)+.65*exp(-abs(x-.981)*65)+.025;
 """,
 'Pylon':"""
 float x=abs(p.x);
 float y=abs(p.y);
 float arc=abs(frac(3*v+.38*x-t*1.7)-.5);
 glow=(1-smoothstep(.027,.083,arc))*(1-x*x)*(1-y*y)*1.35+.66*exp(-x*12)*(1-y);
 """,
 'Ion':"""
 float f=floor(t*31);
 float offset=sin(21*u+.48*f)*.23+sin(43*u-f*1.21)*.105+sin(139*u+f)*.06+sin(257*u)*.022;
 float x=abs(p.y-offset*sin(3.14159*u)*Advance);
 glow=(1.32*exp(-x*32)+.4*exp(-x*6)+.15*exp(-abs(p.y+.55*offset)*25)*Advance)*smoothstep(0,.06,1-abs(p.x));
 col=lerp(col,float3(2,3,4),.57*exp(-x*19));
 """,
 'Bloom':"""
 float r=length(p);
 float rays=pow(abs(cos(atan2(p.y,p.x)*5+t*8)),7);
 glow=2.4*exp(-r*7)+rays*.69*exp(-r*2.8)+exp(-abs(r-.44)*55)*.23;
 col=lerp(col,float3(2.8,3.4,4),exp(-r*6));
 """,
 'Barrier':"""
 float band=pow(abs(sin((v*27-t*.42)*3.14159)),12);
 float scan=exp(-abs(frac(v+t*.47)-.5)*60);
 glow=(.045+band*.035+scan*.115+pow(saturate(Rim),1.3)*.83);
 """,
 'Stream':"""
 float x=abs(p.y);
 float streak=exp(-abs(x-.48)*35)+.43*exp(-x*9)+.33*exp(-abs(x-.78)*46);
 glow=streak*smoothstep(0,.72,u)*(1-smoothstep(.89,1,u))*(.67+.28*sin(u*22+t*41));
 """}
# Explicit, hash-guarded refresh of the three new warning materials only.
import hashlib
refresh='-WiraAdjustExposure' in u.SystemLibrary.get_command_line()
target={'Perimeter','Lane','Pylon'}
if refresh:
 hashes=json.loads((v/'telegraph_baseline.json').read_text())
 assert set(hashes)==target
 for key,value in hashes.items():
  f=v.parents[1]/'Content/Wira/Campaign/Combat'/('M_Vis_'+key+'.uasset')
  assert hashlib.sha256(f.read_bytes()).hexdigest()==value,key
for key,shader in profiles.items():
 name='M_Vis_'+key
 if refresh:
  if key not in target:continue
  mat=u.load_asset(root+'/'+name)
  assert mat and mat.get_name()==name
  ed.delete_all_material_expressions(mat)
 else:
  if u.EditorAssetLibrary.does_asset_exist(root+'/'+name):continue
  mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
 setp(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT,blend_mode=u.BlendMode.BLEND_ADDITIVE,two_sided=key!='Barrier')
 params={'Tex':node('TextureCoordinate',-710,-360),'Clock':node('Time',-710,-170),
 'Advance':node('ScalarParameter',-710,10,parameter_name='Advance',default_value=1.0),
 'Hue':node('VectorParameter',-710,180,parameter_name='Tint',default_value=u.LinearColor(.08,.96,2.9,1))}
 if key=='Barrier':params['Rim']=node('Fresnel',-700,385)
 gain='1.'
 if key in target:
  params['Adapt']=node('EyeAdaptation',-710,400)
  gain='(.94+.72*Advance+.21*beat)*clamp(1.04/max(Adapt,.025),1.,34.)'
  if key=='Pylon':
   # The plane's local X axis is upright on the rim. Move the arrows up.
   shader="""float y=abs(p.x);
   float x=abs(p.y);
   float arc=abs(frac(2.6*u+.32*x-t*1.42)-.5);
   glow=((1-smoothstep(.053,.125,arc))*(1-x*x)*2.15+.44*exp(-x*8))*(1-y*y);"""
  if key=='Lane':shader=shader.replace('(.49+.52*beat)','(.71+.42*beat)')
 body=node('Custom',-360,0,description='Wira '+key,inputs=[setp(u.CustomInput(),input_name=k) for k in params],code=common+shader+'\nreturn col * glow * '+gain+';')
 for k,a in params.items():assert ed.connect_material_expressions(a,'',body,k),k
 assert ed.connect_material_property(body,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 ed.recompile_material(mat)
 assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
 u.log('VIS_MAT '+key)
for f in json.loads((v/'migrated.json').read_text()):
 assert u.load_asset(f),f
u.log('VIS_DEPS_RELOADED')
exec(compile((v.parents[1]/'Tools/Visual/bake.py').read_text(),'bake.py','exec'))

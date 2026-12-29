"""Create the original PC investigation outline once. Existing assets are never replaced."""
import unreal as u
folder='/Game/Wira/Campaign'
name='M_WiraInvestigation'
assert not u.EditorAssetLibrary.does_asset_exist(folder+'/'+name)
lib=u.MaterialEditingLibrary
m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
assert m
def enum(cls,needle):
    return getattr(cls,next(n for n in dir(cls) if n.replace('_','').upper()==needle.upper()))
m.set_editor_property('material_domain',enum(u.MaterialDomain,'MDPostProcess'))
m.set_editor_property('blendable_location',enum(u.BlendableLocation,'BLSceneColorAfterTonemapping'))
custom=lib.create_material_expression(m,u.MaterialExpressionCustom,0,0)
custom.set_editor_property('description','WIRA | visible surface edge')
custom.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
custom.set_editor_property('code',"""
float3 src=Frame.rgb;
float s=Mask.r;
float mark=s-FirstCode;
if(mark<0 || mark>3 || abs(mark-round(mark))>.01 || ObjectZ.r>SurfaceZ.r+1.0) return src;
float2 uv=GetDefaultSceneTextureUV(Parameters,25);
float2 h=View.BufferSizeAndInvSize.zw*1.8;
float edge=max(max(abs(s-SceneTextureLookup(uv+float2(h.x,0),25,false).r),abs(s-SceneTextureLookup(uv-float2(h.x,0),25,false).r)),
               max(abs(s-SceneTextureLookup(uv+float2(0,h.y),25,false).r),abs(s-SceneTextureLookup(uv-float2(0,h.y),25,false).r)));
float3 ink=mark<.5?float3(1,.42,.035):mark<1.5?float3(.03,.9,1):mark<2.5?float3(1,.065,.09):float3(.15,1,.48);
return lerp(src,ink,saturate(Strength)*(.085+.87*saturate(edge)));
""")
links={}
for j,(pin,kind) in enumerate([('Frame','PostProcessInput0'),('Mask','CustomStencil'),('ObjectZ','CustomDepth'),('SurfaceZ','SceneDepth')]):
    t=lib.create_material_expression(m,u.MaterialExpressionSceneTexture,-520,220*j)
    t.set_editor_property('scene_texture_id',enum(u.SceneTextureId,'PPI'+kind))
    links[pin]=t
for pin,value in [('FirstCode',221.),('Strength',0.)]:
    t=lib.create_material_expression(m,u.MaterialExpressionScalarParameter,-520,220*len(links))
    t.set_editor_property('parameter_name',pin)
    t.set_editor_property('default_value',value)
    links[pin]=t
inputs=[]
for pin in links:
    entry=u.CustomInput()
    entry.set_editor_property('input_name',pin)
    inputs.append(entry)
custom.set_editor_property('inputs',inputs)
for pin,t in links.items():
    assert lib.connect_material_expressions(t,'',custom,pin),pin
assert lib.connect_material_property(custom,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m)
u.log('LENS_MATERIAL '+m.get_path_name())

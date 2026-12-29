"""Create only missing WIRA assets. Requires Blender kit.json and matching per-mesh FBX."""
import unreal as u,json
from pathlib import Path
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Foundry'
kit=json.loads((src/'kit.json').read_text())
root='/Game/Wira/Campaign/Foundry'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
u.SystemLibrary.execute_console_command(ed.get_editor_world(),'Interchange.FeatureFlags.Import.FBX 0')
def apply(obj,**kw):
    for k,v in kw.items():obj.set_editor_property(k,v)
def save(asset):
    if not lib.save_loaded_asset(asset,False):raise RuntimeError(asset.get_name())
def load(name):
    return lib.load_asset(root+'/'+name) if lib.does_asset_exist(root+'/'+name) else None
mat=load('M_Fabricated')
if not mat:
    mat=tools.create_asset('M_Fabricated',root,u.Material,u.MaterialFactoryNew())
    e=u.MaterialEditingLibrary
    def node(kind,x,y,**opts):
        a=e.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
        apply(a,**opts)
        return a
    def wire(a,b,pin,p=''):
        if not e.connect_material_expressions(a,p,b,pin):raise RuntimeError(pin)
    def output(a,p,pin=''):
        if not e.connect_material_property(a,pin,getattr(u.MaterialProperty,'MP_'+p)):raise RuntimeError(p)
    vertex=node('VertexColor',-1120,-260)
    color=node('VectorParameter',-1130,-20,parameter_name='Finish',default_value=u.LinearColor(1,1,1,1))
    paint=node('Multiply',-820,-260)
    wire(vertex,paint,'A');wire(color,paint,'B')
    output(paint,'BASE_COLOR');output(vertex,'METALLIC','A')
    output(node('ScalarParameter',-400,-10,parameter_name='Roughness',default_value=.43),'ROUGHNESS')
    value=node('ScalarParameter',-820,145,parameter_name='Fill',default_value=.23)
    glow=node('Multiply',-570,110)
    wire(paint,glow,'A');wire(value,glow,'B')
    eye=node('EyeAdaptation',-800,310)
    limit=node('Max',-560,300,const_b=.0001)
    wire(eye,limit,'A')
    div=node('Divide',-285,145)
    wire(glow,div,'A');wire(limit,div,'B');output(div,'EMISSIVE_COLOR')
    e.recompile_material(mat);save(mat)
tasks=[]
for name in kit:
    if load(name):continue
    opt=u.FbxImportUI()
    apply(opt,import_as_skeletal=False,import_animations=False,import_materials=False,import_textures=False,
          automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH)
    apply(opt.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,
          vertex_color_import_option=u.VertexColorImportOption.REPLACE,convert_scene=True)
    t=u.AssetImportTask()
    apply(t,automated=True,filename=str(src/(name+'.fbx')),destination_path=root,replace_existing=False,options=opt,save=False)
    tasks.append(t)
if tasks:tools.import_asset_tasks(tasks)
for t in tasks:
    for obj in t.get_objects():
        if isinstance(obj,u.StaticMesh):
            obj.set_material(0,mat)
            save(obj)
for name in kit:
    a=load(name)
    if not a:raise RuntimeError('Missing '+name)
    b=a.get_bounding_box()
    u.log('KIT_IMPORT '+name+' '+str(b.min)+' '+str(b.max))
u.log('KIT_READY '+str(len(kit)))

"""Only the new combat materials. Back these up before use."""
import unreal as u
prefix='/Game/Wira/Campaign/Combat/'
ed=u.MaterialEditingLibrary
lib=u.EditorAssetLibrary
for n in ['Field','Blue','Gold','Cable','Rover','VIP','Hero']:
    m=lib.load_asset(prefix+'M_'+n)
    assert m
    if lib.get_metadata_tag(m,'WiraExposure')=='1':continue
    light=n in ('Field','Blue','Gold')
    port=u.MaterialProperty.MP_EMISSIVE_COLOR
    original=ed.get_material_property_input_node(m,port if light else u.MaterialProperty.MP_BASE_COLOR)
    assert original
    eye=ed.create_material_expression(m,u.MaterialExpressionEyeAdaptation,-915,-680)
    floor=ed.create_material_expression(m,u.MaterialExpressionMax,-685,-680)
    floor.set_editor_property('const_b',.0001)
    gain=ed.create_material_expression(m,u.MaterialExpressionMultiply,-430,-480)
    gain.set_editor_property('const_b',.85 if light else .19)
    result=ed.create_material_expression(m,u.MaterialExpressionDivide,-210,-480)
    for a,b,p in [(eye,floor,'A'),(original,gain,'A'),(gain,result,'A'),(floor,result,'B')]:
        assert ed.connect_material_expressions(a,'',b,p)
    assert ed.connect_material_property(result,'',port)
    ed.recompile_material(m)
    lib.set_metadata_tag(m,'WiraExposure','1')
    assert lib.save_loaded_asset(m,False)
    u.log('COMBAT_EXPOSURE '+n)
u.SystemLibrary.quit_editor()

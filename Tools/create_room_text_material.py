"""One-time creation of a masked TextRender material alongside the Rooms06 palette."""
import unreal as ue

folder = "/Game/Wira/Rooms06"
name = "M_WiraRoomText"
assets = ue.EditorAssetLibrary
if assets.does_asset_exist(folder + "/" + name):
    raise RuntimeError("Refusing to replace an existing material")
font = ue.load_asset("/Engine/EngineFonts/RobotoDistanceField")
if not font:
    raise RuntimeError("Missing default TextRender font")
material = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
if not material:
    raise RuntimeError("Could not create " + name)
material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
material.set_editor_property("opacity_mask_clip_value", 0.48)
lib = ue.MaterialEditingLibrary
node = lib.create_material_expression
glyph = node(material, ue.MaterialExpressionFontSampleParameter, -450, 440)
glyph.set_editor_property("parameter_name", "Font")
glyph.set_editor_property("font", font)
color = node(material, ue.MaterialExpressionVertexColor, -600, -60)
eye = node(material, ue.MaterialExpressionEyeAdaptation, -700, 180)
limit = node(material, ue.MaterialExpressionMax, -450, 180)
limit.set_editor_property("const_b", 0.0001)
divide = node(material, ue.MaterialExpressionDivide, -200, 0)
for source, target, pin in ((eye, limit, "A"), (color, divide, "A"), (limit, divide, "B")):
    if not lib.connect_material_expressions(source, "", target, pin):
        raise RuntimeError("Connection failed on " + pin)
if not lib.connect_material_property(divide, "", ue.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError("Missing emissive output")
if not lib.connect_material_property(glyph, "A", ue.MaterialProperty.MP_OPACITY_MASK):
    raise RuntimeError("Missing font alpha")
lib.recompile_material(material)
if not assets.save_loaded_asset(material):
    raise RuntimeError("Could not save " + name)
ue.log("WIRA_CREATED " + material.get_path_name())

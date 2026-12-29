"""One-time world-space Slate surface. Keep the correct exposure in all puzzle bays."""
import unreal as ue

folder = "/Game/Wira/Campaign/Foundry"
name = "M_AssistGlass"
library = ue.EditorAssetLibrary
if library.does_asset_exist(folder + "/" + name):
    raise RuntimeError("Existing display material is never replaced")
default = ue.load_asset("/Engine/EngineResources/DefaultTexture")
if not default:
    raise RuntimeError("Default slate texture missing")
mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
lib = ue.MaterialEditingLibrary
node = lib.create_material_expression
slate = node(mat, ue.MaterialExpressionTextureSampleParameter2D, -770, -200)
slate.set_editor_property("texture", default)
slate.set_editor_property("parameter_name", "SlateUI")
brightness = node(mat, ue.MaterialExpressionScalarParameter, -770, 90)
brightness.set_editor_property("parameter_name", "ScreenGain")
brightness.set_editor_property("default_value", 1.25)
rgb = node(mat, ue.MaterialExpressionMultiply, -450, -90)
eye = node(mat, ue.MaterialExpressionEyeAdaptation, -770, 270)
limit = node(mat, ue.MaterialExpressionMax, -450, 270)
limit.set_editor_property("const_b", .0001)
result = node(mat, ue.MaterialExpressionDivide, -200, 0)
for source, target, pin in ((slate, rgb, "A"), (brightness, rgb, "B"), (eye, limit, "A"),
                            (rgb, result, "A"), (limit, result, "B")):
    if not lib.connect_material_expressions(source, "", target, pin):
        raise RuntimeError("Failed to connect " + pin)
if not lib.connect_material_property(result, "", ue.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError("No emissive output")
lib.recompile_material(mat)
if not library.save_loaded_asset(mat):
    raise RuntimeError("Save failed")
ue.log("WIRA_GLASS_READY " + mat.get_path_name())

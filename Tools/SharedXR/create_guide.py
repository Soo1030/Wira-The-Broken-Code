"""Create the unlit, alpha-cutout guide for the VR wrist only. No level saves."""
import unreal as ue

source = "/Game/Wira/Campaign/Foundry/M_AssistGlass"
target = "/Game/Wira/Campaign/Foundry/M_XRGuide"
assets = ue.EditorAssetLibrary
lib = ue.MaterialEditingLibrary
mask = ue.MaterialProperty.MP_OPACITY_MASK
if assets.does_asset_exist(target):
    raise RuntimeError("Existing guide is never replaced")
parent = assets.load_asset(source)
if not parent or parent.get_editor_property("shading_model") != ue.MaterialShadingModel.MSM_UNLIT:
    raise RuntimeError("Project unlit slate material unavailable")
# Keep the source's SlateUI sampling, screen gain and exposure compensation.
def find_slate(mat):
    pending = [lib.get_material_property_input_node(mat,ue.MaterialProperty.MP_EMISSIVE_COLOR)]
    seen = set()
    while pending:
        expr = pending.pop()
        if expr is None or expr.get_path_name() in seen:
            continue
        seen.add(expr.get_path_name())
        if isinstance(expr,ue.MaterialExpressionTextureSampleParameter2D) and str(expr.get_editor_property("parameter_name"))=="SlateUI":
            return expr
        pending.extend(lib.get_inputs_for_material_expression(mat,expr))
    raise RuntimeError("Missing SlateUI texture sample")

find_slate(parent)
guide = assets.duplicate_asset(source,target)
if not guide:
    raise RuntimeError("Cannot create separate guide")
slate = find_slate(guide)
guide.set_editor_property("blend_mode",ue.BlendMode.BLEND_MASKED)
if not lib.connect_material_property(slate,"A",mask):
    raise RuntimeError("Cannot bind alpha to opacity mask")
lib.recompile_material(guide)
if not lib.get_material_property_input_node(guide,mask) or not assets.save_loaded_asset(guide,False):
    raise RuntimeError("Failed to save masked guide")
ue.log("WIRA_GUIDE_MASK_READY " + guide.get_path_name())

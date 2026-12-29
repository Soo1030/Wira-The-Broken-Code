"""Creates an original, texture-free unlit palette; never edits an existing foreign asset."""
PATH='/Game/Wira/Rooms06/M_WiraPalette'
TAG='WiraRoomsPaletteVersion'

def create():
    import unreal as u
    library=u.EditorAssetLibrary
    if library.does_asset_exist(PATH):
        material=library.load_asset(PATH)
        if not isinstance(material,u.Material) or str(library.get_metadata_tag(material,TAG))!='1':
            raise RuntimeError(PATH+' already exists but is not the Rooms06 palette. Rename your asset in Content Browser first.')
        return material
    material=u.AssetToolsHelpers.get_asset_tools().create_asset('M_WiraPalette','/Game/Wira/Rooms06',u.Material,u.MaterialFactoryNew())
    if not material:raise RuntimeError('Could not create room palette')
    try:
        material.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        lib=u.MaterialEditingLibrary
        tint=lib.create_material_expression(material,u.MaterialExpressionVectorParameter,-600,0)
        tint.set_editor_property('parameter_name','Tint')
        tint.set_editor_property('default_value',u.LinearColor(.02,.04,.075,1))
        # Compensate exposure so a night-city exposure does not bleach the room.
        eye=lib.create_material_expression(material,u.MaterialExpressionEyeAdaptation,-600,200)
        maximum=lib.create_material_expression(material,u.MaterialExpressionMax,-400,200)
        maximum.set_editor_property('const_b',.0001)
        divide=lib.create_material_expression(material,u.MaterialExpressionDivide,-200,0)
        for a,out,b,port in ((eye,'',maximum,'A'),(tint,'',divide,'A'),(maximum,'',divide,'B')):
            if not lib.connect_material_expressions(a,out,b,port):raise RuntimeError('Palette node connection failed: '+port)
        if not lib.connect_material_property(divide,'',u.MaterialProperty.MP_EMISSIVE_COLOR):raise RuntimeError('Palette output connection failed')
        lib.recompile_material(material)
        library.set_metadata_tag(material,TAG,'1')
        if not library.save_loaded_asset(material):raise RuntimeError('Palette save failed')
    except Exception:
        # Only the asset created by this invocation is removed on failure.
        library.delete_asset(PATH)
        raise
    return material

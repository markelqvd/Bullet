import unreal

RUTA = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter_Antiguo"

registro = unreal.AssetRegistryHelpers.get_asset_registry()
opciones = unreal.AssetRegistryDependencyOptions()
unreal.log("[Antiguo] lo usan: %s" % registro.get_referencers(RUTA, opciones))

bp = unreal.load_asset(RUTA)
clase = unreal.load_class(None, RUTA + ".BP_ThirdPersonCharacter_Antiguo_C")
antes = unreal.get_default_object(clase)
unreal.log("[Antiguo] es Character antes: %s" % isinstance(antes, unreal.Character))

if not isinstance(antes, unreal.Character):
    unreal.BlueprintEditorLibrary.reparent_blueprint(bp, unreal.Character)

unreal.log("[Antiguo] compilando")
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.log("[Antiguo] compilado")
clase = unreal.load_class(None, RUTA + ".BP_ThirdPersonCharacter_Antiguo_C")
ahora = unreal.get_default_object(clase)
unreal.log("[Antiguo] es Character ahora: %s" % isinstance(ahora, unreal.Character))
unreal.log("[Antiguo] guardado: %s" % unreal.EditorAssetLibrary.save_asset(RUTA, False))

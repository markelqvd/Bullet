import os
import unreal

MAPAS = ["Menu", "Lvl_Selector", "Level1", "Level2", "Level3"]
CARPETA = "C:/Users/IkerDuqueDelgado/Bullet/Build"

os.makedirs(CARPETA, exist_ok=True)
unreal.log("[Build] carpeta lista: " + CARPETA)

for m in MAPAS:
    unreal.log("[Build] %s existe: %s" % (m, unreal.EditorAssetLibrary.does_asset_exist("/Game/Scenes/" + m)))

clase = unreal.load_class(None, "/Script/DeveloperToolSettings.ProjectPackagingSettings")
ajustes = unreal.get_default_object(clase)
rutas = []
for m in MAPAS:
    f = unreal.FilePath()
    f.set_editor_property("file_path", "/Game/Scenes/" + m)
    rutas.append(f)
ajustes.set_editor_property("maps_to_cook", rutas)
unreal.log("[Build] mapas en memoria: %s" % [
    f.get_editor_property("file_path") for f in ajustes.get_editor_property("maps_to_cook")])

sucios = unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
sucios2 = unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
unreal.log("[Build] sin guardar: %s" % [p.get_name() for p in list(sucios) + list(sucios2)])

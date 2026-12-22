import unreal

CENTRO = unreal.Vector(3132.0, 1700.0, 40.0)
RADIO_ZONA_INTERIOR = 750.0
RADIO_ZONA_EXTERIOR = 1150.0
DISTANCIA_CAMARA = 200.0

ENEMIGO_BP = "/Game/ThirdPerson/BP_EnemigoPatrulla.BP_EnemigoPatrulla_C"
CILINDRO = "/Engine/BasicShapes/Cylinder.Cylinder"
MAT_INTERIOR = "/Game/LevelPrototyping/Materials/ZonaInterior.ZonaInterior"
MAT_EXTERIOR = "/Game/LevelPrototyping/Materials/ZonaExterior.ZonaExterior"
CAJA = "/Game/Arte/Enviroment/Assets_Allen/Caja/Prop_Caja_01.Prop_Caja_01"
CAJA_BAJA = "/Game/Arte/Enviroment/Assets_Allen/Caja/Prop_Caja_02_Low.Prop_Caja_02_Low"
PIEDRA = "/Game/Arte/Enviroment/Assets_Allen/Prop_Piedra_01.Prop_Piedra_01"

ENEMIGOS = [
    {"pos": (3132, 1700), "patrulla": None},
    {"pos": (2682, 2050), "patrulla": [(2682, 2050), (3582, 2050)]},
    {"pos": (3532, 1300), "patrulla": None},
    {"pos": (2432, -1100), "patrulla": None},
    {"pos": (4300, -1700), "patrulla": None},
    {"pos": (4232, 3450), "patrulla": None},
]

COBERTURAS = [
    (CAJA, 110, (3282, 1550), 0),
    (CAJA, 110, (3432, 1550), 0),
    (CAJA, 110, (3357, 1550), 1),
    (PIEDRA, 120, (2832, 1550), 0),
    (CAJA_BAJA, 70, (2982, 2300), 0),
    (CAJA, 110, (2432, -700), 0),
    (CAJA, 110, (2582, -700), 0),
]

BORRAR = ("Enemigo_", "Patrulla_", "Cobertura_", "Inicio_Jugador", "Zona_", "Camara_Arena")

actores = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
niveles = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def log(texto):
    unreal.log("[ArenaLevel3] " + texto)


def colocar_malla(ruta, altura, x, y, z_suelo, etiqueta, rotacion):
    malla = unreal.load_asset(ruta)
    if not malla:
        log("No se encuentra " + ruta)
        return None
    limites = malla.get_bounds()
    escala = altura / max(limites.box_extent.z * 2.0, 1.0)
    base = (limites.origin.z - limites.box_extent.z) * escala
    actor = actores.spawn_actor_from_object(
        malla, unreal.Vector(x, y, z_suelo - base), unreal.Rotator(roll=0.0, pitch=0.0, yaw=rotacion))
    if actor:
        actor.set_actor_scale3d(unreal.Vector(escala, escala, escala))
        actor.set_actor_label(etiqueta)
        actor.set_folder_path("Nivel/Coberturas")
    return actor


def crear_zona(etiqueta, radio, z, ruta_material):
    cilindro = unreal.load_asset(CILINDRO)
    material = unreal.load_asset(ruta_material)
    zona = actores.spawn_actor_from_object(cilindro, unreal.Vector(CENTRO.x, CENTRO.y, z), unreal.Rotator())
    zona.set_actor_scale3d(unreal.Vector(radio / 50.0, radio / 50.0, 0.02))
    componente = zona.static_mesh_component
    componente.set_material(0, material)
    componente.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    zona.set_actor_label(etiqueta)
    zona.set_folder_path("Nivel/Arena")


def main():
    mundo = editor.get_editor_world()
    if mundo.get_name() != "Level3":
        unreal.log_error("[ArenaLevel3] Abre Level3 antes de ejecutar este script")
        return

    for actor in actores.get_all_level_actors():
        if actor.get_actor_label().startswith(BORRAR):
            actores.destroy_actor(actor)

    crear_zona("Zona_Exterior", RADIO_ZONA_EXTERIOR, CENTRO.z + 1.0, MAT_EXTERIOR)
    crear_zona("Zona_Interior", RADIO_ZONA_INTERIOR, CENTRO.z + 2.0, MAT_INTERIOR)

    camara = actores.spawn_actor_from_class(unreal.CamaraArena, unreal.Vector(CENTRO.x, CENTRO.y, CENTRO.z + 3.0), unreal.Rotator())
    camara.set_actor_label("Camara_Arena")
    camara.set_folder_path("Nivel/Arena")
    try:
        camara.set_editor_property("radio_interior", RADIO_ZONA_INTERIOR + 40.0)
        camara.set_editor_property("radio_exterior", RADIO_ZONA_EXTERIOR - 40.0)
        camara.set_editor_property("distancia_detras", DISTANCIA_CAMARA)
    except Exception as error:
        log("No se pudieron poner los radios: " + str(error))

    inicio = actores.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(CENTRO.x, CENTRO.y - (RADIO_ZONA_INTERIOR + RADIO_ZONA_EXTERIOR) / 2.0, CENTRO.z + 100.0),
        unreal.Rotator(roll=0.0, pitch=0.0, yaw=90.0))
    inicio.set_actor_label("Inicio_Jugador")
    inicio.set_folder_path("Nivel")

    clase_enemigo = unreal.load_class(None, ENEMIGO_BP)
    for indice, datos in enumerate(ENEMIGOS, start=1):
        x, y = datos["pos"]
        enemigo = actores.spawn_actor_from_class(
            clase_enemigo, unreal.Vector(x, y, CENTRO.z + 100.0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=-90.0))
        if not enemigo:
            continue
        enemigo.set_actor_label("Enemigo_%02d" % indice)
        enemigo.set_folder_path("Nivel/Enemigos")
        if datos["patrulla"]:
            puntos = []
            for numero, (px, py) in enumerate(datos["patrulla"], start=1):
                punto = actores.spawn_actor_from_class(
                    unreal.TargetPoint, unreal.Vector(px, py, CENTRO.z + 20.0), unreal.Rotator())
                punto.set_actor_label("Patrulla_%02d_%d" % (indice, numero))
                punto.set_folder_path("Nivel/Patrulla")
                puntos.append(punto)
            enemigo.set_editor_property("puntos_de_patrulla", puntos)

    for numero, (ruta, altura, (x, y), piso) in enumerate(COBERTURAS, start=1):
        colocar_malla(ruta, altura, x, y, CENTRO.z + piso * altura, "Cobertura_%02d" % numero, (numero * 37) % 360)

    unreal.SystemLibrary.execute_console_command(mundo, "RebuildNavigation")
    niveles.save_current_level()
    log("Arena creada y nivel guardado")


main()

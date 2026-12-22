import unreal

ORIGEN = "/Game/Arte/Enviroment/Level/Blocking_Escenario_Zikina"
DESTINO = "/Game/Scenes/Level3"
SOBRESCRIBIR = False

ENEMIGO_BP = "/Game/ThirdPerson/BP_EnemigoPatrulla.BP_EnemigoPatrulla_C"

CAJA = "/Game/Arte/Enviroment/Assets_Allen/Caja/Prop_Caja_01.Prop_Caja_01"
CAJA_BAJA = "/Game/Arte/Enviroment/Assets_Allen/Caja/Prop_Caja_02_Low.Prop_Caja_02_Low"
PIEDRA = "/Game/Arte/Enviroment/Assets_Allen/Prop_Piedra_01.Prop_Piedra_01"
ARBOL = "/Game/Arte/Enviroment/Assets_Allen/Props_Arbol_01.Props_Arbol_01"
ARBUSTO = "/Game/Arte/Enviroment/Plantas_Vegetacion/SM_Arbusto1.SM_Arbusto1"
HIERBAJO = "/Game/Arte/Enviroment/Plantas_Vegetacion/SM_Hierbajo.SM_Hierbajo"
HOJAS = "/Game/Arte/Enviroment/Plantas_Vegetacion/SM_Hojas1.SM_Hojas1"

SUELO_NAVE_RESPALDO = (unreal.Vector(3132.0, -926.0, 20.0), unreal.Vector(1505.0, 4687.0, 20.0))

JUGADOR = (0, -4561)

ENEMIGOS = [
    {"pos": (-700, -2761), "patrulla": None},
    {"pos": (800, -1361), "patrulla": None},
    {"pos": (-900, 239), "patrulla": [(-900, -261), (-900, 939)]},
    {"pos": (300, 2139), "patrulla": None},
    {"pos": (-600, 3039), "patrulla": [(-1100, 3039), (0, 3039)]},
    {"pos": (1000, 3139), "patrulla": None},
]

COBERTURAS_INTERIOR = [
    (CAJA, 110, (650, -1911), 0),
    (CAJA, 110, (800, -1911), 0),
    (CAJA, 110, (950, -1911), 0),
    (CAJA, 110, (800, -1911), 1),
    (CAJA_BAJA, 70, (-500, -2361), 0),
    (PIEDRA, 120, (-300, -561), 0),
    (CAJA, 110, (-900, 1339), 0),
    (CAJA, 110, (-750, 1339), 0),
    (CAJA_BAJA, 70, (-1150, -3961), 0),
    (CAJA_BAJA, 70, (1150, -3761), 0),
    (PIEDRA, 90, (400, 2639), 0),
]

DECORACION_EXTERIOR = [
    (ARBOL, 650, (-2300, -6461)),
    (ARBOL, 600, (2400, -6861)),
    (ARBUSTO, 120, (-900, -6261)),
    (ARBUSTO, 120, (900, -6261)),
    (HOJAS, 80, (-1200, -6461)),
    (HOJAS, 80, (1200, -6511)),
    (HIERBAJO, 45, (-700, -6511)),
    (HIERBAJO, 45, (700, -6561)),
]

LUCES_Y = [-4061, -2061, -61, 1939, 3439]


actores = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
niveles = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
recursos = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def log(texto):
    unreal.log("[NivelPresentacion] " + texto)


def preparar_mapa():
    if recursos.does_asset_exist(DESTINO):
        if not SOBRESCRIBIR:
            unreal.log_error("[NivelPresentacion] Ya existe " + DESTINO + ". Borralo o pon SOBRESCRIBIR = True.")
            return False
        recursos.delete_asset(DESTINO)

    if not niveles.load_level(ORIGEN):
        unreal.log_error("[NivelPresentacion] No se pudo abrir " + ORIGEN)
        return False

    if not unreal.EditorLoadingAndSavingUtils.save_map(editor.get_editor_world(), DESTINO):
        unreal.log_error("[NivelPresentacion] No se pudo guardar como " + DESTINO)
        return False

    if not niveles.load_level(DESTINO):
        unreal.log_error("[NivelPresentacion] No se pudo abrir " + DESTINO)
        return False

    log("Copia guardada y abierta: " + DESTINO)
    return True


def nombre_malla(actor):
    if not isinstance(actor, unreal.StaticMeshActor):
        return ""
    malla = actor.static_mesh_component.static_mesh
    return malla.get_name() if malla else ""


def limites_nave():
    for actor in actores.get_all_level_actors():
        if nombre_malla(actor).lower() == "suelo_planta_baja":
            origen, extension = actor.get_actor_bounds(False)
            log("Suelo de la nave encontrado: " + actor.get_actor_label())
            return origen, extension
    log("No se encontro Suelo_PLanta_baja, uso medidas guardadas")
    return SUELO_NAVE_RESPALDO


def suelo_en(x, y, por_defecto):
    mundo = editor.get_editor_world()
    try:
        resultado = unreal.SystemLibrary.line_trace_single(
            mundo, unreal.Vector(x, y, 5000.0), unreal.Vector(x, y, -5000.0),
            unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
        impacto = resultado[1] if isinstance(resultado, tuple) else resultado
        if impacto is None:
            return por_defecto
        return impacto.to_tuple()[4].z
    except Exception as error:
        log("No se pudo medir el suelo (" + str(error) + ")")
        return por_defecto


def colocar_malla(ruta, altura, x, y, z_suelo, carpeta, etiqueta, rotacion=0.0):
    malla = unreal.load_asset(ruta)
    if not malla:
        log("No se encuentra " + ruta)
        return None

    limites = malla.get_bounds()
    alto_malla = max(limites.box_extent.z * 2.0, 1.0)
    escala = altura / alto_malla
    base = (limites.origin.z - limites.box_extent.z) * escala

    actor = actores.spawn_actor_from_object(
        malla, unreal.Vector(x, y, z_suelo - base), unreal.Rotator(roll=0.0, pitch=0.0, yaw=rotacion))
    if actor:
        actor.set_actor_scale3d(unreal.Vector(escala, escala, escala))
        actor.set_actor_label(etiqueta)
        actor.set_folder_path(carpeta)
    return actor


def borrar_player_starts():
    for actor in actores.get_all_level_actors():
        if isinstance(actor, unreal.PlayerStart):
            actores.destroy_actor(actor)


def crear_nivel():
    if not preparar_mapa():
        return

    origen, extension = limites_nave()
    cx, cy = origen.x, origen.y
    z_suelo = origen.z + extension.z
    log("Centro de la nave (%.0f, %.0f), suelo a Z=%.0f" % (cx, cy, z_suelo))

    borrar_player_starts()
    inicio = actores.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(cx + JUGADOR[0], JUGADOR[1], z_suelo + 100.0),
        unreal.Rotator(roll=0.0, pitch=0.0, yaw=90.0))
    inicio.set_actor_label("Inicio_Jugador")
    inicio.set_folder_path("Nivel")

    clase_enemigo = unreal.load_class(None, ENEMIGO_BP)
    if not clase_enemigo:
        unreal.log_warning("[NivelPresentacion] No se encontro BP_EnemigoPatrulla, uso la clase C++")
        clase_enemigo = unreal.EnemigoPatrulla

    for indice, datos in enumerate(ENEMIGOS, start=1):
        x, y = datos["pos"]
        enemigo = actores.spawn_actor_from_class(
            clase_enemigo, unreal.Vector(cx + x, y, z_suelo + 100.0),
            unreal.Rotator(roll=0.0, pitch=0.0, yaw=-90.0))
        if not enemigo:
            continue
        enemigo.set_actor_label("Enemigo_%02d" % indice)
        enemigo.set_folder_path("Nivel/Enemigos")

        if datos["patrulla"]:
            puntos = []
            for numero, (px, py) in enumerate(datos["patrulla"], start=1):
                punto = actores.spawn_actor_from_class(
                    unreal.TargetPoint, unreal.Vector(cx + px, py, z_suelo + 20.0), unreal.Rotator())
                punto.set_actor_label("Patrulla_%02d_%d" % (indice, numero))
                punto.set_folder_path("Nivel/Patrulla")
                puntos.append(punto)
            try:
                enemigo.set_editor_property("puntos_de_patrulla", puntos)
            except Exception:
                enemigo.set_editor_property("PuntosDePatrulla", puntos)

    for numero, (ruta, altura, (x, y), piso) in enumerate(COBERTURAS_INTERIOR, start=1):
        colocar_malla(ruta, altura, cx + x, y, z_suelo + piso * altura,
                      "Nivel/Coberturas", "Cobertura_%02d" % numero, rotacion=(numero * 37) % 360)

    for numero, (ruta, altura, (x, y)) in enumerate(DECORACION_EXTERIOR, start=1):
        z = suelo_en(cx + x, y, 0.0)
        colocar_malla(ruta, altura, cx + x, y, z, "Nivel/Decoracion", "Decoracion_%02d" % numero,
                      rotacion=(numero * 53) % 360)

    for numero, y in enumerate(LUCES_Y, start=1):
        luz = actores.spawn_actor_from_class(
            unreal.PointLight, unreal.Vector(cx, y, z_suelo + 1000.0), unreal.Rotator())
        if not luz:
            continue
        luz.set_actor_label("Luz_Nave_%02d" % numero)
        luz.set_folder_path("Nivel/Luces")
        componente = luz.point_light_component
        componente.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
        componente.set_editor_property("intensity", 30000.0)
        componente.set_editor_property("attenuation_radius", 3500.0)

    volumen = actores.spawn_actor_from_class(
        unreal.NavMeshBoundsVolume, unreal.Vector(cx, cy, z_suelo + 200.0), unreal.Rotator())
    if volumen:
        volumen.set_actor_scale3d(unreal.Vector(extension.x / 100.0 + 1.0, extension.y / 100.0 + 1.0, 4.0))
        volumen.set_actor_label("NavMesh_Nave")
        volumen.set_folder_path("Nivel")

    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(), "RebuildNavigation")

    if editor.get_editor_world().get_name() != DESTINO.split("/")[-1]:
        unreal.log_error("[NivelPresentacion] El nivel abierto no es " + DESTINO + ", no guardo")
        return

    niveles.save_current_level()
    log("Nivel creado y guardado en " + DESTINO)


crear_nivel()

import unreal

SUELO_Z = 40.0
ALTURA = 450.0
ANCHO = 280.0
GROSOR = 16.0

X_IZQ = 1850.0
X_DER = 4414.0
Y_FRENTE = -4700.0
Y_FONDO = 3540.0
CRUCES_Y = [-2200.0, 1200.0]

ENEMIGO_BP = "/Game/ThirdPerson/BP_EnemigoPatrulla.BP_EnemigoPatrulla_C"
CUBO = "/Engine/BasicShapes/Cube.Cube"
CAJA = "/Game/Arte/Enviroment/Assets_Allen/Caja/Prop_Caja_01.Prop_Caja_01"
CAJA_BAJA = "/Game/Arte/Enviroment/Assets_Allen/Caja/Prop_Caja_02_Low.Prop_Caja_02_Low"

ENEMIGOS = [
    {"pos": (3132, -3500), "patrulla": [(2700, -3500), (3700, -3500)]},
    {"pos": (3900, -2700), "patrulla": None},
    {"pos": (2450, -1100), "patrulla": [(2450, -1500), (2450, 100)]},
    {"pos": (3500, 400), "patrulla": None},
    {"pos": (2700, 2100), "patrulla": None},
    {"pos": (3500, 2700), "patrulla": [(3000, 2700), (3900, 2700)]},
]

COBERTURAS = [
    (CAJA, 110, (3000, -3000), 0),
    (CAJA, 110, (3150, -3000), 0),
    (CAJA, 110, (3075, -3000), 1),
    (CAJA_BAJA, 70, (3700, -2950), 0),
    (CAJA, 110, (2650, 700), 0),
    (CAJA, 110, (2800, 700), 0),
    (CAJA_BAJA, 70, (3350, 800), 0),
    (CAJA, 110, (3100, 2100), 0),
    (CAJA, 110, (3250, 2100), 0),
    (CAJA, 110, (3175, 2100), 1),
    (CAJA_BAJA, 70, (2500, 2500), 0),
]

BORRAR = ("Enemigo_", "Patrulla_", "Cobertura_", "Inicio_Jugador", "Zona_", "Camara_Arena", "Pasarela_")
CUBOS_GRANDES = ("Cube3", "Cube4", "Cube5", "Cube6", "Cube7", "Cube8", "Cube9", "Cube10")
MARCA_MOVIDO = "MovidoPorPasarela"

actores = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
niveles = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)

PISO = SUELO_Z + ALTURA
contador = [0]


def log(texto):
    unreal.log("[Pasarelas] " + texto)


def crear_material(nombre, color, metal, rugosidad):
    ruta = "/Game/Materiales/" + nombre
    if unreal.EditorAssetLibrary.does_asset_exist(ruta):
        mat = unreal.load_asset(ruta)
        unreal.MaterialEditingLibrary.delete_all_material_expressions(mat)
    else:
        mat = None
    lib = unreal.MaterialEditingLibrary
    if not mat:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            nombre, "/Game/Materiales", unreal.Material, unreal.MaterialFactoryNew())
    c = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(color[0], color[1], color[2], 1.0))
    lib.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    m = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 200)
    m.set_editor_property("r", metal)
    lib.connect_material_property(m, "", unreal.MaterialProperty.MP_METALLIC)
    r = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 300)
    r.set_editor_property("r", rugosidad)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(ruta)
    return mat


def bloque(tipo, x0, x1, y0, y1, z0, z1, material, modo="solido"):
    contador[0] += 1
    actor = actores.spawn_actor_from_object(
        unreal.load_asset(CUBO),
        unreal.Vector((x0 + x1) / 2.0, (y0 + y1) / 2.0, (z0 + z1) / 2.0), unreal.Rotator())
    actor.set_actor_scale3d(unreal.Vector((x1 - x0) / 100.0, (y1 - y0) / 100.0, (z1 - z0) / 100.0))
    actor.set_actor_label("Pasarela_%s_%03d" % (tipo, contador[0]))
    actor.set_folder_path("Nivel/Pasarelas/" + tipo)
    comp = actor.static_mesh_component
    if material:
        comp.set_material(0, material)
    if modo == "visual":
        comp.set_collision_profile_name("NoCollision")
    elif modo == "solo_jugador":
        # Frena al personaje, pero deja pasar la bala, el apuntado y la camara
        comp.set_collision_profile_name("Custom")
        comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        comp.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE)
        comp.set_collision_response_to_channel(
            unreal.CollisionChannel.ECC_PAWN, unreal.CollisionResponseType.ECR_BLOCK)
        comp.set_editor_property("cast_shadow", False)
        actor.set_actor_hidden_in_game(True)
        actor.set_editor_property("hidden", True)
        actor.set_is_temporarily_hidden_in_editor(True)
    return actor


def barandilla(eje, fijo, a, b, amarillo, visible=True):
    """eje 'y': tramo a lo largo de Y con X fija. eje 'x': al reves."""
    def caja(tipo, d0, d1, f, z0, z1, mat, modo):
        if eje == "y":
            bloque(tipo, fijo - f, fijo + f, d0, d1, z0, z1, mat, modo)
        else:
            bloque(tipo, d0, d1, fijo - f, fijo + f, z0, z1, mat, modo)

    caja("Limite", a, b, 4.0, PISO, PISO + 400.0, None, "solo_jugador")
    if not visible:
        return
    caja("Barandilla", a, b, 3.0, PISO + 99.0, PISO + 105.0, amarillo, "visual")
    caja("Barandilla", a, b, 2.0, PISO + 50.0, PISO + 54.0, amarillo, "visual")
    tramos = max(1, int(round((b - a) / 300.0)))
    for i in range(tramos + 1):
        d = a + (b - a) * i / tramos
        caja("Barandilla", d - 3.0, d + 3.0, 3.0, PISO, PISO + 99.0, amarillo, "visual")


def crear_pasarelas(acero, amarillo):
    m = ANCHO / 2.0
    z0, z1 = PISO - GROSOR, PISO

    for x in (X_IZQ, X_DER):
        bloque("Suelo", x - m, x + m, Y_FRENTE - m, Y_FONDO + m, z0, z1, acero)
    transversales = [Y_FRENTE] + CRUCES_Y + [Y_FONDO]
    for y in transversales:
        bloque("Suelo", X_IZQ + m, X_DER - m, y - m, y + m, z0, z1, acero)

    barandilla("y", X_IZQ - m + 5, Y_FRENTE - m, Y_FONDO + m, amarillo, False)
    barandilla("y", X_DER + m - 5, Y_FRENTE - m, Y_FONDO + m, amarillo, False)
    barandilla("x", Y_FRENTE - m + 5, X_IZQ - m, X_DER + m, amarillo, False)
    barandilla("x", Y_FONDO + m - 5, X_IZQ - m, X_DER + m, amarillo, False)

    for i in range(len(transversales) - 1):
        a, b = transversales[i] + m, transversales[i + 1] - m
        barandilla("y", X_IZQ + m - 5, a, b, amarillo)
        barandilla("y", X_DER - m + 5, a, b, amarillo)
        barandilla("x", a - 5, X_IZQ + m, X_DER - m, amarillo)
        barandilla("x", b + 5, X_IZQ + m, X_DER - m, amarillo)

    y = Y_FRENTE
    while y <= Y_FONDO + 1.0:
        for x in (X_IZQ - m + 15, X_DER + m - 15):
            bloque("Pilar", x - 12, x + 12, y - 12, y + 12, SUELO_Z, z0, acero)
        y += (Y_FONDO - Y_FRENTE) / 7.0
    centro = (X_IZQ + X_DER) / 2.0
    for y in CRUCES_Y:
        for lado in (-m + 15, m - 15):
            bloque("Pilar", centro - 12, centro + 12, y + lado - 12, y + lado + 12, SUELO_Z, z0, acero)


def colocar_malla(ruta, altura, x, y, z_suelo, etiqueta, rotacion):
    malla = unreal.load_asset(ruta)
    limites = malla.get_bounds()
    escala = altura / max(limites.box_extent.z * 2.0, 1.0)
    base = (limites.origin.z - limites.box_extent.z) * escala
    actor = actores.spawn_actor_from_object(
        malla, unreal.Vector(x, y, z_suelo - base), unreal.Rotator(roll=0.0, pitch=0.0, yaw=rotacion))
    actor.set_actor_scale3d(unreal.Vector(escala, escala, escala))
    actor.set_actor_label(etiqueta)
    actor.set_folder_path("Nivel/Coberturas")


def comprobar_disparos(mundo):
    """Lanza una esfera como la bala desde el borde de la pasarela hacia cada enemigo."""
    m = ANCHO / 2.0 - 50.0
    puestos = [((X_IZQ + X_DER) / 2.0 + dx, y + s * m)
               for y in CRUCES_Y for s in (-1, 1) for dx in (-700, 0, 700)]
    puestos += [(x, y) for x in (X_IZQ + m, X_DER - m) for y in range(-4200, 3400, 600)]
    enemigos = [a for a in actores.get_all_level_actors() if a.get_actor_label().startswith("Enemigo_")]
    for enemigo in enemigos:
        libres, estorbos = 0, {}
        for x, y in puestos:
            golpe = unreal.SystemLibrary.sphere_trace_single_by_profile(
                mundo, unreal.Vector(x, y, PISO + 165.0), enemigo.get_actor_location(), 8.0,
                "BlockAllDynamic", False, [], unreal.DrawDebugTrace.NONE, True)
            actor = None
            if golpe:
                for dato in golpe.to_tuple():
                    if isinstance(dato, unreal.Actor):
                        actor = dato
                        break
            if actor == enemigo:
                libres += 1
            else:
                n = actor.get_actor_label() if actor else "nada"
                estorbos[n] = estorbos.get(n, 0) + 1
        log("%s: tiro directo desde %d de %d puestos; estorban %s" % (
            enemigo.get_actor_label(), libres, len(puestos), estorbos))


def main():
    mundo = editor.get_editor_world()
    if mundo.get_name() != "Level3":
        unreal.log_error("[Pasarelas] Abre Level3 antes de ejecutar este script")
        return

    for actor in actores.get_all_level_actors():
        etiqueta = actor.get_actor_label()
        if etiqueta.startswith(BORRAR):
            actores.destroy_actor(actor)
        elif etiqueta in CUBOS_GRANDES and not actor.actor_has_tag(MARCA_MOVIDO):
            # Apartar los bloques grandes para que no atraviesen la pasarela derecha
            p = actor.get_actor_location()
            actor.set_actor_location(unreal.Vector(p.x - 350.0, p.y, p.z), False, False)
            actor.set_editor_property("tags", list(actor.get_editor_property("tags")) + [MARCA_MOVIDO])

    acero = crear_material("M_PasarelaAcero", (0.07, 0.08, 0.09), 0.0, 0.85)
    amarillo = crear_material("M_PasarelaBarandilla", (0.85, 0.50, 0.02), 0.1, 0.5)
    crear_pasarelas(acero, amarillo)

    inicio = actores.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector((X_IZQ + X_DER) / 2.0, Y_FRENTE, PISO + 100.0),
        unreal.Rotator(roll=0.0, pitch=0.0, yaw=90.0))
    inicio.set_actor_label("Inicio_Jugador")
    inicio.set_folder_path("Nivel")

    clase = unreal.load_class(None, ENEMIGO_BP)
    for indice, datos in enumerate(ENEMIGOS, start=1):
        x, y = datos["pos"]
        enemigo = actores.spawn_actor_from_class(
            clase, unreal.Vector(x, y, SUELO_Z + 100.0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=-90.0))
        enemigo.set_actor_label("Enemigo_%02d" % indice)
        enemigo.set_folder_path("Nivel/Enemigos")
        # Los que no patrullan llevan un unico punto en su sitio
        puntos = []
        for numero, (px, py) in enumerate(datos["patrulla"] or [datos["pos"]], start=1):
            punto = actores.spawn_actor_from_class(
                unreal.TargetPoint, unreal.Vector(px, py, SUELO_Z + 20.0), unreal.Rotator())
            punto.set_actor_label("Patrulla_%02d_%d" % (indice, numero))
            punto.set_folder_path("Nivel/Patrulla")
            puntos.append(punto)
        enemigo.set_editor_property("puntos_de_patrulla", puntos)

    for numero, (ruta, altura, (x, y), piso) in enumerate(COBERTURAS, start=1):
        colocar_malla(ruta, altura, x, y, SUELO_Z + piso * altura, "Cobertura_%02d" % numero, 0.0)

    unreal.SystemLibrary.execute_console_command(mundo, "RebuildNavigation")
    comprobar_disparos(mundo)
    guardado = niveles.save_current_level()
    log("Terminado: %d piezas, guardado=%s" % (contador[0], guardado))


main()

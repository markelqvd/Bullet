import re
import unreal

SELECTOR = "/Game/Scenes/Lvl_Selector"
RUTA_NIVEL = "/Game/Scenes/Level3.Level3"
ETIQUETA = "Enemigo3"

actores = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
niveles = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def log(texto):
    unreal.log("[Selector] " + texto)


def mostrar(titulo, lista):
    for i, e in enumerate(lista):
        a = e.get_editor_property("enemigo")
        donde = a.get_actor_location() if a else None
        log("%s %d: %s | y=%s | %s" % (
            titulo, i, a.get_actor_label() if a else None,
            round(donde.y) if donde else None, e.export_text()))


def main():
    if editor.get_editor_world().get_name() != "Lvl_Selector":
        sucios = unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
        if sucios:
            unreal.log_error("[Selector] Hay mapas sin guardar, no abro el selector: %s" % [p.get_name() for p in sucios])
            return
        niveles.load_level(SELECTOR)

    todos = actores.get_all_level_actors()
    bala = [a for a in todos if isinstance(a, unreal.BalaSelector)][0]
    enemigo = [a for a in todos if a.get_actor_label() == ETIQUETA]
    lista = list(bala.get_editor_property("enemigos"))
    mostrar("antes", lista)
    if len(enemigo) != 1:
        unreal.log_error("[Selector] Esperaba un %s y hay %d" % (ETIQUETA, len(enemigo)))
        return
    enemigo = enemigo[0]

    entrada = next((e for e in lista if e.get_editor_property("enemigo") == enemigo), None)
    if entrada is None:
        entrada = unreal.EnemigoNivel()
        entrada.set_editor_property("enemigo", enemigo)
        lista.append(entrada)

    texto = entrada.export_text()
    nuevo = 'Nivel="%s"' % RUTA_NIVEL
    if re.search(r"Nivel=[^,)]*", texto):
        texto = re.sub(r"Nivel=[^,)]*", nuevo, texto)
    else:
        texto = texto.rstrip(")") + "," + nuevo + ")"
    entrada.import_text(texto)

    bala.modify()
    bala.set_editor_property("enemigos", lista)
    final = list(bala.get_editor_property("enemigos"))
    mostrar("despues", final)

    ok = any(e.get_editor_property("enemigo") == enemigo and "Level3" in e.export_text() for e in final)
    if not ok:
        unreal.log_error("[Selector] No se ha asignado, no guardo")
        return
    log("guardado=%s" % niveles.save_current_level())


main()

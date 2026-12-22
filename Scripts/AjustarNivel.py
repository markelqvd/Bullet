import unreal

DESPLAZAMIENTO_Y = 2439.0
PREFIJOS = ("Inicio_Jugador", "Enemigo_", "Patrulla_", "Cobertura_", "Decoracion_", "Luz_Nave_")

actores = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
niveles = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

movidos = 0
for actor in actores.get_all_level_actors():
    if actor.get_actor_label().startswith(PREFIJOS):
        p = actor.get_actor_location()
        actor.set_actor_location(unreal.Vector(p.x, p.y + DESPLAZAMIENTO_Y, p.z), False, False)
        movidos += 1

niveles.save_current_level()
unreal.log("[AjustarNivel] Actores movidos: %d" % movidos)

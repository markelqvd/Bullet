import unreal

actores = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in actores.get_all_level_actors():
    if not isinstance(a, unreal.StaticMeshActor):
        continue
    malla = a.static_mesh_component.static_mesh
    if not malla:
        continue
    o, e = a.get_actor_bounds(False)
    unreal.log("[Diag] %s | %s | centro (%.0f, %.0f, %.0f) | ext (%.0f, %.0f, %.0f) | escala %s" % (
        a.get_actor_label(), malla.get_name(), o.x, o.y, o.z, e.x, e.y, e.z, a.get_actor_scale3d()))
for a in actores.get_all_level_actors():
    if isinstance(a, (unreal.Character, unreal.PlayerStart, unreal.TargetPoint, unreal.PointLight, unreal.NavMeshBoundsVolume)):
        p = a.get_actor_location()
        unreal.log("[Diag] %s | %s | (%.0f, %.0f, %.0f)" % (a.get_actor_label(), a.get_class().get_name(), p.x, p.y, p.z))

import unreal

RUTA = "/Game/Arte/UI/UI_MenuPrin"
RECTANGULOS = {
    "NewGame": (70, 408, 490, 112),
    "Options": (70, 536, 370, 108),
    "Exit": (70, 674, 220, 108),
}

bp = unreal.load_asset(RUTA)
clase = unreal.load_class(None, "/Script/Bullet.MenuArteWidget")
prefijo = "UI_MenuPrin.UI_MenuPrin:WidgetTree."
widgets = {w.get_name(): w for w in unreal.ObjectIterator(unreal.Widget) if prefijo in w.get_path_name()}
lienzo = next(w for w in widgets.values() if isinstance(w, unreal.CanvasPanel))
caja = next((w for w in widgets.values() if isinstance(w, unreal.VerticalBox)), None)
bp.modify()

sobrantes = [w for w in widgets.values() if isinstance(w, (unreal.TextBlock, unreal.VerticalBox))]
sobrantes += [w for w in widgets.values() if isinstance(w, unreal.Image)
              and w.get_editor_property("brush").get_editor_property("resource_object") is None]

for nombre, (x, y, ancho, alto) in RECTANGULOS.items():
    boton = widgets[nombre]
    boton.clear_children()
    hueco = lienzo.add_child_to_canvas(boton)
    hueco.set_anchors(unreal.Anchors(unreal.Vector2D(0, 0), unreal.Vector2D(0, 0)))
    hueco.set_position(unreal.Vector2D(x, y))
    hueco.set_size(unreal.Vector2D(ancho, alto))
    hueco.set_z_order(5)
    estilo = boton.get_editor_property("widget_style")
    for estado in ["normal", "hovered", "pressed", "disabled"]:
        pincel = estilo.get_editor_property(estado)
        pincel.set_editor_property("draw_as", unreal.SlateBrushDrawType.NO_DRAW_TYPE)
        estilo.set_editor_property(estado, pincel)
    boton.set_editor_property("widget_style", estilo)

for w in sobrantes:
    unreal.log("[Menu] quitado %s" % w.get_name())
    w.remove_from_parent()
    w.rename(outer=unreal.find_object(None, "/Engine/Transient"))

unreal.BlueprintEditorLibrary.reparent_blueprint(bp, clase)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.log("[Menu] guardado %s" % unreal.EditorAssetLibrary.save_loaded_asset(bp, False))
unreal.log("[Menu] hijos %s" % [w.get_name() for w in lienzo.get_all_children()])

"""
Generates the few binary assets PURGATORY needs, so the whole game can live in C++.
Run headless:
  UnrealEditor-Cmd.exe Purgatory.uproject -run=pythonscript -script="<abs path>/setup_assets.py"
Creates:
  /Game/Purgatory/Materials/M_Glow   (unlit opaque emissive: Color, Intensity)
  /Game/Purgatory/Materials/M_Ghost  (unlit translucent fresnel: Color, Intensity, Opacity, Rim)
  /Game/Purgatory/Input/IA_*, IMC_Purgatory
  /Game/Purgatory/Audio/A_*          (imported from <project>/Audio, made by make_audio.py)
  /Game/Purgatory/Maps/MainMenu, Purgatory (empty levels; the game mode builds each world at runtime)
  /Game/Purgatory/UI/T_TitleLogo, M_Logo  (the title wordmark from <project>/Art/TitleLogo.png)
"""
import os

import unreal

ROOT = "/Game/Purgatory"
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def fresh(name, folder, cls, factory):
    path = f"{folder}/{name}"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    asset = tools.create_asset(name, folder, cls, factory)
    if asset is None:
        raise RuntimeError(f"Failed to create {path}")
    return asset


def expr(mat, cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def vec_param(mat, name, default, x, y):
    e = expr(mat, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", default)
    return e


def scalar_param(mat, name, default, x, y):
    e = expr(mat, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", default)
    return e


def make_glow():
    folder = f"{ROOT}/Materials"
    m = fresh("M_Glow", folder, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    color = vec_param(m, "Color", unreal.LinearColor(1, 1, 1, 1), -600, 0)
    inten = scalar_param(m, "Intensity", 1.0, -600, 200)
    mul = expr(m, unreal.MaterialExpressionMultiply, -300, 100)
    mel.connect_material_expressions(color, "", mul, "A")
    mel.connect_material_expressions(inten, "", mul, "B")
    mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)


def make_ghost():
    folder = f"{ROOT}/Materials"
    m = fresh("M_Ghost", folder, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", False)

    color = vec_param(m, "Color", unreal.LinearColor(0.6, 0.8, 1.0, 1), -900, -200)
    inten = scalar_param(m, "Intensity", 2.0, -900, 0)
    opacity = scalar_param(m, "Opacity", 0.6, -900, 400)
    rim = scalar_param(m, "Rim", 1.0, -900, 250)

    fres = expr(m, unreal.MaterialExpressionFresnel, -900, 100)
    fres.set_editor_property("exponent", 2.0)
    fres.set_editor_property("base_reflect_fraction", 0.0)

    fres_add = expr(m, unreal.MaterialExpressionAdd, -650, 100)
    fres_add.set_editor_property("const_b", 0.3)
    mel.connect_material_expressions(fres, "", fres_add, "A")

    # shape = lerp(1, fresnel + 0.3, Rim)
    shape = expr(m, unreal.MaterialExpressionLinearInterpolate, -450, 150)
    shape.set_editor_property("const_a", 1.0)
    mel.connect_material_expressions(fres_add, "", shape, "B")
    mel.connect_material_expressions(rim, "", shape, "Alpha")

    ci = expr(m, unreal.MaterialExpressionMultiply, -650, -100)
    mel.connect_material_expressions(color, "", ci, "A")
    mel.connect_material_expressions(inten, "", ci, "B")
    emis = expr(m, unreal.MaterialExpressionMultiply, -250, -50)
    mel.connect_material_expressions(ci, "", emis, "A")
    mel.connect_material_expressions(shape, "", emis, "B")
    mel.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    op = expr(m, unreal.MaterialExpressionMultiply, -250, 300)
    mel.connect_material_expressions(opacity, "", op, "A")
    mel.connect_material_expressions(shape, "", op, "B")
    sat = expr(m, unreal.MaterialExpressionSaturate, -100, 300)
    mel.connect_material_expressions(op, "", sat, "")
    mel.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY)

    mel.recompile_material(m)
    eal.save_loaded_asset(m)


def key(name):
    k = unreal.Key()
    k.set_editor_property("key_name", name)
    return k


def make_input():
    folder = f"{ROOT}/Input"
    # Delete the context first: it references the actions.
    if eal.does_asset_exist(f"{folder}/IMC_Purgatory"):
        eal.delete_asset(f"{folder}/IMC_Purgatory")

    def action(name, vtype):
        ia = fresh(name, folder, unreal.InputAction, unreal.InputAction_Factory())
        ia.set_editor_property("value_type", vtype)
        # The settings menu pauses the game; the player must still be able to point, click and turn.
        ia.set_editor_property("trigger_when_paused", True)
        eal.save_loaded_asset(ia)
        return ia

    sel_r = action("IA_SelectRight", unreal.InputActionValueType.BOOLEAN)
    sel_l = action("IA_SelectLeft", unreal.InputActionValueType.BOOLEAN)
    look = action("IA_Look", unreal.InputActionValueType.AXIS2D)
    turn = action("IA_Turn", unreal.InputActionValueType.AXIS1D)
    recenter = action("IA_Recenter", unreal.InputActionValueType.BOOLEAN)
    menu = action("IA_Menu", unreal.InputActionValueType.BOOLEAN)

    imc = fresh("IMC_Purgatory", folder, unreal.InputMappingContext, unreal.InputMappingContext_Factory())
    for k in ["LeftMouseButton", "SpaceBar", "Enter", "Gamepad_FaceButton_Bottom",
              "OculusTouch_Right_Trigger_Click", "OculusTouch_Right_A_Click", "ValveIndex_Right_Trigger_Click",
              "Vive_Right_Trigger_Click", "MixedReality_Right_Trigger_Click"]:
        imc.map_key(sel_r, key(k))
    for k in ["OculusTouch_Left_Trigger_Click", "OculusTouch_Left_X_Click", "ValveIndex_Left_Trigger_Click",
              "Vive_Left_Trigger_Click", "MixedReality_Left_Trigger_Click"]:
        imc.map_key(sel_l, key(k))
    imc.map_key(look, key("Mouse2D"))
    for k in ["OculusTouch_Right_Thumbstick_X", "ValveIndex_Right_Thumbstick_X",
              "MixedReality_Right_Thumbstick_X", "Vive_Right_Trackpad_X", "Gamepad_RightX"]:
        imc.map_key(turn, key(k))
    for k in ["OculusTouch_Left_Thumbstick_Click", "OculusTouch_Right_Thumbstick_Click",
              "ValveIndex_Left_Thumbstick_Click", "ValveIndex_Right_Thumbstick_Click",
              "MixedReality_Left_Thumbstick_Click", "MixedReality_Right_Thumbstick_Click", "R"]:
        imc.map_key(recenter, key(k))
    # Settings menu: the controller menu button, or Esc / Tab / M on a keyboard.
    for k in ["OculusTouch_Left_Menu_Click", "Vive_Left_Menu_Click", "Vive_Right_Menu_Click",
              "MixedReality_Left_Menu_Click", "MixedReality_Right_Menu_Click", "ValveIndex_Left_B_Click",
              "Gamepad_Special_Right", "Escape", "Tab", "M"]:
        imc.map_key(menu, key(k))
    eal.save_loaded_asset(imc)


def make_maps():
    folder = f"{ROOT}/Maps"
    for name in ("MainMenu", "Purgatory"):
        if eal.does_asset_exist(f"{folder}/{name}"):
            unreal.log(f"Map {name} already exists, keeping it.")
            continue
        world = tools.create_asset(name, folder, unreal.World, unreal.WorldFactory())
        eal.save_loaded_asset(world)


def make_logo():
    """Import the title wordmark and build an unlit translucent material that shows it."""
    folder = f"{ROOT}/UI"
    src = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Art", "TitleLogo.png")
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", src)
    t.set_editor_property("destination_path", folder)
    t.set_editor_property("destination_name", "T_TitleLogo")
    # The classic factory: the Interchange importer pokes the Content Browser, which a headless run lacks.
    t.set_editor_property("factory", unreal.TextureFactory())
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("automated", True)
    t.set_editor_property("save", True)
    tools.import_asset_tasks([t])
    tex = unreal.load_asset(f"{folder}/T_TitleLogo")
    tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("never_stream", True)
    eal.save_loaded_asset(tex)

    m = fresh("M_Logo", folder, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    sample = expr(m, unreal.MaterialExpressionTextureSample, -600, 0)
    sample.set_editor_property("texture", tex)
    inten = expr(m, unreal.MaterialExpressionScalarParameter, -600, 250)
    inten.set_editor_property("parameter_name", "Intensity")
    inten.set_editor_property("default_value", 1.2)
    fade = expr(m, unreal.MaterialExpressionScalarParameter, -600, 350)
    fade.set_editor_property("parameter_name", "Opacity")
    fade.set_editor_property("default_value", 1.0)
    mul = expr(m, unreal.MaterialExpressionMultiply, -300, 0)
    mel.connect_material_expressions(sample, "RGB", mul, "A")
    mel.connect_material_expressions(inten, "", mul, "B")
    mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    op = expr(m, unreal.MaterialExpressionMultiply, -300, 250)
    mel.connect_material_expressions(sample, "A", op, "A")
    mel.connect_material_expressions(fade, "", op, "B")
    mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)


def make_audio():
    """Import the synthesised WAVs from <project>/Audio (written by make_audio.py)."""
    src = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Audio")
    folder = f"{ROOT}/Audio"
    tasks = []
    for f in sorted(os.listdir(src)):
        if f.lower().endswith(".wav"):
            t = unreal.AssetImportTask()
            t.set_editor_property("filename", os.path.join(src, f))
            t.set_editor_property("destination_path", folder)
            t.set_editor_property("replace_existing", True)
            t.set_editor_property("automated", True)
            t.set_editor_property("save", True)
            tasks.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    amb = unreal.load_asset(f"{folder}/A_Ambience")
    amb.set_editor_property("looping", True)
    eal.save_loaded_asset(amb)
    unreal.log(f"Imported {len(tasks)} sounds")


make_glow()
make_ghost()
make_audio()
make_input()
make_logo()
make_maps()
unreal.log("PURGATORY_SETUP_OK")

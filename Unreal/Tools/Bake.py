"""Create the few shared runtime materials and sounds with Unreal's Python commandlet."""
from pathlib import Path
import time
import unreal as ue

FOLDER = "/Game/Ruins"
source = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "Tools/Audio"
editor = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
edit = ue.MaterialEditingLibrary
mp = ue.MaterialProperty
if not editor.does_directory_exist(FOLDER):
    editor.make_directory(FOLDER)


def save(obj):
    for wait in (0, .2, .7, 1.3):
        time.sleep(wait)
        if editor.save_loaded_asset(obj, only_if_is_dirty=False):
            return
    raise RuntimeError(f"Cannot save {obj.get_path_name()}")


def sounds():
    tasks = []
    paths = sorted(source.glob("S_*.wav"))
    for path in paths:
        task = ue.AssetImportTask()
        for key, value in dict(filename=str(path), destination_path=FOLDER, automated=True,
                               save=False, replace_existing=True, replace_existing_settings=True).items():
            task.set_editor_property(key, value)
        tasks.append(task)
    if len(tasks) < 5:
        raise RuntimeError(f"Missing sounds at {source}")
    tools.import_asset_tasks(tasks)
    time.sleep(.6)
    for path in paths:
        sound = editor.load_asset(f"{FOLDER}/{path.stem}")
        sound.set_editor_property("looping", path.stem in ("S_wind", "S_air", "S_draft", "S_drizzle", "S_roof"))
        save(sound)


def material(name, emission, unlit=False, sky=False):
    path = FOLDER + "/" + name
    if editor.does_asset_exist(path):
        mat = editor.load_asset(path)
        edit.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(name, FOLDER, ue.Material, ue.MaterialFactoryNew())
    rain = name == "M_Rain"
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT if rain else ue.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT if unlit
                            else ue.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property("two_sided", unlit)
    if name in ("M_Matte", "M_Glow", "M_Soot"):
        mat.set_editor_property("used_with_instanced_static_meshes", True)
    if sky:
        mat.set_editor_property("is_sky", True)

    def expr(kind, x, y, **kwargs):
        node = edit.create_material_expression(mat, kind, x, y)
        for key, value in kwargs.items():
            node.set_editor_property(key, value)
        return node

    def output(node, prop):
        if not edit.connect_material_property(node, "", prop):
            raise RuntimeError("Could not connect " + node.get_name())

    def program(label, body, scalar=False, y=0, **inputs):
        pins = []
        for key in inputs:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        types = ue.CustomMaterialOutputType
        node = expr(ue.MaterialExpressionCustom, -650, y, description=label, code=body,
                    inputs=pins, output_type=types.CMOT_FLOAT1 if scalar else types.CMOT_FLOAT3)
        for key, src in inputs.items():
            if not edit.connect_material_expressions(src, "", node, key):
                raise RuntimeError(f"Cannot connect {name} input {key}")
        return node

    def shader(file_name):
        return (source.parent / "Shaders" / file_name).read_text(encoding="utf-8")

    vertex = expr(ue.MaterialExpressionVertexColor, -1150, -250)
    if name == "M_Masonry":
        mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        coords = expr(ue.MaterialExpressionTextureCoordinate, -1150, 160)
        depth = expr(ue.MaterialExpressionDepthFade, -1110, 395,
                     opacity_default=1., fade_distance_default=49.)
        alpha = program("Rolling mortar dust", shader("Masonry.ush"), scalar=True,
                        y=210, Paint=vertex, UV=coords, Fog=depth)
        color = program("Brick dust or incandescent gas", """
            float3 ash=lerp(float3(.035,.029,.026),float3(.298,.24,.201),Paint.b*1.6);
            float3 ember=lerp(float3(2.31,.39,.052),float3(9.3,4.4,1.06),saturate((Paint.b-.80)*5.));
            return (Paint.b>.78?ember:ash)*(.78+.28*UV.y);
            """, y=-196, Paint=vertex, UV=coords)
        output(alpha, mp.MP_OPACITY)
        output(color, mp.MP_EMISSIVE_COLOR)
        save(mat)
        return
    if rain:
        coords = expr(ue.MaterialExpressionTextureCoordinate, -1150, 180)
        clock = expr(ue.MaterialExpressionTime, -1150, 390)
        depth = expr(ue.MaterialExpressionPixelDepth, -1150, -100)
        position = program("Drift along the projected rain path", """
            float span = Flight.y;
            float speed = 4.85+frac(Flight.x*13.71)*1.5;
            float pos = frac(Seconds*speed/span+Flight.x)-.5;
            return float3(.035,.084,-1.)*pos*span*100.;
            """, y=220, Flight=coords, Seconds=clock)
        opacity = program("Taper each streak and fade close to the eye", """
            return Paint.r*smoothstep(101.,285.,Zed)*(1.-smoothstep(735.,1840.,Zed));
            """, scalar=True, y=-210, Paint=vertex, Zed=depth)
        light = expr(ue.MaterialExpressionConstant3Vector, -230, -405,
                     constant=ue.LinearColor(.36, .41, .48, 1.))
        output(position, mp.MP_WORLD_POSITION_OFFSET)
        output(opacity, mp.MP_OPACITY)
        output(light, mp.MP_EMISSIVE_COLOR)
        save(mat)
        return
    if name == "M_Soot":
        mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        # Dust volumes use the same low-poly facets as the yard. Fade out at
        # the camera and where two clouds or pieces of scenery intersect.
        depth = expr(ue.MaterialExpressionDepthFade, -310, 340,
                     opacity_default=.23, fade_distance_default=32.)
        output(depth, mp.MP_OPACITY)
    if name in ("M_Workshop", "M_Water"):
        plane = expr(ue.MaterialExpressionTextureCoordinate, -1150, -50)
        profile = expr(ue.MaterialExpressionTextureCoordinate, -1150, 150, coordinate_index=1)
        pins = dict(PlaneUV=plane, Profile=profile, Paint=vertex)
        if name == "M_Water":
            pins["Seconds"] = expr(ue.MaterialExpressionTime, -1150, 350)
            pins["EyeRay"] = expr(ue.MaterialExpressionCameraVectorWS, -1150, 500)
            output(program("Shallow rainwater", shader("Water.ush"), **pins), mp.MP_EMISSIVE_COLOR)
            save(mat)
            return
        vertex = program("Water marks and ash", shader("Workshop.ush"), **pins)
    if not unlit:
        output(vertex, mp.MP_BASE_COLOR)
        workshop = name == "M_Workshop"
        output(expr(ue.MaterialExpressionConstant, -250, 10, r=.64 if workshop else .9), mp.MP_ROUGHNESS)
        output(expr(ue.MaterialExpressionConstant, -250, 120, r=.2 if workshop else .12), mp.MP_SPECULAR)
    glow = expr(ue.MaterialExpressionMultiply, -350, -180, const_b=emission)
    if not edit.connect_material_expressions(vertex, "", glow, "A"):
        raise RuntimeError("Vertex color is missing")
    output(glow, mp.MP_EMISSIVE_COLOR)
    save(mat)


sounds()
material("M_Matte", .052)
material("M_Horizon", 1.42, unlit=True, sky=True)
material("M_Glow", 5.2, unlit=True)
material("M_Soot", .74, unlit=True)
material("M_Masonry", 1., unlit=True)
material("M_Workshop", .052)
material("M_Water", 1., unlit=True)
material("M_Rain", 1., unlit=True)
ue.log("Ruins assets are ready")

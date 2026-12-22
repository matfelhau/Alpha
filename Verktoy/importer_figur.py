"""Importerer en figur eller våpnene fra Import/ til /Game/Figur. Begge mappene ligger utenfor git.

Sett HORDE_IMPORT til aurora, lyric, juniper eller vaapen, og kjør:
UnrealEditor-Cmd.exe <Hordespill.uproject> -run=pythonscript -script="<mappe>/Verktoy/importer_figur.py"
    -unattended -nosplash -AllowCommandletRendering
FBX-filen skal ha figuren og alle animasjonene. Slett målmappen i Content/Figur før ny kjøring av en figur. Våpen som finnes, hoppes over.
"""
import glob
import os

import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ROT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KILDE = os.path.join(ROT, "Import")
GLOW_MAKS = 16.0
# Figur: målmappe, FBX, farger og hvor mye animasjonene må vris for å stå rett vei.
FIGURER = {
    "aurora": ("V3", "aurora_v3/Aurora_v3.fbx", "aurora/*_animation.png", 90.0),
    "lyric": ("Lyric", "lyric_v1/Lyric_v1.fbx", "lyric_v1/Lyric_v1_basefarge.png", 0.0),
    "juniper": ("Juniper", "juniper_v1/Juniper_v1.fbx", "juniper_v1/Juniper_v1_basefarge.png", 0.0),
}
VAAPEN = {
    "Heartbreaker": ("vaapen/heartbreaker.fbx", "vaapen/heartbreaker_base_color.png"),
    "LastHarvest": ("vaapen/last-harvest.fbx", "vaapen/last-harvest_base_color.png"),
    "FirstLight": ("vaapen/first-light.fbx", "vaapen/first-light_base_color.png"),
    "Dawnless": ("vaapen/dawnless.fbx", "vaapen/dawnless_base_color.png"),
    "GarageDays": ("vaapen/garage-days.fbx", "vaapen/garage-days_base_color.png"),
    "Wayside": ("vaapen/wayside.fbx", "vaapen/wayside_base_color.png"),
}
HVA = os.environ.get("HORDE_IMPORT", "aurora")
MAPPE = "/Game/Figur/" + ("Vaapen" if HVA == "vaapen" else FIGURER[HVA][0])


def logg(tekst):
    unreal.log("FIGUR " + str(tekst))


def feil(tekst):
    unreal.log_error("FIGUR FEILET: " + tekst)
    raise RuntimeError(tekst)


def finn(monster):
    treff = glob.glob(os.path.join(KILDE, monster))
    if len(treff) != 1:
        feil("ventet én fil som passer %s, fant %d" % (monster, len(treff)))
    return treff[0]


def importer(fil, navn, valg=None):
    oppgave = unreal.AssetImportTask()
    for felt, verdi in (("filename", fil), ("destination_path", MAPPE), ("destination_name", navn), ("automated", True),
                        ("replace_existing", True), ("save", False), ("options", valg)):
        oppgave.set_editor_property(felt, verdi)
    TOOLS.import_asset_tasks([oppgave])
    stier = [str(s) for s in oppgave.get_editor_property("imported_object_paths")]
    logg("%s -> %s" % (navn, stier))
    return [EAL.load_asset(s) for s in stier]


def fbx_valg(animasjon, skjelett=None):
    valg = unreal.FbxImportUI()
    valg.set_editor_property("automated_import_should_detect_type", False)
    valg.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION if animasjon else unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    valg.set_editor_property("import_as_skeletal", True)
    valg.set_editor_property("import_mesh", not animasjon)
    valg.set_editor_property("import_animations", animasjon)
    valg.set_editor_property("import_materials", False)
    valg.set_editor_property("import_textures", False)
    valg.set_editor_property("create_physics_asset", False)
    data = "anim_sequence_import_data" if animasjon else "skeletal_mesh_import_data"
    # Filene er lagret i centimeter.
    valg.get_editor_property(data).set_editor_property("import_uniform_scale", 1.0)
    if animasjon:
        # En vridd armatur følger med figuren, men ikke med animasjonene.
        valg.get_editor_property(data).set_editor_property("import_rotation", unreal.Rotator(roll=FIGURER[HVA][3], pitch=0, yaw=0))
    if skjelett:
        valg.set_editor_property("skeleton", skjelett)
    return valg


def lag_materiale(tekstur, navn="M_Figur"):
    """Som M_Toon, men med fargene fra teksturen. PP_Toon gjør resten."""
    sti = MAPPE + "/" + navn
    if EAL.does_asset_exist(sti):
        return EAL.load_asset(sti)
    mat = TOOLS.create_asset(navn, MAPPE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_skeletal_mesh", True)
    mat.set_editor_property("two_sided", True)

    def node(klasse, x, y, **egenskaper):
        n = MEL.create_material_expression(mat, klasse, x, y)
        for felt, verdi in egenskaper.items():
            n.set_editor_property(felt, verdi)
        return n

    bilde = node(unreal.MaterialExpressionTextureSample, -700, 0, texture=tekstur)
    blink = node(unreal.MaterialExpressionScalarParameter, -700, 300, parameter_name="Blink", default_value=0.0)
    hvit = node(unreal.MaterialExpressionConstant3Vector, -700, 450, constant=unreal.LinearColor(1, 1, 1, 1))
    bland = node(unreal.MaterialExpressionLinearInterpolate, -300, 0)
    # Teksturen er malt mørk og grå for et vanlig PBR-lys. Løftes, så fargene holder på avstand.
    klar = node(unreal.MaterialExpressionCustom, -500, 0, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inn = unreal.CustomInput()
    inn.set_editor_property("input_name", "Farge")
    klar.set_editor_property("inputs", [inn])
    klar.set_editor_property("code", "float L = dot(Farge, float3(0.2126, 0.7152, 0.0722)); return saturate(lerp(L.xxx, Farge, 1.3) * 1.4);")
    MEL.connect_material_expressions(bilde, "RGB", klar, "Farge")
    MEL.connect_material_expressions(klar, "", bland, "A")
    MEL.connect_material_expressions(hvit, "", bland, "B")
    MEL.connect_material_expressions(blink, "", bland, "Alpha")
    MEL.connect_material_property(bland, "", MP.MP_BASE_COLOR)
    # Litt selvlysende, så hun ikke gråner i skyggen og synes fra spillkameraet. Full styrke ved treffblink.
    lys = node(unreal.MaterialExpressionScalarParameter, -700, 600, parameter_name="Lys", default_value=0.5)
    maske = node(unreal.MaterialExpressionMax, -300, 200)
    MEL.connect_material_expressions(blink, "", maske, "A")
    MEL.connect_material_expressions(lys, "", maske, "B")
    MEL.connect_material_property(maske, "", MP.MP_METALLIC)
    # Roughness under 1 demper konturene i PP_Toon, ellers blir detaljene rot på avstand.
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -300, 300, r=1.0 - 0.38 / GLOW_MAKS), "", MP.MP_ROUGHNESS)
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -300, 400, r=0.0), "", MP.MP_SPECULAR)
    MEL.recompile_material(mat)
    return mat


def importer_figur():
    _, fil, farger, _ = FIGURER[HVA]
    fil = finn(fil)
    tekstur = importer(finn(farger), "T_Figur")[0]
    mesh = next(a for a in importer(fil, "Modell", fbx_valg(False)) if isinstance(a, unreal.SkeletalMesh))
    materiale = lag_materiale(tekstur)
    # Lista gir kopier, så hver plass må bygges på nytt.
    plasser = [unreal.SkeletalMaterial(material_interface=materiale, material_slot_name=p.get_editor_property("material_slot_name"))
               for p in mesh.get_editor_property("materials")]
    mesh.set_editor_property("materials", plasser)
    importer(fil, "Anim", fbx_valg(True, mesh.get_editor_property("skeleton")))
    logg("bein: %s" % [str(mesh.get_editor_property("skeleton").get_reference_pose().get_bone_names())])
    logg("høyde %.1f, punkter %d" % (mesh.get_bounds().box_extent.z * 2, unreal.EditorSkeletalMeshLibrary.get_num_verts(mesh, 0)))
    for sti in EAL.list_assets(MAPPE):
        a = EAL.load_asset(sti)
        if not isinstance(a, unreal.AnimSequence):
            continue
        logg("animasjon %s %.3f s" % (a.get_name(), a.get_play_length()))
        for tid in (0.0, a.get_play_length()):
            pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(a, tid, unreal.AnimPoseEvaluationOptions())
            punkter = [unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.WORLD).translation for b in ("Head", "LeftFoot", "RightHand")]
            logg("  %.2f s: hode, fot, hånd %s" % (tid, ["%.0f %.0f %.0f" % (p.x, p.y, p.z) for p in punkter]))


def importer_klipp(monster):
    """Nye animasjoner til en figur som alt er importert. Sett HORDE_KLIPP til FBX-filen i Import/. Klipp med samme navn byttes ut, resten av figuren røres ikke."""
    mesh = EAL.load_asset(MAPPE + "/Modell")
    if not mesh:
        feil("importer figuren først, fant ikke %s/Modell" % MAPPE)
    fil = finn(monster)
    for a in importer(fil, "Anim", fbx_valg(True, mesh.get_editor_property("skeleton"))):
        if a.get_name() == "Anim":
            # En fil med ett klipp mister navnet sitt. Juniper_Reap.fbx blir Anim_Armature_Reap.
            sti = "%s/Anim_Armature_%s" % (MAPPE, os.path.splitext(os.path.basename(fil))[0].split("_", 1)[-1])
            if EAL.does_asset_exist(sti):
                feil("%s finnes fra før, slett det først" % sti)
            EAL.rename_loaded_asset(a, sti)
        logg("klipp %s %.3f s" % (a.get_name(), a.get_play_length()))


def importer_vaapen():
    for navn, (fil, farger) in VAAPEN.items():
        if EAL.does_asset_exist(MAPPE + "/" + navn):
            continue
        valg = unreal.FbxImportUI()
        for felt, verdi in (("automated_import_should_detect_type", False), ("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH),
                            ("import_materials", False), ("import_textures", False), ("import_as_skeletal", False)):
            valg.set_editor_property(felt, verdi)
        data = valg.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes", True)
        data.set_editor_property("auto_generate_collision", False)
        materiale = lag_materiale(importer(finn(farger), "T_" + navn)[0], "M_" + navn)
        mesh = next(a for a in importer(finn(fil), navn, valg) if isinstance(a, unreal.StaticMesh))
        for plass in range(len(mesh.static_materials)):
            mesh.set_material(plass, materiale)
        b = mesh.get_bounding_box()
        logg("%s trekanter %d, fra (%.1f %.1f %.1f) til (%.1f %.1f %.1f)" % (navn, mesh.get_num_triangles(0), b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z))


unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
if HVA == "vaapen":
    importer_vaapen()
elif os.environ.get("HORDE_KLIPP"):
    importer_klipp(os.environ["HORDE_KLIPP"])
else:
    importer_figur()
EAL.save_directory(MAPPE, False, True)
logg("innhold: %s" % list(EAL.list_assets(MAPPE)))
logg("FERDIG")

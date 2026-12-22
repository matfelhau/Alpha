"""Importerer en figur eller våpnene fra Import/ til /Game/Figur. Begge mappene ligger utenfor git.

Sett HORDE_IMPORT til navnet på en figur i FIGURER, eller vaapen, og kjør:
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
# Figur: målmappe, FBX, farger, hvor mye animasjonene må vris for å stå rett vei, og maske for figur_lys.hlsl.
FIGURER = {
    "aurora": ("V9", "aurora_v9/Aurora_v9.fbx", "aurora_v9/Aurora_v9_farger.png", 90.0, "aurora_v9/Aurora_v9_maske.png"),
    "lyric": ("LyricV3", "lyric_v3/Lyric_v3.fbx", "lyric_v3/Lyric_v3_farger.png", 0.0, "lyric_v3/Lyric_v3_maske.png"),
    "juniper": ("JuniperV2", "juniper_v2/Juniper_v2.fbx", "juniper_v2/Juniper_v2_farger.png", 0.0, "juniper_v2/Juniper_v2_maske.png"),
    "tamsin": ("TamsinV5", "tamsin_v5/Tamsin_v5.fbx", "tamsin_v5/Tamsin_v5_farger.png", 0.0, "tamsin_v5/Tamsin_v5_maske.png"),
    "isolde": ("IsoldeV4", "isolde_v4/Isolde_v4.fbx", "isolde_v4/Isolde_v4_farger.png", 0.0, "isolde_v4/Isolde_v4_maske.png"),
    "sable": ("SableV5", "sable_v5/Sable_v5.fbx", "sable_v5/Sable_v5_farger.png", 0.0, "sable_v5/Sable_v5_maske.png"),
    "odette": ("Odette", "odette_v4/Odette_v4.fbx", "odette_v4/Odette_v4_farger.png", 0.0, "odette_v4/Odette_v4_maske.png"),
    "luna": ("LunaV3", "luna_v3/Luna_v3.fbx", "luna_v3/Luna_v3_farger.png", 0.0, "luna_v3/Luna_v3_maske.png"),
    "vesper": ("VesperV3", "vesper_v3/Vesper_v3.fbx", "vesper_v3/Vesper_v3_farger.png", 0.0, "vesper_v3/Vesper_v3_maske.png"),
    "clementine": ("ClementineV4", "clementine_v4/Clementine_v4.fbx", "clementine_v4/Clementine_v4_farger.png", 0.0, "clementine_v4/Clementine_v4_maske.png"),
}
# Avvik fra vanlig lys per figur. Kant er styrken på den lyse kanten mot sola; Juniper er grønn og trenger mer
# for å synes mot gresset. Flat tar kanten bort fra flater som vender opp, som hattebremmen. Glans er glansen i håret.
LYS = {"lyric": {"Glans": 0.0}, "juniper": {"Kant": 2.6, "Flat": 1.0},
       "tamsin": {"Glans": 0.0}, "isolde": {"Glans": 0.0}, "sable": {"Glans": 0.0}, "clementine": {"Glans": 0.0}, "odette": {"Glans": 0.0},
       "luna": {"Glans": 0.0}, "vesper": {"Glans": 0.0}}
# Våpen: FBX, farger, og eventuelt en maske som er hvit der våpenet gløder.
VAAPEN = {
    "Heartbreaker": ("vaapen/heartbreaker.fbx", "vaapen/heartbreaker_base_color.png"),
    "LastHarvest": ("vaapen/last-harvest.fbx", "vaapen/last-harvest_base_color.png"),
    "FirstLight": ("vaapen/first-light.fbx", "vaapen/first-light_base_color.png"),
    "Dawnless": ("vaapen/dawnless.fbx", "vaapen/dawnless_base_color.png"),
    "GarageDays": ("vaapen/garage-days.fbx", "vaapen/garage-days_base_color.png"),
    "Wayside": ("vaapen/wayside.fbx", "vaapen/wayside_base_color.png"),
    "WintersVow": ("vaapen/winters-vow.fbx", "vaapen/winters-vow_base_color.png"),
    "EmberWaltz": ("vaapen/ember-waltz.fbx", "vaapen/ember-waltz_base_color.png", "vaapen/ember-waltz_emission_mask.png"),
    "Nightshade": ("vaapen/nightshade.fbx", "vaapen/nightshade_base_color.png"),
    "SundayBest": ("vaapen/sunday-best.fbx", "vaapen/sunday-best_base_color.png"),
    "LastWord": ("vaapen/last-word.fbx", "vaapen/last-word_base_color.png"),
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
    if not animasjon and len(FIGURER[HVA]) > 4:
        # Normalene er glattet på forhånd, så skyggene ikke følger trekantene.
        valg.get_editor_property(data).set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    if animasjon:
        # En vridd armatur følger med figuren, men ikke med animasjonene.
        valg.get_editor_property(data).set_editor_property("import_rotation", unreal.Rotator(roll=FIGURER[HVA][3], pitch=0, yaw=0))
    if skjelett:
        valg.set_editor_property("skeleton", skjelett)
    return valg


def lag_materiale(tekstur, navn="M_Figur", glod=None):
    """Som M_Toon, men med fargene fra teksturen. PP_Toon gjør resten. glod er en maske, hvit der flaten gløder."""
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
    # Roughness under 1 demper konturene i PP_Toon, ellers blir detaljene rot på avstand.
    glatt = node(unreal.MaterialExpressionConstant, -300, 300, r=1.0 - 0.38 / GLOW_MAKS)
    if glod:
        # Der masken er hvit, lyser fargen helt selv, med styrke 4 av GLOW_MAKS.
        glans = node(unreal.MaterialExpressionTextureSample, -700, 750, texture=glod, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        selv = node(unreal.MaterialExpressionMax, -150, 200)
        MEL.connect_material_expressions(maske, "", selv, "A")
        MEL.connect_material_expressions(glans, "R", selv, "B")
        maske = selv
        styrke = node(unreal.MaterialExpressionLinearInterpolate, -150, 300)
        MEL.connect_material_expressions(glatt, "", styrke, "A")
        MEL.connect_material_expressions(node(unreal.MaterialExpressionConstant, -300, 350, r=1.0 - 4.0 / GLOW_MAKS), "", styrke, "B")
        MEL.connect_material_expressions(glans, "R", styrke, "Alpha")
        glatt = styrke
    MEL.connect_material_property(maske, "", MP.MP_METALLIC)
    MEL.connect_material_property(glatt, "", MP.MP_ROUGHNESS)
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant, -300, 400, r=0.0), "", MP.MP_SPECULAR)
    MEL.recompile_material(mat)
    return mat


def lag_lysmateriale(tekstur, maske):
    """Regner anime-lyset selv i figur_lys.hlsl. Metallic 1 betyr at PP_Toon bare legger på streken."""
    sti = MAPPE + "/M_Figur"
    if EAL.does_asset_exist(sti):
        return EAL.load_asset(sti)
    mat = TOOLS.create_asset("M_Figur", MAPPE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_skeletal_mesh", True)
    mat.set_editor_property("two_sided", True)

    def node(klasse, y, **egenskaper):
        n = MEL.create_material_expression(mat, klasse, -900, y)
        for felt, verdi in egenskaper.items():
            n.set_editor_property(felt, verdi)
        return n

    def skalar(navn, verdi, y):
        return node(unreal.MaterialExpressionScalarParameter, y, parameter_name=navn, default_value=verdi)

    avvik = LYS.get(HVA, {})
    # Mot sola i LandskapActor.cpp, FRotator(-46, -40, 0).
    sol = unreal.LinearColor(-0.532, 0.447, 0.719, 0.0)
    kilder = {
        "Farge": (node(unreal.MaterialExpressionTextureSample, 0, texture=tekstur), "RGB"),
        "Maske": (node(unreal.MaterialExpressionTextureSample, 250, texture=maske, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS), "RGB"),
        "N": (node(unreal.MaterialExpressionPixelNormalWS, 500), ""),
        "V": (node(unreal.MaterialExpressionCameraVectorWS, 600), ""),
        "Sol": (node(unreal.MaterialExpressionVectorParameter, 700, parameter_name="Sol", default_value=sol), ""),
        "Blink": (skalar("Blink", 0.0, 900), ""),
        "Kant": (skalar("Kant", avvik.get("Kant", 1.0), 1000), ""),
        "Metning": (skalar("Metning", 1.0, 1100), ""),
        "GlansStyrke": (skalar("Glans", avvik.get("Glans", 1.0), 1150), ""),
        "Flat": (skalar("Flat", avvik.get("Flat", 0.0), 1200), ""),
    }
    lys = node(unreal.MaterialExpressionCustom, 0, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    lys.set_editor_property("material_expression_editor_x", -500)
    innganger = []
    for navn in kilder:
        inn = unreal.CustomInput()
        inn.set_editor_property("input_name", navn)
        innganger.append(inn)
    lys.set_editor_property("inputs", innganger)
    with open(os.path.join(ROT, "Verktoy", "figur_lys.hlsl"), encoding="ascii") as f:
        lys.set_editor_property("code", f.read())
    for navn, (kilde, utgang) in kilder.items():
        if not MEL.connect_material_expressions(kilde, utgang, lys, navn):
            feil("fikk ikke koblet " + navn)
    farge = node(unreal.MaterialExpressionComponentMask, 0, r=True, g=True, b=True, a=False)
    strek = node(unreal.MaterialExpressionComponentMask, 200, r=False, g=False, b=False, a=True)
    MEL.connect_material_expressions(lys, "", farge, "")
    MEL.connect_material_expressions(lys, "", strek, "")
    MEL.connect_material_property(farge, "", MP.MP_BASE_COLOR)
    MEL.connect_material_property(strek, "", MP.MP_ROUGHNESS)
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant, 1300, r=1.0), "", MP.MP_METALLIC)
    MEL.connect_material_property(node(unreal.MaterialExpressionConstant, 1400, r=0.0), "", MP.MP_SPECULAR)
    MEL.recompile_material(mat)
    return mat


def importer_maske(monster, navn="T_Maske"):
    maske = importer(finn(monster), navn)[0]
    maske.set_editor_property("srgb", False)
    maske.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    return maske


def importer_figur():
    fil, farger = FIGURER[HVA][1:3]
    fil = finn(fil)
    tekstur = importer(finn(farger), "T_Figur")[0]
    mesh = next(a for a in importer(fil, "Modell", fbx_valg(False)) if isinstance(a, unreal.SkeletalMesh))
    materiale = lag_lysmateriale(tekstur, importer_maske(FIGURER[HVA][4])) if len(FIGURER[HVA]) > 4 else lag_materiale(tekstur)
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


def importer_nymaske(bestilling):
    """Samme figur med ny maske, i en ny mappe. Sett HORDE_NYMASKE til Mappe=fil i Import/. Skjelett, farger og klipp brukes fra den gamle mappen, som ikke røres."""
    global MAPPE
    gammel = MAPPE
    navn, monster = bestilling.split("=", 1)
    MAPPE = "/Game/Figur/" + navn
    if MAPPE == gammel or not EAL.does_asset_exist(gammel + "/Modell"):
        feil("trenger en ny mappe og en ferdig figur i %s" % gammel)
    materiale = lag_lysmateriale(EAL.load_asset(gammel + "/T_Figur"), importer_maske(monster))
    mesh = EAL.load_asset(MAPPE + "/Modell") or EAL.duplicate_asset(gammel + "/Modell", MAPPE + "/Modell")
    mesh.set_editor_property("materials", [unreal.SkeletalMaterial(material_interface=materiale, material_slot_name=p.get_editor_property("material_slot_name"))
                                           for p in mesh.get_editor_property("materials")])
    logg("%s har skjelettet %s" % (MAPPE, mesh.get_editor_property("skeleton").get_path_name()))


def importer_vaapen():
    for navn, (fil, farger, *glod) in VAAPEN.items():
        if EAL.does_asset_exist(MAPPE + "/" + navn):
            continue
        valg = unreal.FbxImportUI()
        for felt, verdi in (("automated_import_should_detect_type", False), ("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH),
                            ("import_materials", False), ("import_textures", False), ("import_as_skeletal", False)):
            valg.set_editor_property(felt, verdi)
        data = valg.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes", True)
        data.set_editor_property("auto_generate_collision", False)
        maske = importer_maske(glod[0], "T_%s_Glod" % navn) if glod else None
        materiale = lag_materiale(importer(finn(farger), "T_" + navn)[0], "M_" + navn, maske)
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
elif os.environ.get("HORDE_NYMASKE"):
    importer_nymaske(os.environ["HORDE_NYMASKE"])
else:
    importer_figur()
EAL.save_directory(MAPPE, False, True)
logg("innhold: %s" % list(EAL.list_assets(MAPPE)))
logg("FERDIG")

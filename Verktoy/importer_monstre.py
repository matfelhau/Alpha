"""Importerer monstre og bosser fra Import/monstre/ til /Game/Monstre/<Navn>/SM_<Navn>. Begge mappene ligger utenfor git.

UnrealEditor-Cmd.exe <Hordespill.uproject> -run=pythonscript -script="<mappe>/Verktoy/importer_monstre.py"
    -unattended -nosplash -AllowCommandletRendering
Hver modell er <Navn>.fbx og <Navn>.png, laget i Blender. Alfa i bildet sier hva som lyser: 1 lyser, 0.2 lyser ikke. Skriptet snur den mot +X, setter den på Z = 0 og gir den riktig størrelse. Sett HORDE_MONSTRE til navn med
komma imellom for å ta bare noen. Finnes en modell, bruker spillet den i stedet for grunnformene.
"""
import os

import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
KILDE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Import", "monstre")
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
# Hvor sterkt det lyser der alfa i teksturen er 1.
LYSER = {"Gloamling": 1.6, "Skitter": 1.8, "Thornback": 2.2, "Lancer": 2.5, "Lampwisp": 3.5, "Bellwether": 3.0, "MotherLantern": 2.5}
MASKE = "saturate((A - 0.2) * 1.25)"
# Høyere tall gjør det som bare delvis lyser, svakere. På Lampwisp har lykten alfa 1 og får glød rundt seg, mens øynene og fôret i kappen
# (alfa 0.84) holder seg under grensen for bloom, som er 1.
KURVE = {"Lampwisp": 6.0}

# Lyser bare når spillet ber om det, i tillegg til LYSER. Hos The Bellwether er det bjella og alt annet gull, mens den sikter.
VARSEL = {"Bellwether": "saturate((T.r - 0.06) * 14.0) * saturate((T.g - T.b * 1.6) * 25.0)"}
# Fargen det lyser i da. Bjella er mørk bronse og blir aldri lys av seg selv.
VARSELFARGE = {"Bellwether": "float3(1.0, 0.45, 0.05)"}
# Lengden i spillet, i cm. De ser mot +Y når de er importert. Gjelder nyeste utgave: andre av bossene og Lancer, tredje av Thornback og femte av Lampwisp. Kroppen er like stor som før.
LENGDE = {"Gloamling": 86.0, "Skitter": 88.0, "Thornback": 231.0, "Lancer": 333.0, "Lampwisp": 106.2, "Bellwether": 479.0}
# Mother Lantern er flat med utslåtte vinger, så hun måles på tvers.
BREDDE = {"MotherLantern": 580.0}
# Hvor midten av hele modellen skal stå, i cm fram og mot høyre. Ellers står den i midten av fienden. Kroken på Lampwisp stikker ut bak til
# siden, og kroppen skal stå der treffområdet er.
MIDT = {"Lampwisp": (-4.6, -2.3)}
# Først importeres de bare for å måles.
MAALESKALA = 100.0


def logg(tekst):
    unreal.log("MONSTRE " + str(tekst))


def feil(tekst):
    unreal.log_error("MONSTRE FEILET: " + tekst)
    raise RuntimeError(tekst)


def importer(fil, mappe, navn, valg=None):
    oppgave = unreal.AssetImportTask()
    for felt, verdi in (("filename", fil), ("destination_path", mappe), ("destination_name", navn), ("automated", True),
                        ("replace_existing", True), ("save", False), ("options", valg)):
        oppgave.set_editor_property(felt, verdi)
    TOOLS.import_asset_tasks([oppgave])
    return [EAL.load_asset(str(s)) for s in oppgave.get_editor_property("imported_object_paths")]


def lag_materiale(mappe, navn, tekstur):
    """Leser de samme fem tallene per instans som M_ToonInstanced. Hvit farge betyr uendret tekstur."""
    sti = "%s/M_%s" % (mappe, navn)
    if EAL.does_asset_exist(sti):
        EAL.delete_asset(sti)
    mat = TOOLS.create_asset("M_" + navn, mappe, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mat.set_editor_property("two_sided", True)

    def custom(kode, utype, innganger, y):
        n = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -350, y)
        liste = []
        for felt in innganger:
            inn = unreal.CustomInput()
            inn.set_editor_property("input_name", felt)
            liste.append(inn)
        n.set_editor_property("output_type", utype)
        n.set_editor_property("inputs", liste)
        n.set_editor_property("code", kode)
        for felt, (fra, utgang) in innganger.items():
            if not MEL.connect_material_expressions(fra, utgang, n, felt):
                feil("kobling til %s feilet" % felt)
        return n

    bilde = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -1000, 0)
    bilde.set_editor_property("texture", tekstur)
    alt = {"T": (bilde, "RGB"), "A": (bilde, "A")}
    for i, felt in enumerate(("R", "G", "B", "Blink", "Glow")):
        data = MEL.create_material_expression(mat, unreal.MaterialExpressionPerInstanceCustomData, -1000, 300 + i * 120)
        data.set_editor_property("data_index", i)
        data.set_editor_property("const_default_value", 1.0 if i < 3 else 0.0)
        alt[felt] = (data, "")
    maske, styrke = MASKE, LYSER[navn]
    kurve = "pow(M, %.1f)" % KURVE[navn] if navn in KURVE else "M"
    varsel = "max(M, 0.35 * saturate(Glow * 2.5) * %s)" % VARSEL[navn] if navn in VARSEL else "M"
    # Elementfargen legges på kroppen. Elfenben og det som lyser, beholder sin egen farge, og det som lyser, blinker ikke.
    gull = "C = lerp(C, %s, saturate(Glow * 2.5) * %s);\n" % (VARSELFARGE[navn], VARSEL[navn]) if navn in VARSEL else ""
    farge = custom("float M = %s;\n"
                   "float L = dot(T, float3(0.2126, 0.7152, 0.0722));\n"
                   "float3 C = T;\n"
                   "%s"
                   "float3 E = float3(R, G, B);\n"
                   "float Lav = min(R, min(G, B));\n"
                   "float Hoy = max(R, max(G, B));\n"
                   "float Farget = saturate((1.0 - Lav) * 1.5) * (1.0 - saturate((L - 0.3) * 5.0)) * (1.0 - M);\n"
                   "float3 Element = saturate((E - Lav * (Hoy - Lav) / max(Hoy, 0.01)) * (0.4 + 6.0 * L));\n"
                   "return lerp(lerp(C, Element, Farget * 0.7), 1.0.xxx, saturate(Blink) * (1.0 - M));" % (maske, gull), F3,
                   {k: alt[k] for k in ("T", "A", "R", "G", "B", "Blink", "Glow")}, 0)
    lys = custom("float M = %s;\nM = %s;\nreturn saturate(max(0.35, max(max(M, Glow * 0.5), saturate(Blink))));" % (maske, varsel), F1,
                 {k: alt[k] for k in ("T", "A", "Glow", "Blink")}, 250)
    ru = custom("float M = %s;\nM = %s;\nreturn 1.0 - saturate(max(0.38, max(%s * %.1f * (1.0 + 3.0 * Glow), Glow)) / 16.0);" % (maske, varsel, kurve, styrke), F1,
                {k: alt[k] for k in ("T", "A", "Glow")}, 500)
    null = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -350, 750)
    for fra, til in ((farge, MP.MP_BASE_COLOR), (lys, MP.MP_METALLIC), (ru, MP.MP_ROUGHNESS), (null, MP.MP_SPECULAR)):
        if not MEL.connect_material_property(fra, "", til):
            feil("kobling til %s feilet" % til)
    feilmeldinger = MEL.recompile_material(mat)
    if feilmeldinger:
        feil("M_%s kompilerer ikke: %s" % (navn, feilmeldinger))
    return mat


def importer_monster(navn):
    mappe = "/Game/Monstre/" + navn
    valg = unreal.FbxImportUI()
    for felt, verdi in (("automated_import_should_detect_type", False), ("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH),
                        ("import_materials", False), ("import_textures", False), ("import_as_skeletal", False)):
        valg.set_editor_property(felt, verdi)
    data = valg.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    tekstur = importer(os.path.join(KILDE, navn + ".png"), mappe, "T_" + navn)[0]
    # Fargene ligger i striper side om side. Mipmaps ville blandet dem på små flater.
    tekstur.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    materiale = lag_materiale(mappe, navn, tekstur)

    def hent(vinkel, skala, flytt):
        # Importeres filen oppå en som finnes, beholder Unreal de gamle innstillingene.
        if EAL.does_asset_exist("%s/SM_%s" % (mappe, navn)):
            EAL.delete_asset("%s/SM_%s" % (mappe, navn))
        data.set_editor_property("import_rotation", unreal.Rotator(roll=0, pitch=0, yaw=vinkel))
        data.set_editor_property("import_uniform_scale", skala)
        data.set_editor_property("import_translation", flytt)
        mesh = next((a for a in importer(os.path.join(KILDE, navn + ".fbx"), mappe, "SM_" + navn, valg) if isinstance(a, unreal.StaticMesh)), None)
        if not mesh:
            feil("fikk ingen modell av " + navn)
        return mesh, mesh.get_bounding_box()

    # Første gang bare for å måle, så målene ikke må føres inn for hånd.
    _, b = hent(-90.0, MAALESKALA, unreal.Vector(0, 0, 0))
    logg("%s målt i skala %.0f: fra (%.1f %.1f %.1f) til (%.1f %.1f %.1f)" % (navn, MAALESKALA, b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z))
    def maal(b):
        return b.max.y - b.min.y if navn in BREDDE else b.max.x - b.min.x

    maalet = BREDDE.get(navn) or LENGDE[navn]
    andel = maalet / maal(b)
    skala = MAALESKALA * andel
    fram, side = MIDT.get(navn, (0.0, 0.0))
    flytt = unreal.Vector(fram - (b.min.x + b.max.x) / 2 * andel, side - (b.min.y + b.max.y) / 2 * andel, -b.min.z * andel)
    mesh, b = hent(-90.0, skala, flytt)
    if abs(b.min.z) > 1.0 or abs(maal(b) - maalet) > 1.0:
        feil("%s står feil: fra (%.0f %.0f %.0f) til (%.0f %.0f %.0f)" % (navn, b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z))
    for plass in range(len(mesh.static_materials)):
        mesh.set_material(plass, materiale)
    # Bildet til skjermene når bossen kommer og en fiende er ny. Spillet klarer seg uten.
    bilde = os.path.join(KILDE, navn + "-bilde.png")
    if os.path.exists(bilde):
        flate = importer(bilde, mappe, "T_%s_Bilde" % navn)[0]
        flate.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        flate.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        flate.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    EAL.save_directory(mappe, False, True)
    logg("%s: %d trekanter, fra (%.0f %.0f %.0f) til (%.0f %.0f %.0f)" % (navn, mesh.get_num_triangles(0), b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z))


unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
valgte = [n for n in os.environ.get("HORDE_MONSTRE", "").split(",") if n] or [n for n in LYSER if os.path.exists(os.path.join(KILDE, n + ".fbx"))]
for monster in valgte:
    importer_monster(monster)
logg("FERDIG: " + ", ".join(valgte))

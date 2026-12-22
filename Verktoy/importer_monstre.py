"""Importerer monstre og bosser fra Import/monstre/ til /Game/Monstre/<Navn>/SM_<Navn>. Begge mappene ligger utenfor git.

UnrealEditor-Cmd.exe <Hordespill.uproject> -run=pythonscript -script="<mappe>/Verktoy/importer_monstre.py"
    -unattended -nosplash -AllowCommandletRendering
Hver modell er <Navn>.fbx og <Navn>.png rett fra Meshy. Skriptet snur den mot +X, setter den på Z = 0 og gir den riktig størrelse. Sett HORDE_MONSTRE til navn med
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
# Hvor i teksturen det lyser, 0..1, og hvor sterkt. T er lineær.
LYSER = {
    "Skitter": ("saturate((T.r - 0.45) * 4.0) * saturate((T.r - T.g * 2.2) * 3.0)", 2.2),
    "Thornback": ("saturate((T.r - 0.3) * 4.0) * saturate((T.r - T.b * 2.4) * 4.0)", 2.5),
    "Lancer": ("saturate((T.r - 0.5) * 4.0) * saturate((T.r - T.g * 2.5) * 3.0)", 2.5),
    # Lampen henger under hetten og synes lite ovenfra, så kronbladene rundt den lyser svakere med.
    "Lampwisp": ("max(saturate((T.b - 0.45) * 4.0) * saturate((T.b - T.g * 1.7) * 4.0), 0.45 * saturate((T.b - 0.1) * 5.0) * saturate((T.b - T.g * 1.4) * 8.0))", 3.0),
    "Bellwether": ("saturate((T.r - 0.5) * 5.0) * saturate((T.r - T.b * 4.0) * 3.0)", 3.0),
    "MotherLantern": ("saturate((T.b - 0.45) * 4.0) * saturate((T.b - T.g * 1.7) * 4.0)", 2.5),
}

# Lyser bare når spillet ber om det, i tillegg til LYSER. Hos The Bellwether er det bjella og alt annet gull, mens den sikter.
VARSEL = {"Bellwether": "saturate((T.r - 0.06) * 14.0) * saturate((T.g - T.b * 1.45) * 25.0)"}
# Fargen det lyser i da. Gullet på bjella er malt matt brunt og blir aldri lyst av seg selv.
VARSELFARGE = {"Bellwether": "float3(1.0, 0.62, 0.12)"}
# Hvor mye den mørke fargen løftes. Disse to er små og må synes midt i flokken.
LOFT = {"Skitter": 2.4, "Lampwisp": 2.4}
# Lengden i spillet, i cm. Meshy lager modellene like store og med origo i midten, og de ser mot +Y når de er importert.
LENGDE = {"Skitter": 88.0, "Thornback": 200.0, "Lancer": 240.0, "Lampwisp": 78.0, "Bellwether": 440.0}
# Mother Lantern er flat med utslåtte vinger, så hun måles på tvers.
BREDDE = {"MotherLantern": 540.0}
# Fra Meshy er de bare et par cm lange, og så små blir de målt unøyaktig.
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
    alt = {"T": (bilde, "RGB")}
    for i, felt in enumerate(("R", "G", "B", "Blink", "Glow")):
        data = MEL.create_material_expression(mat, unreal.MaterialExpressionPerInstanceCustomData, -1000, 300 + i * 120)
        data.set_editor_property("data_index", i)
        data.set_editor_property("const_default_value", 1.0 if i < 3 else 0.0)
        alt[felt] = (data, "")
    maske, styrke = LYSER[navn]
    varsel = "max(M, saturate(Glow * 2.5) * %s)" % VARSEL[navn] if navn in VARSEL else "M"
    # Teksturen er malt mørk for et vanlig PBR-lys. Løftes, så formen synes ovenfra.
    # Elementfargen legges på kroppen. Elfenben og det som lyser, beholder sin egen farge, og det som lyser, blinker ikke.
    gull = "C = lerp(C, %s, saturate(Glow * 2.5) * %s);\n" % (VARSELFARGE[navn], VARSEL[navn]) if navn in VARSEL else ""
    farge = custom("float M = %s;\n"
                   "float L = dot(T, float3(0.2126, 0.7152, 0.0722));\n"
                   "float3 C = saturate(lerp(L.xxx, T, 1.25) * %.1f);\n"
                   "%s"
                   "float3 E = float3(R, G, B);\n"
                   "float Lav = min(R, min(G, B));\n"
                   "float Hoy = max(R, max(G, B));\n"
                   "float Farget = saturate((1.0 - Lav) * 1.5) * (1.0 - saturate((L - 0.3) * 5.0)) * (1.0 - M);\n"
                   "float3 Element = saturate((E - Lav * (Hoy - Lav) / max(Hoy, 0.01)) * (0.4 + 6.0 * L));\n"
                   "return lerp(lerp(C, Element, Farget * 0.7), 1.0.xxx, saturate(Blink) * (1.0 - M));" % (maske, LOFT.get(navn, 1.6), gull), F3,
                   {k: alt[k] for k in ("T", "R", "G", "B", "Blink", "Glow")}, 0)
    lys = custom("float M = %s;\nM = %s;\nreturn saturate(max(0.35, max(max(M, Glow * 0.5), saturate(Blink))));" % (maske, varsel), F1,
                 {k: alt[k] for k in ("T", "Glow", "Blink")}, 250)
    ru = custom("float M = %s;\nM = %s;\nreturn 1.0 - saturate(max(0.38, max(M * %.1f * (1.0 + 3.0 * Glow), Glow)) / 16.0);" % (maske, varsel, styrke), F1,
                {k: alt[k] for k in ("T", "Glow")}, 500)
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
    flytt = unreal.Vector(-(b.min.x + b.max.x) / 2 * andel, -(b.min.y + b.max.y) / 2 * andel, -b.min.z * andel)
    mesh, b = hent(-90.0, skala, flytt)
    if abs(b.min.z) > 1.0 or abs(maal(b) - maalet) > 1.0:
        feil("%s står feil: fra (%.0f %.0f %.0f) til (%.0f %.0f %.0f)" % (navn, b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z))
    for plass in range(len(mesh.static_materials)):
        mesh.set_material(plass, materiale)
    EAL.save_directory(mappe, False, True)
    logg("%s: %d trekanter, fra (%.0f %.0f %.0f) til (%.0f %.0f %.0f)" % (navn, mesh.get_num_triangles(0), b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z))


unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
valgte = [n for n in os.environ.get("HORDE_MONSTRE", "").split(",") if n] or [n for n in LYSER if os.path.exists(os.path.join(KILDE, n + ".fbx"))]
for monster in valgte:
    importer_monster(monster)
logg("FERDIG: " + ", ".join(valgte))

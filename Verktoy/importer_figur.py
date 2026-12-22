"""Importerer figuren fra Import/aurora til /Game/Figur. Begge mappene ligger utenfor git. Slett Content/Figur før ny kjøring.

UnrealEditor-Cmd.exe <Hordespill.uproject> -run=pythonscript -script="<mappe>/Verktoy/importer_figur.py"
    -unattended -nosplash -AllowCommandletRendering
Import/aurora skal ha *_character_*.fbx (figuren), *_animation.fbx (løp og gange) og *_animation.png (farger).
Stå og død overføres fra mannequinen (Verktoy/hent_figur.ps1), fordi modellen ikke har dem selv.
"""
import glob
import os

import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ROT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KILDE = os.path.join(ROT, "Import", "aurora")
MAPPE = "/Game/Figur"
MANNEQUIN = "/Game/Characters/Mannequins"
GLOW_MAKS = 16.0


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
    # Meshy lagrer i meter.
    valg.get_editor_property(data).set_editor_property("import_uniform_scale", 100.0)
    if skjelett:
        valg.set_editor_property("skeleton", skjelett)
    return valg


def lag_materiale(tekstur):
    """Som M_Toon, men med fargene fra teksturen. PP_Toon gjør resten."""
    sti = MAPPE + "/M_Figur"
    if EAL.does_asset_exist(sti):
        return EAL.load_asset(sti)
    mat = TOOLS.create_asset("M_Figur", MAPPE, unreal.Material, unreal.MaterialFactoryNew())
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


def lag_rigg(navn, mesh):
    sti = MAPPE + "/" + navn
    if EAL.does_asset_exist(sti):
        EAL.delete_asset(sti)
    rigg = TOOLS.create_asset(navn, MAPPE, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
    styring = unreal.IKRigController.get_controller(rigg)
    styring.set_skeletal_mesh(mesh)
    logg("%s automatisk oppsett: %s" % (navn, styring.apply_auto_generated_retarget_definition()))
    logg("%s kjeder: %s" % (navn, [str(k.get_editor_property("chain_name")) for k in styring.get_retarget_chains()]))
    return rigg


def overfor(mesh):
    kilde = EAL.load_asset(MANNEQUIN + "/Meshes/SKM_Quinn_Simple")
    if not kilde:
        logg("mannequinen mangler, hopper over stå og død")
        return
    fra, til = unreal.RetargetSourceOrTarget.SOURCE, unreal.RetargetSourceOrTarget.TARGET
    rigg_fra, rigg_til = lag_rigg("IK_Mannequin", kilde), lag_rigg("IK_Figur", mesh)
    sti = MAPPE + "/RTG_Figur"
    if EAL.does_asset_exist(sti):
        EAL.delete_asset(sti)
    retarget = TOOLS.create_asset("RTG_Figur", MAPPE, unreal.IKRetargeter, unreal.IKRetargetFactory())
    styring = unreal.IKRetargeterController.get_controller(retarget)
    styring.set_ik_rig(fra, rigg_fra)
    styring.set_ik_rig(til, rigg_til)
    if hasattr(styring, "add_default_ops"):
        if styring.get_num_retarget_ops() == 0:
            styring.add_default_ops()
        styring.assign_ik_rig_to_all_ops(fra, rigg_fra)
        styring.assign_ik_rig_to_all_ops(til, rigg_til)
    styring.set_preview_mesh(fra, kilde)
    styring.set_preview_mesh(til, mesh)
    styring.auto_map_chains(unreal.AutoMapChainType.FUZZY, True)
    styring.auto_align_all_bones(til)
    register = unreal.AssetRegistryHelpers.get_asset_registry()
    for navn, original in (("Staa", "Unarmed/MM_Idle"), ("Doed", "Death/MM_Death_Front_01")):
        data = register.get_asset_by_object_path("%s/Anims/%s.%s" % (MANNEQUIN, original, original.split("/")[1]))
        nye = unreal.IKRetargetBatchOperation.duplicate_and_retarget([data], kilde, mesh, retarget, "", "", "", "_Figur", MAPPE, False, True)
        if len(nye) != 1:
            feil("fikk ikke overført " + original)
        ny_sti = MAPPE + "/" + navn
        if EAL.does_asset_exist(ny_sti):
            EAL.delete_asset(ny_sti)
        if not EAL.rename_asset(str(nye[0].package_name), ny_sti):
            feil("fikk ikke flyttet " + navn)
        logg("overført %s" % navn)


unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
tekstur = importer(finn("*_animation.png"), "T_Figur")[0]
mesh = next(a for a in importer(finn("*_character_*.fbx"), "Modell", fbx_valg(False)) if isinstance(a, unreal.SkeletalMesh))
materiale = lag_materiale(tekstur)
# Lista gir kopier, så hver plass må bygges på nytt.
plasser = [unreal.SkeletalMaterial(material_interface=materiale, material_slot_name=p.get_editor_property("material_slot_name"))
           for p in mesh.get_editor_property("materials")]
mesh.set_editor_property("materials", plasser)
importer(finn("*_animation.fbx"), "Anim", fbx_valg(True, mesh.get_editor_property("skeleton")))
logg("bein: %s" % [str(mesh.get_editor_property("skeleton").get_reference_pose().get_bone_names())])
logg("materialer: %s" % [str(p.get_editor_property("material_interface").get_path_name()) for p in mesh.get_editor_property("materials")])
grenser = mesh.get_bounds()
logg("høyde %.1f, midt %s" % (grenser.box_extent.z * 2, grenser.origin))
overfor(mesh)
EAL.save_directory(MAPPE, False, True)
logg("innhold: %s" % list(EAL.list_assets(MAPPE)))
logg("FERDIG")

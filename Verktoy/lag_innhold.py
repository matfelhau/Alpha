"""Lager materialene og det tomme kartet. Kan kjøres på nytt.

UnrealEditor-Cmd.exe Hordespill.uproject -run=pythonscript -script="D:/Hordespill/Verktoy/lag_innhold.py"
    -unattended -nosplash -AllowCommandletRendering
-AllowCommandletRendering må være med, ellers nekter motoren å kompilere materialer.
Legg til --forhandsvis etter filnavnet i -script for et testbilde i Saved/Forhandsvisning.
"""
import os
import sys
import time

import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty
MAPPE = "/Game/Materialer"
KART = "/Game/Kart/Arena"

# Glow lagres i roughness i GBuffer: roughness = 1 - Glow / GLOW_MAKS.
GLOW_MAKS = 16.0


def feil(tekst):
    unreal.log_error("LAG_INNHOLD FEILET: " + tekst)
    raise RuntimeError(tekst)


def srgb(hexverdi):
    """sRGB-heks til lineær farge."""
    k = [int(hexverdi[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    k = [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in k]
    return unreal.LinearColor(k[0], k[1], k[2], 1.0)


def hent_materiale(navn):
    """Gjenbruker assetet hvis det finnes, så referanser overlever."""
    sti = MAPPE + "/" + navn
    if EAL.does_asset_exist(sti):
        mat = EAL.load_asset(sti)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            navn, MAPPE, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        feil("fikk ikke laget " + sti)
    return mat


def node(mat, klasse, x, y, **egenskaper):
    n = MEL.create_material_expression(mat, klasse, x, y)
    for navn, verdi in egenskaper.items():
        n.set_editor_property(navn, verdi)
    return n


def koble(fra, til, inngang, utgang=""):
    if not MEL.connect_material_expressions(fra, utgang, til, inngang):
        feil("kobling til inngang '%s' feilet" % inngang)


def koble_ut(fra, egenskap, utgang=""):
    if not MEL.connect_material_property(fra, utgang, egenskap):
        feil("kobling til %s feilet" % egenskap)


def skalar(mat, navn, verdi, y, gruppe="Toon"):
    return node(mat, unreal.MaterialExpressionScalarParameter, -900, y,
                parameter_name=navn, default_value=verdi, group=gruppe)


def farge(mat, navn, verdi, y, gruppe="Toon"):
    return node(mat, unreal.MaterialExpressionVectorParameter, -900, y,
                parameter_name=navn, default_value=verdi, group=gruppe)


def custom(mat, kode, utype, innganger, beskrivelse):
    n = node(mat, unreal.MaterialExpressionCustom, -350, 0, output_type=utype, description=beskrivelse)
    liste = []
    for navn in innganger:
        inn = unreal.CustomInput()
        inn.set_editor_property("input_name", navn)
        liste.append(inn)
    n.set_editor_property("inputs", liste)
    n.set_editor_property("code", kode)
    for navn, kilde in innganger.items():
        fra, utgang = kilde if isinstance(kilde, tuple) else (kilde, "")
        koble(fra, n, navn, utgang)
    return n


def ferdig(mat):
    feilmeldinger = MEL.recompile_material(mat)
    if feilmeldinger:
        feil("%s kompilerer ikke:\n%s" % (mat.get_name(), "\n".join(str(f) for f in feilmeldinger)))
    st = MEL.get_statistics(mat)
    unreal.log("LAG_INNHOLD %s: %d pikselinstruksjoner, %d vertexinstruksjoner" % (
        mat.get_name(), st.num_pixel_shader_instructions, st.num_vertex_shader_instructions))
    if not EAL.save_loaded_asset(mat, False):
        feil("fikk ikke lagret " + mat.get_name())


def toon_flate(mat, farge_inn, glow_inn, blink_inn=None):
    """Matt flate. Metallic = selvlysende maske, roughness = glowstyrke. PP_Toon leser begge."""
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    inn = {"Farge": farge_inn, "Glow": glow_inn}
    if blink_inn:
        inn["Blink"] = blink_inn
    blink = "saturate(Blink)" if blink_inn else "0"
    f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    f1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
    koble_ut(custom(mat, "return lerp(saturate(Farge.rgb), 1.0.xxx, %s);" % blink, f3,
                    {k: v for k, v in inn.items() if k != "Glow"}, "Farge"), MP.MP_BASE_COLOR)
    koble_ut(custom(mat, "return saturate(max(Glow * 4.0, %s));" % blink, f1,
                    {k: v for k, v in inn.items() if k != "Farge"}, "Selvlysende maske"), MP.MP_METALLIC)
    koble_ut(custom(mat, "return 1.0 - saturate(Glow / %.1f);" % GLOW_MAKS, f1,
                    {"Glow": glow_inn}, "Glowstyrke"), MP.MP_ROUGHNESS)
    koble_ut(node(mat, unreal.MaterialExpressionConstant, -350, 500, r=0.0), MP.MP_SPECULAR)


def lag_toon():
    mat = hent_materiale("M_Toon")
    toon_flate(mat, farge(mat, "Color", unreal.LinearColor(0.8, 0.8, 0.8, 1.0), 0), skalar(mat, "Glow", 0.0, 250))
    ferdig(mat)


def lag_toon_instanced():
    mat = hent_materiale("M_ToonInstanced")
    data = [node(mat, unreal.MaterialExpressionPerInstanceCustomData, -1200, i * 120,
                 data_index=i, const_default_value=0.8 if i < 3 else 0.0) for i in range(5)]
    rgb = custom(mat, "return float3(R, G, B);", unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                 {"R": data[0], "G": data[1], "B": data[2]}, "Instansfarge")
    toon_flate(mat, rgb, data[4], data[3])
    ferdig(mat)


# Kjører før TSR, slik at konturene glattes sammen med resten av bildet.
# Lyset finnes som SceneColor / BaseColor. Med hvit sol på styrke PI er det NoL * skygge.
PP_KODE = r"""
const float3 Lum = float3(0.2126, 0.7152, 0.0722);
const float2 VUV = GetViewportUV(Parameters);
const float4 VS = ResolvedView.ViewSizeAndInvSize;

float Mask = saturate(Metallic.r);
float Strength = (1.0 - saturate(Roughness.r)) * GLOWMAKS;

// Lystrinn
float L = dot(Scene.rgb, Lum) / max(dot(Base.rgb, Lum) * max(1.0 - Mask, 0.05), 0.0005);
float S1 = smoothstep(ShadowStep - StepSoftness, ShadowStep + StepSoftness, L);
float S2 = smoothstep(LightStep - StepSoftness, LightStep + StepSoftness, L);
float S3 = smoothstep(1.3 - StepSoftness, 1.3 + StepSoftness, L); // bare ekstralys (ild) når hit
float3 Tint = lerp(lerp(ShadowTint.rgb, MidTint.rgb, S1), LightTint.rgb, S2);
float3 Cel = Base.rgb * lerp(Tint, FireTint.rgb, S3) + ShadowLift.rgb * (1.0 - S2);
float3 Glowing = Base.rgb * (1.0 + GlowGain * Strength);
float3 Col = lerp(Cel, Glowing, Mask);

// Tom bakgrunn
float Z = max(Depth.r, 1.0);
Col = Z > 500000.0 ? Background.rgb : Col;

// Konturer. 1/dybde er lineær i skjermrommet på et plan, så andrederiverte er null på gulvet.
float Px = max(LineWidth * 0.5 * VS.y / 1080.0, 1.0);
float2 Off[4] = { float2(Px, 0), float2(-Px, 0), float2(0, Px), float2(0, -Px) };
float Inv = 1.0 / Z;
float3 N0 = normalize(Normal.xyz + 1e-5);
float InvN[4];
float NormalDiff = 0.0;
float GlowNear = saturate(Strength * 2.0);
[unroll] for (int i = 0; i < 4; ++i)
{
	float2 UV = ClampSceneTextureUV(ViewportUVToSceneTextureUV(VUV + Off[i] * VS.zw, PPI_SceneDepth), PPI_SceneDepth);
	float Zi = max(SceneTextureLookup(UV, PPI_SceneDepth, false).r, 1.0);
	InvN[i] = 1.0 / Zi;
	float3 Ni = normalize(SceneTextureLookup(UV, PPI_WorldNormal, false).xyz + 1e-5);
	NormalDiff = max(NormalDiff, Zi < 500000.0 ? 1.0 - dot(N0, Ni) : 0.0);
	GlowNear = max(GlowNear, saturate((1.0 - SceneTextureLookup(UV, PPI_Roughness, false).r) * GLOWMAKS * 2.0));
}
float DepthDiff = max(abs(InvN[0] + InvN[1] - 2.0 * Inv), abs(InvN[2] + InvN[3] - 2.0 * Inv)) / Inv;
float DepthEdge = smoothstep(DepthThreshold, DepthThreshold * 2.0, DepthDiff);
float NormalEdge = smoothstep(NormalThreshold, NormalThreshold * 1.6, NormalDiff);
NormalEdge *= 1.0 - smoothstep(NormalFadeStart, NormalFadeStart * 1.5, Z);
NormalEdge *= Z > 500000.0 ? 0.0 : 1.0;
float Line = max(DepthEdge, NormalEdge) * LineOpacity * (1.0 - GlowNear * GlowHidesLine);
return lerp(Col, LineColor.rgb, saturate(Line));
"""


def lag_pp():
    mat = hent_materiale("PP_Toon")
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)

    inn = {}
    ider = unreal.SceneTextureId
    teksturer = [("Scene", ider.PPI_POST_PROCESS_INPUT0), ("Base", ider.PPI_BASE_COLOR), ("Depth", ider.PPI_SCENE_DEPTH),
                 ("Normal", ider.PPI_WORLD_NORMAL), ("Metallic", ider.PPI_METALLIC), ("Roughness", ider.PPI_ROUGHNESS)]
    for i, (navn, tid) in enumerate(teksturer):
        inn[navn] = (node(mat, unreal.MaterialExpressionSceneTexture, -1300, i * 150, scene_texture_id=tid), "Color")

    skalarer = [("ShadowStep", 0.12, "Lys"), ("LightStep", 0.42, "Lys"), ("StepSoftness", 0.02, "Lys"), ("GlowGain", 0.25, "Lys"),
                ("LineWidth", 2.0, "Kontur"), ("LineOpacity", 1.0, "Kontur"), ("DepthThreshold", 0.006, "Kontur"),
                ("NormalThreshold", 0.3, "Kontur"), ("NormalFadeStart", 5000.0, "Kontur"), ("GlowHidesLine", 1.0, "Kontur")]
    for i, (navn, verdi, gruppe) in enumerate(skalarer):
        inn[navn] = skalar(mat, navn, verdi, i * 90, gruppe)

    farger = [("LightTint", unreal.LinearColor(1.0, 1.0, 1.0, 1.0), "Lys"),
              ("MidTint", unreal.LinearColor(0.80, 0.70, 0.76, 1.0), "Lys"),
              ("ShadowTint", unreal.LinearColor(0.54, 0.40, 0.52, 1.0), "Lys"),
              ("FireTint", unreal.LinearColor(1.18, 1.0, 0.80, 1.0), "Lys"),
              ("ShadowLift", unreal.LinearColor(0.010, 0.005, 0.016, 1.0), "Lys"),
              ("LineColor", srgb("2A1020"), "Kontur"),
              ("Background", srgb("1A1024"), "Lys")]
    for i, (navn, verdi, gruppe) in enumerate(farger):
        inn[navn] = farge(mat, navn, verdi, 950 + i * 200, gruppe)

    ut = custom(mat, PP_KODE.replace("GLOWMAKS", "%.1f" % GLOW_MAKS), unreal.CustomMaterialOutputType.CMOT_FLOAT3, inn, "Celleskygge og kontur")
    # Opphever eksponeringen, så fargene ut er de vi skrev inn.
    en = node(mat, unreal.MaterialExpressionConstant, -350, 500, r=1.0)
    eks = node(mat, unreal.MaterialExpressionEyeAdaptationInverse, -100, 0)
    innganger = [str(n) for n in MEL.get_material_expression_input_names(eks)]
    koble(ut, eks, innganger[0])
    koble(en, eks, innganger[1])
    koble_ut(eks, MP.MP_EMISSIVE_COLOR)
    ferdig(mat)


def lag_kart():
    if EAL.does_asset_exist(KART):
        # Kartet skal være tomt; er det der, er det riktig.
        unreal.log("LAG_INNHOLD kartet finnes fra før")
        return
    mappe, navn = KART.rsplit("/", 1)
    verden = unreal.AssetToolsHelpers.get_asset_tools().create_asset(navn, mappe, unreal.World, unreal.WorldFactory())
    if not verden or not EAL.save_loaded_asset(verden, False):
        feil("fikk ikke laget kartet")


def sjekk_disk():
    rot = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())
    for fil in ("Materialer/M_Toon.uasset", "Materialer/M_ToonInstanced.uasset", "Materialer/PP_Toon.uasset", "Kart/Arena.umap"):
        sti = os.path.join(rot, fil)
        if not os.path.isfile(sti):
            feil("mangler på disk: " + sti)
        unreal.log("LAG_INNHOLD ok: %s (%d byte)" % (sti, os.path.getsize(sti)))


def instanser(aas, mesh):
    """Lager en ISM med M_ToonInstanced og gir tilbake en funksjon som legger til instanser."""
    eier = aas.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
    sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    rot = sds.k2_gather_subobject_data_for_instance(eier)[0]
    handtak, grunn = sds.add_new_subobject(unreal.AddNewSubobjectParams(
        parent_handle=rot, new_class=unreal.InstancedStaticMeshComponent, blueprint_context=None))
    ism = eier.get_component_by_class(unreal.InstancedStaticMeshComponent)
    if not ism:
        feil("fikk ikke laget ISM: %s" % grunn)
    ism.set_static_mesh(EAL.load_asset("/Engine/BasicShapes/" + mesh))
    ism.set_material(0, EAL.load_asset(MAPPE + "/M_ToonInstanced"))
    ism.set_editor_property("num_custom_data_floats", 5)

    def legg_til(pos, cm, hexfarge, glow=0.0, blink=0.0, transform=None, lys=1.0):
        t = transform or unreal.Transform(unreal.Vector(*pos), unreal.Rotator(0, 0, 0), unreal.Vector(*[c / 100.0 for c in cm]))
        i = ism.add_instance(t, False)
        f = srgb(hexfarge)
        for k, v in enumerate((f.r * lys, f.g * lys, f.b * lys, blink, glow)):
            ism.set_custom_data_value(i, k, v, k == 4)
    legg_til.ism = ism
    return legg_til


def forhandsvis():
    """Testscene med samme lys og post process som ArenaActor.cpp. Lagres ikke."""
    aas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    verden = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    mat = EAL.load_asset(MAPPE + "/M_Toon")
    unreal.SystemLibrary.execute_console_command(verden, "r.PSOPrecache.ProxyCreationWhenPSOReady 0")

    def form(mesh, pos, skala, hexfarge, glow=0.0, rot=(0, 0, 0)):
        a = aas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*pos), unreal.Rotator(*rot))
        k = a.static_mesh_component
        k.set_mobility(unreal.ComponentMobility.MOVABLE)
        k.set_static_mesh(EAL.load_asset("/Engine/BasicShapes/" + mesh))
        a.set_actor_scale3d(unreal.Vector(*skala))
        mid = unreal.MaterialLibrary.create_dynamic_material_instance(verden, mat)
        mid.set_vector_parameter_value("Color", srgb(hexfarge))
        mid.set_scalar_parameter_value("Glow", glow)
        k.set_material(0, mid)

    pass
    form("Cylinder", (0, 0, 60), (0.7, 0.7, 1.2), "CF3136")
    form("Sphere", (0, 0, 150), (0.6, 0.6, 0.6), "FFFAF2")
    form("Cube", (250, 150, 50), (1, 1, 1), "FFFAF2", rot=(0, 0, 30))
    form("Sphere", (150, -250, 60), (0.7, 0.7, 0.7), "FF7A38", 3.0)
    form("Sphere", (-150, -250, 60), (1, 1, 1), "2C203E")
    form("Sphere", (-150, 250, 60), (1, 1, 1), "EBAD4A")
    fiender = instanser(aas, "Sphere")
    for i in range(12):
        x, y = 500 + 300 * (i // 4), -600 + 400 * (i % 4)
        fiender((x, y, 50), (84, 84, 90), "1B171F", blink=1.0 if i == 1 else 0.0)
        fiender((x - 36, y - 14, 70), (14, 14, 14), "35E0D0", 2.0)
        fiender((x - 36, y + 14, 70), (14, 14, 14), "35E0D0", 2.0)
    import math, random
    R = unreal.Rotator
    P, D, C, Y, K, S = [instanser(aas, m) for m in ("Plane", "Sphere", "Cube", "Cylinder", "Cone", "Sphere")]
    for q in (P, D): q.ism.set_editor_property("cast_shadow", False)
    ML = unreal.MathLibrary
    def T(pos, cm, pitch=0, yaw=0, roll=0):
        return unreal.Transform(unreal.Vector(*pos), R(roll, pitch, yaw), unreal.Vector(*[c / 100.0 for c in cm]))
    def add(m, t, h, glow=0.0, lys=1.0, par=None):
        for pp_ in (par or []): t = ML.compose_transforms(t, pp_)
        m(None, None, h, glow, 0.0, t, lys)
    WI, WT = 3060.0, 90.0
    add(P, T((0, 0, -8), (40000, 40000, 100)), "2A1C33")
    add(P, T((0, 0, -1), (6210, 6210, 100)), "AE9478")
    rnd = random.Random(7); cell = WI * 2 / 20
    for r in range(20):
        sh = r % 2
        for c in range(20 + sh):
            l = -WI + (c - .5 * sh) * cell; y0 = max(l, -WI); y1 = min(l + cell, WI)
            add(P, T((-WI + (r + .5) * cell, (y0 + y1) / 2, 0), (cell - 9, y1 - y0 - 9, 100)), "CDB593", 0, rnd.uniform(.93, 1.05))
    def pol(a, r, z): return (r * math.cos(math.radians(a)), r * math.sin(math.radians(a)), z)
    for rad, w, n, px, py in ((420, 16, 8, 190, 54), (1300, 22, 16, 260, 74), (2350, 26, 28, 300, 84)):
        seg = math.ceil(rad / 14.0)
        for i in range(seg):
            a = 360.0 * i / seg
            add(P, T(pol(a, rad, .4), (w, 2 * math.pi * rad / seg + 2, 100), 0, a), "E2CDAB")
        for i in range(n):
            a = 360 * (i + .5) / n
            add(D, T(pol(a, rad, .5), (px, py, .4), 0, a), "E2CDAB")
            add(D, T(pol(a, rad, .9), (px * .55, py * .4, .4), 0, a), "B99C7E")
            add(D, T(pol(360.0 * i / n, rad + 110, .5), (26, 26, .4)), "E2CDAB")
    for side in range(4):
        st = [unreal.Transform(unreal.Vector(0, 0, 0), R(0, 0, 90.0 * side), unreal.Vector(1, 1, 1))]
        L = WI * 2 / 20; ce = WI + 45
        for i in range(20):
            y = -WI + (i + .5) * L; h = rnd.uniform(58, 78)
            add(C, T((ce, y, h / 2 - 5), (90, L - 6, h + 10)), "A5928C", 0, rnd.uniform(.88, 1.08), st)
            add(C, T((ce, y, h + 7), (106, L - 14, 14)), "C8B4A4", par=st)
        add(C, T((ce, ce, 60), (150, 150, 140)), "A5928C", par=st)
        add(C, T((ce, ce, 139), (172, 172, 18)), "EBAD4A", par=st)
        o = WI + 330
        for y in (-2250, -750, 750, 2250):
            add(C, T((o, y, 20), (110, 110, 56)), "A5928C", par=st)
            add(Y, T((o, y, 130), (34, 34, 180)), "7A6872", par=st)
            add(K, T((o, y, 226), (110, 110, 50), roll=180), "EBAD4A", par=st)
            add(K, T((o, y, 262), (58, 58, 46), roll=180), "FF7A38", 2, par=st)
            add(K, T((o, y, 330), (58, 58, 90)), "FF7A38", 3, par=st)
        for y in (-1500, 0, 1500):
            h = rnd.uniform(300, 420)
            b = [unreal.Transform(unreal.Vector(WI + 480 + rnd.uniform(0, 120), y + rnd.uniform(-150, 150), -20), R(rnd.uniform(-6, 6), rnd.uniform(-5, 7), rnd.uniform(-20, 20)), unreal.Vector(1, 1, 1))] + st
            add(C, T((0, 0, h / 2), (90, 170, h)), "7A6872", par=b)
            add(C, T((0, 0, h + 25), (64, 118, 50)), "7A6872", par=b)
            add(C, T((10, 135, h * .2), (80, 90, h * .4)), "A5928C", par=b)
            add(S, T((-45, 0, h * .68), (8, 46, 120)), "FF7A38", 2, par=b)
            add(S, T((-45, 0, h * .36), (8, 30, 60)), "FFC95C", 2, par=b)

    sol = aas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 500), unreal.Rotator(0, -52, -40))
    lk = sol.light_component
    lk.set_mobility(unreal.ComponentMobility.MOVABLE)
    lk.set_intensity(3.14159265)
    lk.set_light_color(unreal.LinearColor(1, 1, 1, 1))
    lk.set_light_source_angle(0.0)
    lk.set_dynamic_shadow_distance_movable_light(6000.0)

    b, h = 1920, 1080
    mal = unreal.RenderingLibrary.create_render_target2d(verden, b, h, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    kam = aas.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(-1100, 0, 1300), unreal.Rotator(0, -47, 0))
    sc = kam.capture_component2d
    sc.set_editor_property("texture_target", mal)
    sc.set_editor_property("fov_angle", 60.0)
    sc.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    sc.set_editor_property("capture_every_frame", False)
    sc.set_editor_property("always_persist_rendering_state", True)
    pp = sc.get_editor_property("post_process_settings")
    for navn, verdi in {
        "auto_exposure_method": unreal.AutoExposureMethod.AEM_MANUAL, "auto_exposure_bias": 0.0,
        "auto_exposure_apply_physical_camera_exposure": False,
        "dynamic_global_illumination_method": unreal.DynamicGlobalIlluminationMethod.NONE,
        "reflection_method": unreal.ReflectionMethod.NONE, "ambient_occlusion_intensity": 0.0,
        "motion_blur_amount": 0.0, "vignette_intensity": 0.0, "tone_curve_amount": 0.0,
        "expand_gamut": 0.0, "blue_correction": 0.0, "bloom_intensity": 0.5, "bloom_threshold": 1.0,
    }.items():
        pp.set_editor_property("override_" + navn, True)
        pp.set_editor_property(navn, verdi)
    vekt = unreal.WeightedBlendable()
    vekt.set_editor_property("weight", 1.0)
    vekt.set_editor_property("object", EAL.load_asset(MAPPE + "/PP_Toon"))
    liste = unreal.WeightedBlendables()
    liste.set_editor_property("array", [vekt])
    pp.set_editor_property("weighted_blendables", liste)
    sc.set_editor_property("post_process_settings", pp)
    sc.set_editor_property("post_process_blend_weight", 1.0)
    # En commandlet har ingen tick: vent på shaderne og lag tegneobjektene på nytt.
    sc.capture_scene()
    time.sleep(4.0)
    for a in aas.get_all_level_actors():
        for k in a.get_components_by_class(unreal.PrimitiveComponent):
            k.set_cast_shadow(not k.get_editor_property("cast_shadow"))
            k.set_cast_shadow(not k.get_editor_property("cast_shadow"))
    for _ in range(12):
        sc.capture_scene()
    ut = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()) + "Forhandsvisning"
    unreal.RenderingLibrary.export_render_target(verden, mal, ut, "toon.png")
    for navn_, pos_, rot_ in (("kant.png", (1700, 1500, 1300), (0, -47, 0)), ("lav.png", (900, 1500, 500), (0, -14, 25))):
        kam.set_actor_location_and_rotation(unreal.Vector(*pos_), unreal.Rotator(*rot_), False, True)
        for _ in range(12):
            sc.capture_scene()
        unreal.RenderingLibrary.export_render_target(verden, mal, ut, navn_)
    unreal.log("LAG_INNHOLD testbilde: " + ut + "/toon.png")


lag_toon()
lag_toon_instanced()
lag_pp()
lag_kart()
sjekk_disk()
if "--forhandsvis" in sys.argv:
    forhandsvis()
unreal.log("LAG_INNHOLD FERDIG")

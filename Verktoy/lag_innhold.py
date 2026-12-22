"""Lager materialene og det tomme kartet. Kan kjøres på nytt.

UnrealEditor-Cmd.exe Hordespill.uproject -run=pythonscript -script="D:/Hordespill/Verktoy/lag_innhold.py"
    -unattended -nosplash -AllowCommandletRendering
-AllowCommandletRendering må være med, ellers nekter motoren å kompilere materialer.
"""
import os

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


# Noder som kan gjenbrukes. Etter et C++-bygg er de rotfestet av motoren, og å slette dem krasjer.
LEDIGE = []


def hent_materiale(navn):
    """Gjenbruker assetet og nodene hvis de finnes, så referanser overlever."""
    LEDIGE.clear()
    sti = MAPPE + "/" + navn
    if EAL.does_asset_exist(sti):
        mat = EAL.load_asset(sti)
        LEDIGE.extend(MEL.get_material_expressions(mat))
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            navn, MAPPE, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        feil("fikk ikke laget " + sti)
    return mat


def node(mat, klasse, x, y, **egenskaper):
    n = next((k for k in LEDIGE if k.get_class() == klasse.static_class()), None)
    if n:
        LEDIGE.remove(n)
    else:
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
    if LEDIGE:
        feil("%s har %d ubrukte noder. Slett assetet og kjør på nytt." % (mat.get_name(), len(LEDIGE)))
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



# Punktfargene er lagret som kvadratrot, alfa er glow / 4 (se IldriFigure.cpp).
def lag_toon_vertex():
    mat = hent_materiale("M_ToonVertex")
    mat.set_editor_property("two_sided", True)
    vf = node(mat, unreal.MaterialExpressionVertexColor, -1200, 0)
    f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    f1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
    rgb = custom(mat, "return V.rgb * V.rgb;", f3, {"V": vf}, "Punktfarge")
    glow = custom(mat, "return A * 4.0;", f1, {"A": (vf, "A")}, "Glow")
    toon_flate(mat, rgb, glow, skalar(mat, "Blink", 0.0, 250))
    ferdig(mat)


# Ildris drakt og ansikt, malt i hvilestillingen: X = hennes venstre, Y = framover, Z = opp, i cm.
FIGUR_KODE = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "ildri_drakt.hlsl"), encoding="ascii").read()


def lag_toon_figur():
    mat = hent_materiale("M_ToonFigur")
    mat.set_editor_property("used_with_skeletal_mesh", True)
    pos = node(mat, unreal.MaterialExpressionPreSkinnedPosition, -1400, 0)
    interp = node(mat, unreal.MaterialExpressionVertexInterpolator, -1200, 0)
    koble(pos, interp, "")
    inn = {"P": interp}
    for i, (navn, heks) in enumerate((("Red", "CF3136"), ("Orange", "FF7A38"), ("Cream", "FFFAF2"), ("Navy", "2C203E"),
                                      ("Gold", "EBAD4A"), ("Skin", "FFDCC4"))):
        inn[navn] = farge(mat, navn, srgb(heks), 400 + i * 200, "Drakt")
    rgb = custom(mat, FIGUR_KODE, unreal.CustomMaterialOutputType.CMOT_FLOAT3, inn, "Drakt")
    toon_flate(mat, rgb, node(mat, unreal.MaterialExpressionConstant, -900, 0, r=0.0), skalar(mat, "Blink", 0.0, 250))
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
    for fil in ("Materialer/M_Toon.uasset", "Materialer/M_ToonInstanced.uasset", "Materialer/PP_Toon.uasset", "Materialer/M_ToonVertex.uasset",
                "Materialer/M_ToonFigur.uasset", "Kart/Arena.umap"):
        sti = os.path.join(rot, fil)
        if not os.path.isfile(sti):
            feil("mangler på disk: " + sti)
        unreal.log("LAG_INNHOLD ok: %s (%d byte)" % (sti, os.path.getsize(sti)))


lag_toon()
lag_toon_instanced()
lag_toon_vertex()
lag_toon_figur()
lag_pp()
lag_kart()
sjekk_disk()
unreal.log("LAG_INNHOLD FERDIG")

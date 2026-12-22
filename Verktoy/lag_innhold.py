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


# Lysbuen i naerkamp. UV0: x = fra start til slutt i sveipet, y = fra innerst til ytterst. Punktfargene som i M_ToonVertex.
def lag_bue():
    mat = hent_materiale("M_Bue")
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    vf = node(mat, unreal.MaterialExpressionVertexColor, -1200, 0)
    uv = node(mat, unreal.MaterialExpressionTextureCoordinate, -1200, 400)
    hode = skalar(mat, "Hode", 1.0, 500, "Bue")
    styrke = skalar(mat, "Styrke", 1.0, 600, "Bue")
    f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    f1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
    # Hvor langt inn i buen punktet er: 0 = innerkanten, 1 = ytterkanten. Under 0 er utenfor.
    dybde = custom(mat, """
float S = UV.x / max(Hode, 0.001);
float Tupp = saturate((1.0 - S) / 0.34);
float Bredde = 1.25 * pow(saturate(S), 1.3) * sin(Tupp * 1.5708) * Styrke;
if (S > 1.0 || Bredde < 0.01) return -10.0;
return (UV.y - (1.0 - Bredde)) / Bredde;
""", f1, {"UV": uv, "Hode": hode, "Styrke": styrke}, "Dybde i buen")
    rgb = custom(mat, """
float3 Farge = V.rgb * V.rgb;
float Kant = smoothstep(0.80, 0.86, D);
return lerp(Farge * lerp(0.82, 1.0, smoothstep(0.0, 0.5, D)), lerp(Farge, 1.0.xxx, 0.85), Kant);
""", f3, {"V": vf, "D": dybde}, "Buefarge")
    glow = custom(mat, "return A * 4.0;", f1, {"A": (vf, "A")}, "Glow")
    toon_flate(mat, rgb, glow)
    # Innenfor kanten loeses buen opp i tynne striper som foelger bevegelsen.
    koble_ut(custom(mat, """
if (D >= 0.0) return 1.0;
float Stripe = abs(frac(UV.y * 11.0) - 0.5) * 2.0;
return D > -0.75 && Stripe < 0.30 * saturate(1.0 + D / 0.75) * saturate(UV.x * 3.0) ? 1.0 : 0.0;
""", f1, {"D": dybde, "UV": uv}, "Buemaske"), MP.MP_OPACITY_MASK)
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

// Naturlig verden: bare det som er tegnet i custom depth (figurer, fiender, ild, EXP) faar tegneseriestil og kontur.
float ToonHere = Natural < 0.5 || (Depth.r < 500000.0 && Custom.r < Depth.r * 1.002 + 3.0) ? 1.0 : 0.0;
float ToonNear = ToonHere;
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
Col = ToonHere > 0.5 ? Col : Scene.rgb;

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
	ToonNear = max(ToonNear, SceneTextureLookup(UV, PPI_CustomDepth, false).r < Zi * 1.002 + 3.0 ? 1.0 : 0.0);
	float3 Ni = normalize(SceneTextureLookup(UV, PPI_WorldNormal, false).xyz + 1e-5);
	NormalDiff = max(NormalDiff, Zi < 500000.0 ? 1.0 - dot(N0, Ni) : 0.0);
	GlowNear = max(GlowNear, saturate((1.0 - SceneTextureLookup(UV, PPI_Roughness, false).r) * GLOWMAKS * 2.0));
}
float DepthDiff = max(abs(InvN[0] + InvN[1] - 2.0 * Inv), abs(InvN[2] + InvN[3] - 2.0 * Inv)) / Inv;
float DepthEdge = smoothstep(DepthThreshold, DepthThreshold * 2.0, DepthDiff);
float NormalEdge = smoothstep(NormalThreshold, NormalThreshold * 1.6, NormalDiff);
NormalEdge *= 1.0 - smoothstep(NormalFadeStart, NormalFadeStart * 1.5, Z);
NormalEdge *= Z > 500000.0 ? 0.0 : 1.0;
float Line = max(DepthEdge, NormalEdge) * LineOpacity * (1.0 - GlowNear * GlowHidesLine) * ToonNear;
return lerp(Col, LineColor.rgb, saturate(Line));
"""


def lag_pp():
    mat = hent_materiale("PP_Toon")
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)

    inn = {}
    ider = unreal.SceneTextureId
    teksturer = [("Scene", ider.PPI_POST_PROCESS_INPUT0), ("Base", ider.PPI_BASE_COLOR), ("Depth", ider.PPI_SCENE_DEPTH),
                 ("Normal", ider.PPI_WORLD_NORMAL), ("Metallic", ider.PPI_METALLIC), ("Roughness", ider.PPI_ROUGHNESS),
                 ("Custom", ider.PPI_CUSTOM_DEPTH)]
    for i, (navn, tid) in enumerate(teksturer):
        inn[navn] = (node(mat, unreal.MaterialExpressionSceneTexture, -1300, i * 150, scene_texture_id=tid), "Color")

    skalarer = [("ShadowStep", 0.12, "Lys"), ("LightStep", 0.42, "Lys"), ("StepSoftness", 0.02, "Lys"), ("GlowGain", 0.25, "Lys"),
                ("LineWidth", 2.0, "Kontur"), ("LineOpacity", 1.0, "Kontur"), ("DepthThreshold", 0.006, "Kontur"),
                ("NormalThreshold", 0.3, "Kontur"), ("NormalFadeStart", 5000.0, "Kontur"), ("GlowHidesLine", 1.0, "Kontur"),
                ("Natural", 0.0, "Lys")]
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


# Myk støy i verden, uten synlige skjøter. Felles for bakken, asken og kanten av ilden.
STOY_KODE = r"""
struct FStoy
{
	// Heltall, saa naboruter alltid er enige om hjoernene. Med flyttall blir det synlige skjoeter.
	float Tilfeldig(float2 P)
	{
		uint2 Q = uint2(int2(round(P)) + 100000);
		uint N = (Q.x * 73856093u) ^ (Q.y * 19349663u);
		N = (N ^ 61u) ^ (N >> 16); N *= 9u; N ^= N >> 4; N *= 0x27d4eb2du; N ^= N >> 15;
		return (N & 0xFFFFFFu) / 16777215.0;
	}
	float Myk(float2 P)
	{
		float2 I = floor(P); float2 F = P - I; F = F * F * (3.0 - 2.0 * F);
		return lerp(lerp(Tilfeldig(I), Tilfeldig(I + float2(1, 0)), F.x), lerp(Tilfeldig(I + float2(0, 1)), Tilfeldig(I + 1.0), F.x), F.y);
	}
	float Lag(float2 P) { return Myk(P) * 0.55 + Myk(P * 2.1 + 17.0) * 0.3 + Myk(P * 4.3 + 41.0) * 0.15; }
	// Avstand fra midten av stien, ujevn så kanten blir hakkete. Kanten går ved 158.
	// Må være lik i Landskap::PathDistance i LandskapActor.cpp, så gresset stopper der jorda begynner.
	float StiMidt(float2 P) { return 700.0 * sin(P.x / 1300.0) + 220.0 * sin(P.x / 470.0 + 1.0); }
	float StiAvstand(float2 P) { return abs(P.y - StiMidt(P)) + (Lag(P / 380.0 + 3.0) - 0.5) * 110.0 + (Lag(P / 90.0 + 11.0) - 0.5) * 44.0; }
	// Hvor svidd det er: 0 = friskt, 0.3 = gyllent, 0.5 = brunt, 0.7 = kull. B er teksturen fra AMeadowManager.
	// Bakken og gresset bruker samme svar, så stråene står grønne der bakken er grønn.
	float Svidd(float2 P, float3 B)
	{
		[branch] if (B.r <= 0.004) return 0.0;
		float Kant = (Lag(P / 60.0) - 0.5) * 0.7;
		float Flekk = (Lag(P / 150.0 + 5.0) - 0.5) * 2.6;
		// Få og store grønne øyer, mest der det brant for lengst siden.
		float Oy = smoothstep(0.60, 0.64, Lag(P / 170.0 + 31.0));
		float D = B.r * lerp(1.0, 0.66, saturate(B.b * 2.0)) + (Kant + Flekk * lerp(0.4, 1.0, saturate(B.b * 2.0))) * saturate(B.r * 2.5);
		return saturate(D) * (1.0 - Oy * lerp(0.75, 1.0, B.b));
	}
};
FStoy S;
"""

# Bakkens farge ut fra plass i verden. Gresset bruker samme kode, så det vokser ut av bakken uten skille.
BAKKE_KODE = STOY_KODE + r"""
float2 XY = P.xy;
float Stor = S.Lag(XY / 1100.0);
float Liten = S.Lag(XY / 210.0 + 7.0);
float3 Gress = lerp(Dyp.rgb, Mellom.rgb, smoothstep(0.30, 0.55, Stor * 0.7 + Liten * 0.3));
Gress = lerp(Gress, Lys.rgb, smoothstep(0.48, 0.72, Stor * 0.6 + Liten * 0.4));
float Avstand = S.StiAvstand(XY);
float Sti = 1.0 - smoothstep(154.0, 162.0, Avstand);
// Rolige, malte flater i to toner, og litt lysere midt på der det gås mest.
float Flate = S.Lag(XY / float2(330.0, 240.0) + 19.0);
float3 Jordfarge = Jord.rgb * (1.0 + 0.07 * smoothstep(0.53, 0.57, Flate) - 0.08 * smoothstep(0.45, 0.41, Flate) + 0.05 * smoothstep(110.0, 60.0, Avstand));
Jordfarge *= lerp(0.96, 1.04, S.Lag(XY / 14.0));
// Sola står på +Y, så gresset på den siden kaster en smal, ujevn skygge ned på stien.
float Skygge = smoothstep(0.0, 60.0, XY.y - S.StiMidt(XY)) * smoothstep(0.32, 0.62, S.Lag(XY / 170.0 + 29.0));
Jordfarge *= lerp(float3(1.0, 1.0, 1.0), float3(0.70, 0.66, 0.74), smoothstep(152.0 - 40.0 * Skygge, 157.0 - 40.0 * Skygge, Avstand) * saturate(0.35 + Skygge));
float3 Ut = lerp(Gress, Jordfarge, Sti * StiStyrke);
// Skyskygger som driver over sletta
float Sky = S.Lag(XY / 2600.0 + Tid * float2(0.035, 0.02));
return Ut * lerp(0.72, 1.0, smoothstep(0.36, 0.56, Sky));
"""


def verdensplass(mat, x, y):
    plass = node(mat, unreal.MaterialExpressionWorldPosition, x, y)
    kort = node(mat, unreal.MaterialExpressionTruncateLWC, x + 150, y)
    koble(plass, kort, "")
    return kort


def bakkefarge(mat, plass, sti):
    inn = {"P": plass, "Tid": node(mat, unreal.MaterialExpressionTime, -1300, 900),
           "StiStyrke": node(mat, unreal.MaterialExpressionConstant, -1300, 1000, r=sti)}
    for i, (navn, heks) in enumerate((("Dyp", "4F9450"), ("Mellom", "7FB552"), ("Lys", "B2CE62"), ("Jord", "D0B48C"))):
        inn[navn] = farge(mat, navn, srgb(heks), 1100 + i * 200, "Bakke")
    return custom(mat, BAKKE_KODE, unreal.CustomMaterialOutputType.CMOT_FLOAT3, inn, "Bakkefarge")


# Ilden i gresset, skrevet av AMeadowManager: rød = brent gress, grønn = glød, blå = hvor gammel asken er. Svart uten ild, og da er alt som før.
# Rutenettet må være likt Meadow::HalfSize i MeadowSim.h.
def brann(mat, plass, kode, beskrivelse, **flere):
    tekstur = node(mat, unreal.MaterialExpressionTextureObjectParameter, -1300, 2300, parameter_name="Brann",
                   texture=EAL.load_asset("/Engine/EngineResources/Black"))
    return custom(mat, "float4 B = Texture2DSampleLevel(Brann, BrannSampler, (P.xy + %.1f) / 6400.0, 0);\n" % 3200.0 + STOY_KODE + kode,
                  unreal.CustomMaterialOutputType.CMOT_FLOAT2, {"P": plass, "Brann": tekstur, **flere}, beskrivelse)


def konstant(mat, verdi, egenskap):
    koble_ut(node(mat, unreal.MaterialExpressionConstant, -200, 500, r=verdi), egenskap)


def lag_bakke():
    mat = hent_materiale("M_Bakke")
    f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    plass = verdensplass(mat, -1500, 0)
    # x = hvor svidd, y = glød. Rett etter ilden ligger det igjen glødende årer.
    ild = brann(mat, plass, """
[branch] if (B.r + B.g <= 0.004) return float2(0.0, 0.0);
// Stien brenner ikke.
float Gress = smoothstep(154.0, 162.0, S.StiAvstand(P.xy));
float D = S.Svidd(P.xy, B.rgb);
float Aare = 1.0 - smoothstep(0.0, 0.03, abs(S.Lag(P.xy / 75.0 + 13.0) - 0.5));
float Fersk = max(B.g, 0.8 * saturate(1.0 - B.b * 5.0) * smoothstep(0.9, 1.0, B.r));
return Gress * float2(D, B.g * 0.25 + Fersk * Aare * smoothstep(0.4, 0.6, D));
""", "Brent bakke")
    # Gyllent, brunt og kull i malte trinn, med ujevne grenser.
    koble_ut(custom(mat, STOY_KODE + """
float D = Ild.r;
[branch] if (D <= 0.0) return Farge;
float Korn = S.Lag(P.xy / 14.0);
float Rufs = D + (Korn - 0.5) * 0.12;
float Flekk = S.Lag(P.xy / 120.0 + 51.0);
float3 Ut = lerp(Farge, Gyllen.rgb * lerp(0.75, 1.15, Korn), 0.85 * smoothstep(0.12, 0.36, D));
Ut = lerp(Ut, Svidd.rgb * lerp(0.8, 1.15, Korn), smoothstep(0.34, 0.50, D));
float3 Kull = Aske.rgb * lerp(1.0, 1.35, smoothstep(0.48, 0.52, Flekk)) * lerp(0.85, 1.12, Korn);
Ut = lerp(Ut, Kull, smoothstep(0.54, 0.59, Rufs));
return Ut * lerp(1.0, 0.68, smoothstep(0.82, 0.86, Rufs));
""", f3, {"P": plass, "Farge": bakkefarge(mat, plass, 1.0), "Ild": ild, "Aske": farge(mat, "Aske", srgb("42302A"), 2500, "Brann"),
          "Svidd": farge(mat, "Svidd", srgb("7A5630"), 2900, "Brann"), "Gyllen": farge(mat, "Gyllen", srgb("B08C3C"), 3100, "Brann")},
                    "Bakke med aske"), MP.MP_BASE_COLOR)
    koble_ut(custom(mat, "return Glo.rgb * Ild.g;", f3, {"Ild": ild, "Glo": farge(mat, "Glo", srgb("FF7A38"), 2700, "Brann")},
                    "Glød i bakken"), MP.MP_EMISSIVE_COLOR)
    konstant(mat, 0.95, MP.MP_ROUGHNESS)
    konstant(mat, 0.1, MP.MP_SPECULAR)
    ferdig(mat)


# Instansdata: 0 = bakkens høyde, 1 = tuens høyde.
def lag_gress():
    mat = hent_materiale("M_Gress")
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("tangent_space_normal", False)
    f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
    f1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
    plass = verdensplass(mat, -2000, 0)
    fot = node(mat, unreal.MaterialExpressionPerInstanceCustomData, -2000, 200, data_index=0, const_default_value=0.0)
    tall = node(mat, unreal.MaterialExpressionPerInstanceCustomData, -2000, 300, data_index=1, const_default_value=50.0)
    hoyde = custom(mat, "return saturate((P.z - Fot) / max(Tall, 1.0));", f1, {"P": plass, "Fot": fot, "Tall": tall}, "Hoyde i tua")
    # Regnes per punkt, ikke per piksel. Tuppene er lysere enn bakken.
    bunn = bakkefarge(mat, plass, 0.0)
    ild = brann(mat, plass, "return float2(S.Svidd(P.xy, B.rgb), B.g * smoothstep(0.1, 0.5, S.Svidd(P.xy, B.rgb)));", "Brent gress")
    roed = farge(mat, "Roed", srgb("E8501E"), 2900, "Brann")
    gul = farge(mat, "Gul", srgb("FFC95C"), 3100, "Brann")
    rgb = custom(mat, """
float3 Groent = Bunn * lerp(0.62, 1.0, H) + Tupp.rgb * (H * H * 0.36);
// Samme trinn som i bakken, med lyse tupper.
float D = Ild.r;
float3 Ut = lerp(Groent, Gyllen.rgb * lerp(0.6, 1.25, H), 0.9 * smoothstep(0.12, 0.36, D));
Ut = lerp(Ut, Svidd.rgb * lerp(0.6, 1.3, H), smoothstep(0.34, 0.50, D));
Ut = lerp(Ut, Aske.rgb * lerp(0.75, 1.5, H), smoothstep(0.54, 0.62, D));
return lerp(Ut, lerp(Roed.rgb, Gul.rgb, saturate(H * 1.5 - 0.25)), Ild.g * 0.45);
""", f3, {"Bunn": bunn, "H": hoyde, "Ild": ild, "Aske": farge(mat, "Aske", srgb("42302A"), 2500, "Brann"),
          "Svidd": farge(mat, "Svidd", srgb("7A5630"), 3300, "Brann"), "Gyllen": farge(mat, "Gyllen", srgb("B08C3C"), 3500, "Brann"), "Roed": roed, "Gul": gul, "Tupp": farge(mat, "Tupp", srgb("C9DC6A"), 1900, "Bakke")}, "Gressfarge")
    mellom = node(mat, unreal.MaterialExpressionVertexInterpolator, -200, 0)
    koble(rgb, mellom, "")
    koble_ut(mellom, MP.MP_BASE_COLOR)
    # Gresset gløder i ilden. Selve flammene tegnes av AMeadowManager.
    flamme = custom(mat, """
float Blaff = 0.6 + 0.4 * sin(Tid * 11.0 + P.x * 0.045 + 1.7 * sin(P.y * 0.038 + Tid * 5.0));
return lerp(Roed.rgb, Gul.rgb, saturate(H * 1.5 - 0.25)) * (0.45 * Ild.g * Blaff * smoothstep(0.05, 0.5, H));
""", f3, {"P": plass, "Tid": node(mat, unreal.MaterialExpressionTime, -1300, 950), "H": hoyde, "Ild": ild,
          "Roed": roed, "Gul": gul}, "Flammer i gresset")
    flammemellom = node(mat, unreal.MaterialExpressionVertexInterpolator, -200, 200)
    koble(flamme, flammemellom, "")
    koble_ut(flammemellom, MP.MP_EMISSIVE_COLOR)
    maske = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, 700, parameter_name="Maske",
                 texture=EAL.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
    koble_ut(maske, MP.MP_OPACITY_MASK, "R")
    koble_ut(node(mat, unreal.MaterialExpressionConstant3Vector, -700, 900, constant=unreal.LinearColor(0, 0, 1, 1)), MP.MP_NORMAL)
    vind = custom(mat, """
float2 D = normalize(float2(0.8, 0.6));
float Fase = dot(P.xy, D) / 260.0;
float Kast = 0.55 + 0.45 * sin(Fase * 0.35 - Tid * 0.9);
float Sving = sin(Fase - Tid * 2.4) * Kast + 0.35 * sin(P.x * 0.05 + P.y * 0.037 + Tid * 5.0);
float2 Ut = D * (Sving * 9.0 + 5.0 * Kast);
float2 Fra = P.xy - Spiller.xy;
float Avstand = length(Fra);
Ut += Fra / max(Avstand, 1.0) * saturate(1.0 - Avstand / 120.0) * 38.0;
float3 Flytt = float3(Ut, -length(Ut) * 0.35) * (H * H);
// Svidde strå blir korte, men noen stubber står igjen i kullet.
return lerp(Flytt, float3(0.0, 0.0, Fot - P.z), 0.60 * smoothstep(0.34, 0.60, Ild.r) + 0.26 * smoothstep(0.66, 0.95, Ild.r));
""", f3, {"P": plass, "Tid": node(mat, unreal.MaterialExpressionTime, -1300, 900), "H": hoyde, "Fot": fot, "Ild": ild,
          "Spiller": farge(mat, "Spiller", unreal.LinearColor(0, 0, -10000, 0), 2100, "Vind")}, "Vind")
    koble_ut(vind, MP.MP_WORLD_POSITION_OFFSET)
    konstant(mat, 0.9, MP.MP_ROUGHNESS)
    konstant(mat, 0.1, MP.MP_SPECULAR)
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
    for fil in ("Materialer/M_Toon.uasset", "Materialer/M_ToonInstanced.uasset", "Materialer/PP_Toon.uasset", "Materialer/M_ToonVertex.uasset", "Materialer/M_Bue.uasset",
                "Materialer/M_ToonFigur.uasset", "Materialer/M_Bakke.uasset", "Materialer/M_Gress.uasset", "Kart/Arena.umap"):
        sti = os.path.join(rot, fil)
        if not os.path.isfile(sti):
            feil("mangler på disk: " + sti)
        unreal.log("LAG_INNHOLD ok: %s (%d byte)" % (sti, os.path.getsize(sti)))


lag_toon()
lag_toon_instanced()
lag_toon_vertex()
lag_bue()
lag_toon_figur()
lag_pp()
lag_bakke()
lag_gress()
lag_kart()
sjekk_disk()
unreal.log("LAG_INNHOLD FERDIG")

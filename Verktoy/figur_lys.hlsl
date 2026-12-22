// Anime-lyset paa figurene. Maske: R = hud (0.5) og ansikt (1), G = haar, B = kroker som skal vaere moerke.
// Gir farge i rgb og roughness i a, som PP_Toon leser som glowstyrke. Konstantene 16 og 0.25 er GLOW_MAKS og GlowGain der.
const float3 Lum = float3(0.2126, 0.7152, 0.0722);
float3 Nn = normalize(N);
float3 Vn = normalize(V);
float Hud = saturate(Maske.r * 2.0);
float Ansikt = saturate(Maske.r * 2.0 - 1.0);
float Haar = saturate(Maske.g);
float Stoff = saturate(1.0 - Hud - Haar);
float Krok = Maske.b;

// Lys og skygge i to trinn, mykest paa huden. Ansiktet holdes nesten uten skygge.
float Mot = dot(Nn, normalize(Sol.xyz)) * 0.5 + 0.5;
float H = Mot - (1.0 - Krok) * 0.30;
float Myk = 0.05 + 0.05 * Hud;
float Lit = smoothstep(0.50 - Myk, 0.50 + Myk, H);
Lit = lerp(Lit, 1.0, Ansikt * 0.88);
float3 Skygge = Hud * float3(0.88, 0.63, 0.60) + Haar * float3(0.62, 0.60, 0.84) + Stoff * float3(0.56, 0.54, 0.74);
Skygge *= 0.82 + 0.18 * smoothstep(0.10, 0.30, H);

// Lysere enn teksturen, men med myk topp, saa hvitt stoff og hud ikke brenner ut.
float3 C = max(lerp(dot(Farge, Lum).xxx, Farge, (1.04 + 0.10 * Hud) * Metning), 0.0) * (1.22 - 0.12 * Hud);
C = C > 0.75 ? 0.75 + 0.25 * (1.0 - exp(-(C - 0.75) / 0.25)) : C;
C *= lerp(Skygge, 1.0.xxx, Lit);

// Glans i haaret og lys kant mot sola.
float Glans = smoothstep(0.955, 0.985, dot(Nn, normalize(Vn + float3(0.0, 0.0, 0.9)))) * Haar * Lit * GlansStyrke;
C += Glans * float3(0.16, 0.15, 0.17);
float Rand = smoothstep(0.62, 0.80, 1.0 - saturate(dot(Nn, Vn))) * smoothstep(0.35, 0.75, Mot) * (1.0 - Ansikt) * Krok;
Rand *= 1.0 - Flat * smoothstep(0.35, 0.75, Nn.z);
C += Rand * Kant * float3(0.34, 0.32, 0.30) * (0.35 + C);

// Ingen strek midt i ansiktet.
float Glow = lerp(0.38, 0.50, Ansikt);
C /= 1.0 + 0.25 * Glow;
return float4(lerp(saturate(C), 1.0.xxx, saturate(Blink)), 1.0 - Glow / 16.0);

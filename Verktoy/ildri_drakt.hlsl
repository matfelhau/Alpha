// Den midlertidige figurens drakt, regnet i hvilestillingen til mannequinen.
// X = hennes venstre, Y = framover, Z = opp, i centimeter. Fargene er lineaere.
const float3 White = float3(0.879, 0.879, 0.930);
const float3 Black = float3(0.017, 0.016, 0.027);
const float3 Blue = float3(0.069, 0.122, 0.479);
const float3 Metal = float3(0.527, 0.323, 0.147);
const float3 Iris = float3(0.095, 0.085, 0.56);
float ax = abs(P.x);
float3 C = Skin.rgb;

// Arm: avstand langs linjen skulder -> haandledd. Bare skuldre, loese ermer nedover.
float2 S = float2(16.0, 143.0);
float2 D = normalize(float2(45.5, 105.4) - S);
float2 R = float2(ax, P.z) - S;
float T = dot(R, D);
float W = abs(dot(R, float2(-D.y, D.x)));
bool Arm = T > -6.0 && ax > 13.0 && P.z > 70.0 && W < (T > 40.0 ? 18.0 : 9.0);

if (Arm)
{
	if (T > 12.0 && T < 46.0) { C = T < 14.0 ? Blue : (T < 15.5 ? Black : White); }
}
else if (P.z < 30.0)
{
	// Stoevletter
	C = P.z < 4.0 ? Black : White;
	if (P.z > 12.0 && P.z < 16.0) { C = Black; }
	if (P.z > 25.0) { C = P.z > 28.0 ? Black : Blue; }
}
else if (P.z < 80.0)
{
	// Ett moerkt stroempebein (hoeyre), ett bart
	if (P.x < 0.0 && P.z < 74.0) { C = P.z > 71.0 ? Blue : Black; }
}
else if (P.z < 97.0)
{
	C = Black;
}
else if (P.z < 101.5)
{
	C = (P.y > 0.0 && ax < 3.4) || (ax > 8.0 && ax < 9.5) ? Metal : Black;
}
else if (P.z < 143.0)
{
	// Hvit overdel med smale blaa linjer og svart midtfelt
	C = White;
	if (P.y > 0.0 && ax < 2.6) { C = Black; }
	if (ax > 7.0 && ax < 8.3) { C = Blue; }
	if (P.z > 138.0 && ax > 11.5) { C = Skin.rgb; }
}
else if (P.z < 157.0)
{
	// Hoey, svart krage. Skuldrene er bare.
	if (ax < 9.0) { C = Black; }
	if (P.z > 155.8 && ax < 9.0) { C = Metal; }
}
else if (P.y > 0.0 && P.z > 158.0)
{
	// Ansikt: store oeyne, bryn, munn og litt roedme i kinnene
	float2 E = float2(ax - 3.3, P.z - 168.6);
	if (length((float2(ax, P.z) - float2(4.9, 165.4)) / float2(1.4, 0.7)) < 1.0) { C = lerp(Skin.rgb, Red.rgb, 0.16); }
	if (length(E / float2(1.75, 1.9)) < 1.0) { C = float3(1.0, 1.0, 1.0); }
	if (length((E - float2(-0.1, -0.1)) / float2(1.2, 1.75)) < 1.0) { C = Iris; }
	if (length((E - float2(-0.1, -0.9)) / float2(0.8, 0.7)) < 1.0) { C = float3(0.25, 0.27, 0.9); }
	if (length((E - float2(-0.1, 0.2)) / float2(0.55, 0.9)) < 1.0) { C = Black; }
	if (length((float2(P.x > 0.0 ? E.x : -E.x, E.y) - float2(0.4, 0.8)) / float2(0.4, 0.45)) < 1.0) { C = float3(1.0, 1.0, 1.0); }
	float Lash = 1.75 - 0.28 * E.x * E.x;
	if (abs(E.x) < 2.2 && E.y > Lash - 0.1 && E.y < Lash + 0.55) { C = Black; }
	float Brow = 3.6 - 0.12 * E.x * E.x;
	if (abs(E.x) < 1.9 && abs(E.y - Brow) < 0.2) { C = float3(0.22, 0.2, 0.36); }
	if (ax < 1.2 && abs(P.z - (162.6 + 0.25 * ax * ax)) < 0.18) { C = Red.rgb * 0.5; }
}
return C;

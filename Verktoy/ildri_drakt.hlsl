// Regnes i hvilestillingen til mannequinen. Leddene staar i loggen (LogIldri) naar spillet starter.
// X = hennes venstre, Y = framover, Z = opp, i centimeter.
float ax = abs(P.x);
float3 C = Navy.rgb;

// Arm: avstand langs linjen skulder -> haandledd
float2 S = float2(16.0, 143.0);
float2 D = normalize(float2(45.5, 105.4) - S);
float2 R = float2(ax, P.z) - S;
float T = dot(R, D);
float W = abs(dot(R, float2(-D.y, D.x)));
bool Arm = T > -6.0 && ax > 13.0 && P.z > 70.0 && W < (T > 40.0 ? 18.0 : 9.0);

if (Arm)
{
	if (P.x > 0.0) { C = T > 46.0 ? Navy.rgb : (T > 43.0 ? Gold.rgb : (T > 22.0 ? Cream.rgb : Navy.rgb)); }
	else { C = T > 46.0 ? Navy.rgb : (T > 27.0 ? Gold.rgb : (T < 8.0 ? Gold.rgb : Navy.rgb)); }
}
else if (P.z < 48.0)
{
	// Stoevler
	C = P.z < 4.0 ? Navy.rgb : Cream.rgb;
	if (P.z > 45.0) { C = Gold.rgb; }
	if (P.z > 17.0 && P.z < 20.0) { C = Navy.rgb; }
}
else if (P.z < 92.0)
{
	C = Navy.rgb;
}
else if (P.z < 97.0)
{
	C = (ax < 3.6 && P.y > 0.0) ? Gold.rgb : Red.rgb;
}
else if (P.z < 149.0)
{
	// Vest med gullkant og aapen hals
	C = ax > 5.5 ? Cream.rgb : Navy.rgb;
	if (ax > 5.5 && ax < 6.6) { C = Gold.rgb; }
	if (P.z > 142.5 && ax < 5.5 && P.y > 0.0) { C = Skin.rgb; }
}
else
{
	C = Skin.rgb;
	if (P.y > 0.0 && P.z > 158.0)
	{
		// Ansikt: store oeyne, bryn, munn og litt roedme i kinnene
		float2 E = float2(ax - 3.3, P.z - 168.6);
		if (length((float2(ax, P.z) - float2(4.9, 165.4)) / float2(1.5, 0.8)) < 1.0) { C = lerp(Skin.rgb, Red.rgb, 0.22); }
		if (length(E / float2(1.75, 1.9)) < 1.0) { C = Cream.rgb; }
		if (length((E - float2(-0.1, -0.1)) / float2(1.15, 1.75)) < 1.0) { C = lerp(Gold.rgb, Red.rgb, 0.55); }
		if (length((E - float2(-0.1, 0.2)) / float2(0.6, 1.0)) < 1.0) { C = Navy.rgb; }
		if (length((float2(P.x > 0.0 ? E.x : -E.x, E.y) - float2(0.4, 0.8)) / float2(0.4, 0.45)) < 1.0) { C = Cream.rgb; }
		float Lash = 1.75 - 0.28 * E.x * E.x;
		if (abs(E.x) < 2.2 && E.y > Lash - 0.1 && E.y < Lash + 0.55) { C = Navy.rgb; }
		float Brow = 3.6 - 0.12 * E.x * E.x;
		if (abs(E.x) < 1.9 && abs(E.y - Brow) < 0.22) { C = Red.rgb * 0.5; }
		if (ax < 1.3 && abs(P.z - (162.6 + 0.25 * ax * ax)) < 0.2) { C = Red.rgb * 0.5; }
	}
}
return C;

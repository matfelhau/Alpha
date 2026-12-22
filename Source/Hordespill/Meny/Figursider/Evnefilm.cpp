#include "Evnefilm.h"

#include "SideTegning.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	/** Kameraet staar paa skraa, saa sirkler paa bakken er flate. */
	constexpr float Flat = 0.62f;
	constexpr float RingSpeed = 460.f;
	constexpr float RingReach = 235.f;
	constexpr float BurstReach = 300.f;
	constexpr float Beat = 0.6f;
	constexpr float TrailFrom = -330.f;
	constexpr float TrailTo = 330.f;
	constexpr float BlastReach = 290.f;
	constexpr float BlastSpeed = 380.f;
	constexpr float GardenReach = 175.f;
	constexpr float StormReach = 130.f;
	constexpr float StormTime = 1.9f;
	constexpr int32 NumFlowers = 9;

	bool IsSweep(FName Ability) { return Ability == TEXT("RadiantArc") || Ability == TEXT("Reap") || Ability == TEXT("FlareKick") || Ability == TEXT("Nightfall") || Ability == TEXT("BorrowedTime"); }
	bool IsTrail(FName Ability) { return Ability == TEXT("Trail") || Ability == TEXT("WildfireDash"); }
	bool IsStorm(FName Ability) { return Ability == TEXT("GoldenHour"); }
	/** Fiendene den dreper, blir til blomster. */
	bool LeavesFlowers(FName Ability) { return Ability == TEXT("Reap") || Ability == TEXT("PetalRing"); }
	/** Fiendene staar merket igjen i stedet for aa doe. */
	bool IsHolding(FName Ability) { return Ability == TEXT("Overgrowth") || Ability == TEXT("SafeGarden") || Ability == TEXT("Stillwater") || Ability == TEXT("BorrowedTime"); }
	/** Alle som er merket, smeller. */
	bool IsBlast(FName Ability) { return Ability == TEXT("Flashpoint") || Ability == TEXT("FirstFrost") || Ability == TEXT("Midnight") || Ability == TEXT("FinalPage"); }
	/** Sekunder hun bruker paa strekket. */
	float GetTrailTime(FName Ability) { return Ability == TEXT("WildfireDash") ? 0.35f : 1.7f; }
	bool IsGarden(FName Ability) { return Ability == TEXT("Overgrowth") || Ability == TEXT("Harvest"); }

	struct FSweep
	{
		float Time;
		/** Radianer, 0 = til hoeyre. */
		float Facing;
		float Arc;
		float Radius;
	};

	TArray<FSweep> GetSweeps(FName Ability)
	{
		if (Ability == TEXT("Reap")) { return { { 0.7f, 0.2f, 3.3f, 250.f }, { 1.9f, 3.3f, 3.3f, 250.f } }; }
		if (Ability == TEXT("FlareKick")) { return { { 0.6f, -0.2f, 2.1f, 220.f }, { 1.3f, 0.7f, 2.1f, 220.f }, { 2.f, 2.9f, 2.1f, 220.f } }; }
		// Samme vifte igjen som et ekko, og den naar litt lenger.
		if (Ability == TEXT("Nightfall")) { return { { 0.6f, -0.2f, 1.9f, 150.f }, { 1.9f, -0.2f, 1.9f, 270.f } }; }
		if (Ability == TEXT("BorrowedTime")) { return { { 0.6f, -0.2f, 1.9f, 250.f }, { 1.25f, 2.1f, 1.9f, 250.f }, { 1.9f, 4.2f, 1.9f, 250.f } }; }
		return { { 0.5f, -0.3f, 2.3f, 190.f }, { 1.15f, 2.6f, 2.3f, 190.f }, { 1.8f, 0.9f, 3.6f, 235.f } };
	}

	struct FRing
	{
		float Time;
		float Reach;
	};

	TArray<FRing> GetRings(FName Ability)
	{
		if (Ability == TEXT("Burst")) { return { { 0.8f, BurstReach } }; }
		if (Ability == TEXT("Encore")) { return { { 0.8f, RingReach }, { 0.95f, RingReach }, { 1.1f, RingReach }, { 1.25f, RingReach }, { 1.4f, RingReach } }; }
		if (Ability == TEXT("PetalRing")) { return { { 0.4f, RingReach }, { 1.4f, RingReach } }; }
		TArray<FRing> Rings;
		if (Ability != TEXT("PowerChord") && Ability != TEXT("Drop")) { return Rings; }
		// Drop blir stoerre for hvert treff paa takten.
		for (int32 Index = 0; Index < 4; ++Index) { Rings.Add({ 0.4f + Beat * Index, Ability == TEXT("Drop") ? 130.f + 45.f * Index : RingReach * 0.8f }); }
		return Rings;
	}

	FVector2f GetFlower(int32 Index)
	{
		const float Angle = 2.4f * Index;
		return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (70.f + 21.f * Index);
	}

	float GetFlowerTime(FName Ability, int32 Index) { return Ability == TEXT("Harvest") ? 0.9f + 0.13f * Index : 0.5f + 0.05f * Index; }

	constexpr int32 NumDrops = 5;
	constexpr float RainReach = 92.f;
	FVector2f GetCloud(int32 Drop) { const float Angle = 2.4f * Drop + 0.4f; return FVector2f(FMath::Cos(Angle) * 170.f, FMath::Sin(Angle) * 135.f); }
	float GetRainTime(int32 Drop) { return 0.45f + 0.42f * Drop; }

	constexpr int32 NumStrokes = 3;
	constexpr float StrokeReach = 290.f;
	constexpr float StrokeWidth = 48.f;
	float GetStrokeTime(int32 Stroke) { return 0.5f + 0.7f * Stroke; }
	FVector2f GetStrokeWay(int32 Stroke) { const float Angle = -0.35f + 2.2f * Stroke; return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)); }

	/** Kopien av henne, som sprekker. */
	const FVector2f Double(150.f, -40.f);
	constexpr float DoubleTime = 1.7f;
	constexpr float LureReach = 235.f;
	const FLinearColor BlackInk(0.012f, 0.008f, 0.02f);

	/** Hun gaar ringen rundt og ender der hun begynte. */
	constexpr float LakeReach = 190.f;
	constexpr float LakeTime = 1.7f;
	FVector2f GetWalk(float Share) { return FVector2f(FMath::Cos(UE_TWO_PI * Share), FMath::Sin(UE_TWO_PI * Share)) * LakeReach; }

	/** Stormen feier fra venstre mot hoeyre, foran og bak henne. */
	FVector2f GetStorm(float Time)
	{
		const float Share = FMath::Clamp((Time - 0.6f) / StormTime, 0.f, 1.f);
		return FVector2f(FMath::Lerp(-260.f, 290.f, Share), 95.f * FMath::Sin(UE_TWO_PI * Share));
	}

	/** Fra bakken til flaten. */
	FVector2f ToView(const FVector2f& Center, const FVector2f& Ground) { return Center + FVector2f(Ground.X, Ground.Y * Flat); }

	void DrawArc(const FPen& Pen, const FVector2f& Center, const FSweep& Sweep, float Share, const FLinearColor& Tint)
	{
		const float From = Sweep.Facing - 0.5f * Sweep.Arc;
		const float Head = From + Sweep.Arc * FMath::Min(1.f, Share);
		const float Fade = 1.f - FMath::Clamp((Share - 1.f) / 1.2f, 0.f, 1.f);
		for (int32 Line = 0; Line < 5; ++Line)
		{
			TArray<FVector2f> Points;
			for (int32 Step = 0; Step <= 24; ++Step)
			{
				const float Angle = FMath::Lerp(From, Head, Step / 24.f);
				const float Thin = FMath::Sin(UE_PI * Step / 24.f);
				Points.Add(ToView(Center, FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (Sweep.Radius - 13.f * Line * Thin)));
			}
			RundeTegning::Stroke(Pen, Points, (Line == 0 ? Cream() : Tint).CopyWithNewOpacity((1.f - 0.17f * Line) * Fade * Pen.Fade), Line == 0 ? 3.f : 9.f);
		}
	}

	void DrawFlower(const FPen& Pen, const FVector2f& Center, float Size, const FLinearColor& Tint)
	{
		for (int32 Petal = 0; Petal < 5; ++Petal)
		{
			const float Angle = UE_TWO_PI * Petal / 5.f;
			DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * (Size * 0.62f), Size * 0.5f, Tint.CopyWithNewOpacity(Pen.Fade));
		}
		DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Size * 0.36f, Cream(Pen.Fade));
	}
}

bool Evnefilm::Knows(FName Ability)
{
	return IsSweep(Ability) || IsGarden(Ability) || IsTrail(Ability) || IsStorm(Ability) || IsBlast(Ability) || Ability == TEXT("Drizzle") || Ability == TEXT("Stillwater") || Ability == TEXT("SafeGarden") || Ability == TEXT("LongStroke") || Ability == TEXT("SecondDraft") || Ability == TEXT("Fireball") || GetRings(Ability).Num() > 0;
}

FVector2f Evnefilm::GetEnemy(int32 Index)
{
	// Gyllen vinkel sprer dem jevnt uten et synlig moenster.
	const float Angle = 2.39996f * Index + 0.4f;
	const float Distance = 95.f + 11.5f * Index;
	return FVector2f(FMath::Cos(Angle) * Distance * 1.25f, FMath::Sin(Angle) * Distance);
}

float Evnefilm::GetHitTime(FName Ability, const FVector2f& Offset)
{
	const float Distance = Offset.Size();
	if (IsSweep(Ability))
	{
		for (const FSweep& Sweep : GetSweeps(Ability))
		{
			const float Away = FMath::Abs(FMath::FindDeltaAngleRadians(Sweep.Facing, FMath::Atan2(Offset.Y, Offset.X)));
			if (Distance <= Sweep.Radius + 14.f && Away <= 0.5f * Sweep.Arc) { return Sweep.Time + 0.1f; }
		}
		return -1.f;
	}
	if (IsGarden(Ability))
	{
		for (int32 Index = 0; Index < NumFlowers; ++Index)
		{
			if (FVector2f::Distance(Offset, GetFlower(Index)) < 78.f) { return GetFlowerTime(Ability, Index) + (Ability == TEXT("Harvest") ? 0.08f : 0.45f); }
		}
		return -1.f;
	}
	if (Ability == TEXT("LongStroke"))
	{
		for (int32 Stroke = 0; Stroke < NumStrokes; ++Stroke)
		{
			const FVector2f Way = GetStrokeWay(Stroke);
			const float Along = Offset.X * Way.X + Offset.Y * Way.Y;
			const float Beside = FMath::Abs(Offset.X * Way.Y - Offset.Y * Way.X);
			if (Along > 0.f && Along < StrokeReach && Beside < StrokeWidth + 12.f) { return GetStrokeTime(Stroke) + 0.2f * Along / StrokeReach; }
		}
		return -1.f;
	}
	if (Ability == TEXT("SecondDraft")) { return FVector2f::Distance(Offset, Double) < LureReach ? DoubleTime : -1.f; }
	if (Ability == TEXT("FinalPage")) { return Distance <= BlastReach ? 1.7f : -1.f; }
	if (Ability == TEXT("Midnight")) { return Distance <= BlastReach ? 1.4f : -1.f; }
	if (IsBlast(Ability)) { return Distance <= BlastReach ? (Ability == TEXT("FirstFrost") ? 1.2f + Distance / 900.f : 0.7f + Distance / BlastSpeed) : -1.f; }
	if (Ability == TEXT("Stillwater")) { return Distance < LakeReach ? LakeTime + 0.1f : -1.f; }
	if (Ability == TEXT("Drizzle"))
	{
		for (int32 Drop = 0; Drop < NumDrops; ++Drop)
		{
			if (FVector2f::Distance(Offset, GetCloud(Drop)) < RainReach) { return GetRainTime(Drop) + 0.2f; }
		}
		return -1.f;
	}
	if (Ability == TEXT("SafeGarden")) { return Distance > 0.75f * GardenReach && Distance < 1.35f * GardenReach ? 1.f : -1.f; }
	if (IsStorm(Ability))
	{
		for (int32 Step = 0; Step <= 40; ++Step)
		{
			const float Time = 0.6f + StormTime * Step / 40.f;
			if (FVector2f::Distance(Offset, GetStorm(Time)) < 0.8f * StormReach) { return Time; }
		}
		return -1.f;
	}
	if (IsTrail(Ability))
	{
		if (FMath::Abs(Offset.Y) > 62.f || Offset.X < TrailFrom || Offset.X > TrailTo) { return -1.f; }
		return 0.3f + GetTrailTime(Ability) * (Offset.X - TrailFrom) / (TrailTo - TrailFrom) + 0.35f;
	}
	if (Ability == TEXT("Fireball"))
	{
		// En ildkule per fiende, de naermeste foerst.
		for (int32 Shot = 0; Shot < 4; ++Shot)
		{
			if (Offset == GetEnemy(Shot)) { return 0.4f + 0.6f * Shot + Distance / 420.f; }
		}
		return -1.f;
	}
	for (const FRing& Ring : GetRings(Ability))
	{
		if (Distance <= Ring.Reach) { return Ring.Time + Distance / RingSpeed; }
	}
	return -1.f;
}

void Evnefilm::Draw(const RundeTegning::FPen& Pen, FName Ability, float Time, const FVector2f& Place, const FVector2f& Size, const FLinearColor& Tint)
{
	const FVector2f Center = Place + Size * 0.5f;
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, FLinearColor(0.05f, 0.13f, 0.07f, Pen.Fade), FLinearColor(0.10f, 0.20f, 0.07f, Pen.Fade), false);
	for (int32 Blade = 0; Blade < 90; ++Blade)
	{
		const FVector2f Spot = Place + FVector2f(FMath::Frac(0.618f * Blade + 0.13f) * (Size.X - 24.f) + 12.f, FMath::Frac(0.3819f * Blade * 1.7f + 0.31f) * (Size.Y - 32.f) + 22.f);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Spot, FVector2f(2.5f, 9.f), FLinearColor(0.22f, 0.36f, 0.12f, 0.55f * Pen.Fade));
	}
	const bool bTrail = IsTrail(Ability);
	const float Along = bTrail ? FMath::Clamp((Time - 0.3f) / GetTrailTime(Ability), 0.f, 1.f) : 0.f;
	const FVector2f Player = Ability == TEXT("Stillwater") ? GetWalk(FMath::Clamp(Time / LakeTime, 0.f, 1.f)) : bTrail ? FVector2f(FMath::Lerp(TrailFrom, TrailTo, Along), 0.f) : FVector2f(0.f, 0.f);
	const FPen Ground = Above(Pen, 2);
	const float End = 1.f - FMath::Clamp((Time - Length + 0.45f) / 0.35f, 0.f, 1.f);

	if (bTrail)
	{
		constexpr int32 Patches = 22;
		for (int32 Patch = 0; Patch <= Patches * Along; ++Patch)
		{
			const FVector2f Spot = ToView(Center, FVector2f(FMath::Lerp(TrailFrom, TrailTo, static_cast<float>(Patch) / Patches), 0.f));
			const float Flicker = 0.75f + 0.25f * FMath::Sin(Time * 9.f + 1.7f * Patch);
			DrawGlow(Ground, Spot, FVector2f(62.f, 44.f) * Flicker, Tint.CopyWithNewOpacity(0.8f * End));
			DrawDiamond(Ground.Out, Ground.Layer + 1, Ground.Geometry, Spot - FVector2f(0.f, 10.f * Flicker), 9.f * Flicker, Tint.CopyWithNewOpacity(0.9f * End * Pen.Fade));
		}
	}
	for (int32 Index = 0; IsGarden(Ability) && Index < NumFlowers; ++Index)
	{
		const FVector2f Spot = ToView(Center, GetFlower(Index));
		const float Since = Time - GetFlowerTime(Ability, Index);
		if (Ability == TEXT("Harvest"))
		{
			if (Since < 0.f) { DrawFlower(Ground, Spot, 19.f * FMath::Min(1.f, Time * 4.f), Tint); continue; }
			if (Since < 0.45f)
			{
				const float Share = Since / 0.45f;
				DrawGlow(Ground, Spot, FVector2f(100.f, 66.f) * (0.5f + Share), Tint.CopyWithNewOpacity(1.f - Share));
				DrawEllipse(Ground, Spot, FVector2f(88.f, 88.f * Flat) * Share, Tint.CopyWithNewOpacity(1.f - Share), 5.f);
			}
			continue;
		}
		const float Grown = FMath::SmoothStep(0.f, 0.6f, Since) * End;
		if (Grown <= 0.f) { continue; }
		DrawGlow(Ground, Spot, FVector2f(84.f, 54.f) * Grown, Tint.CopyWithNewOpacity(0.5f));
		DrawEllipse(Ground, Spot, FVector2f(74.f, 74.f * Flat) * Grown, Tint.CopyWithNewOpacity(0.6f * Grown), 2.5f);
		DrawFlower(Ground, Spot, 19.f * Grown, Tint);
	}

	if (Ability == TEXT("SafeGarden"))
	{
		const float Grown = FMath::SmoothStep(0.4f, 1.f, Time) * End;
		DrawGlow(Ground, Center, FVector2f(GardenReach, GardenReach * Flat) * (1.15f * Grown), Tint.CopyWithNewOpacity(0.45f));
		DrawEllipse(Ground, Center, FVector2f(GardenReach, GardenReach * Flat) * Grown, Tint.CopyWithNewOpacity(0.8f * Grown), 4.f);
		for (int32 Index = 0; Grown > 0.f && Index < 14; ++Index)
		{
			const float Angle = UE_TWO_PI * Index / 14.f;
			DrawFlower(Ground, ToView(Center, FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (GardenReach * Grown)), 14.f * Grown, Tint);
		}
	}
	for (int32 Stroke = 0; Ability == TEXT("LongStroke") && Stroke < NumStrokes; ++Stroke)
	{
		const float Since = Time - GetStrokeTime(Stroke);
		if (Since <= 0.f || Since > 0.95f) { continue; }
		const FVector2f Tip = GetStrokeWay(Stroke) * (StrokeReach * FMath::Min(1.f, Since / 0.2f));
		const float Shown = 1.f - FMath::Clamp((Since - 0.4f) / 0.55f, 0.f, 1.f);
		// Bred i midten og tynn i endene, som en pensel.
		constexpr int32 Bits = 48;
		for (int32 Bit = 0; Bit < Bits; ++Bit)
		{
			const float Wide = 2.f * StrokeWidth * Flat * FMath::Sin(UE_PI * (0.1f + 0.85f * Bit / Bits));
			RundeTegning::Stroke(Ground, { ToView(Center, Tip * (static_cast<float>(Bit) / Bits)), ToView(Center, Tip * ((Bit + 1.f) / Bits)) }, BlackInk.CopyWithNewOpacity(Shown * Pen.Fade), Wide);
		}
		RundeTegning::Stroke(Above(Pen, 4), { Center, ToView(Center, Tip) }, Tint.CopyWithNewOpacity(0.85f * Shown * Pen.Fade), 4.f);
	}
	if (Ability == TEXT("SecondDraft") && Time > 0.4f)
	{
		const FVector2f Spot = ToView(Center, Double);
		const FPen Top = Above(Pen, 36);
		const float Since = Time - DoubleTime;
		if (Since < 0.f)
		{
			DrawGlow(Ground, Spot, FVector2f(70.f, 46.f) * (1.f + 0.15f * FMath::Sin(8.f * Time)), Tint.CopyWithNewOpacity(0.7f));
			DrawDiamond(Top.Out, Top.Layer, Top.Geometry, Spot, 25.f, BlackInk.CopyWithNewOpacity(Pen.Fade));
			DrawDiamondLine(Top.Out, Top.Layer + 1, Top.Geometry, Spot, 25.f, Tint.CopyWithNewOpacity(Pen.Fade), 3.f);
		}
		else if (Since < 0.5f)
		{
			const float Share = Since / 0.5f;
			DrawGlow(Ground, Spot, FVector2f(LureReach, LureReach * Flat) * Share, Tint.CopyWithNewOpacity(1.f - Share));
			DrawEllipse(Top, Spot, FVector2f(LureReach, LureReach * Flat) * (0.75f * Share), Tint.CopyWithNewOpacity(1.f - Share), 6.f);
		}
	}
	if (Ability == TEXT("FinalPage"))
	{
		// En roed strek over hele siden, og saa er de borte.
		const float Share = FMath::Clamp((Time - 1.5f) / 0.2f, 0.f, 1.f);
		const float Shown = 1.f - FMath::Clamp((Time - 1.9f) / 0.4f, 0.f, 1.f);
		const FVector2f From = Center + FVector2f(-390.f, 95.f);
		if (Share > 0.f) { RundeTegning::Stroke(Above(Pen, 39), { From, From + FVector2f(780.f, -190.f) * Share }, Tint.CopyWithNewOpacity(Shown * Pen.Fade), 9.f); }
	}
	if (Ability == TEXT("Drizzle"))
	{
		for (int32 Drop = 0; Drop < NumDrops; ++Drop)
		{
			const float Since = Time - GetRainTime(Drop);
			if (Since < 0.f) { continue; }
			const FVector2f Spot = ToView(Center, GetCloud(Drop));
			const float Wet = FMath::Min(1.f, Since * 5.f) * End;
			DrawGlow(Ground, Spot, FVector2f(RainReach, RainReach * Flat) * 1.15f, Tint.CopyWithNewOpacity(0.5f * Wet));
			DrawEllipse(Ground, Spot, FVector2f(RainReach, RainReach * Flat) * (0.5f + 0.5f * Wet), Tint.CopyWithNewOpacity(0.55f * Wet), 2.f);
			for (int32 Streak = 0; Since < 0.75f && Streak < 16; ++Streak)
			{
				const FVector2f Side(FMath::Cos(2.4f * Streak), FMath::Sin(2.4f * Streak));
				const float Fall = FMath::Frac(Since * 3.2f + 0.618f * Streak);
				const FVector2f Tip = Spot + FVector2f(Side.X, Side.Y * Flat) * (RainReach * FMath::Sqrt(Streak / 16.f)) - FVector2f(0.f, 130.f * (1.f - Fall));
				RundeTegning::Stroke(Above(Pen, 37), { Tip - FVector2f(0.f, 24.f), Tip }, Tint.CopyWithNewOpacity(0.85f * (1.f - Since / 0.75f) * Pen.Fade), 2.5f);
			}
		}
	}
	if (Ability == TEXT("Stillwater"))
	{
		constexpr int32 NumPuddles = 18;
		for (int32 Puddle = 0; Puddle < NumPuddles; ++Puddle)
		{
			const float Share = static_cast<float>(Puddle) / NumPuddles;
			if (Time / LakeTime < Share) { break; }
			DrawGlow(Ground, ToView(Center, GetWalk(Share)), FVector2f(48.f, 30.f), Tint.CopyWithNewOpacity(0.75f * End));
		}
		const float Full = FMath::SmoothStep(LakeTime, LakeTime + 0.3f, Time) * End;
		DrawGlow(Ground, Center, FVector2f(LakeReach, LakeReach * Flat) * 1.25f, Tint.CopyWithNewOpacity(0.8f * Full));
		for (int32 Wave = 0; Full > 0.f && Wave < 3; ++Wave)
		{
			const float Out = FMath::Frac(0.5f * Time + Wave / 3.f);
			DrawEllipse(Ground, Center, FVector2f(LakeReach, LakeReach * Flat) * Out, Cream(0.5f * Full * (1.f - Out)), 2.f);
		}
		DrawEllipse(Ground, Center, FVector2f(LakeReach, LakeReach * Flat), Tint.CopyWithNewOpacity(Full), 4.f);
	}
	if (IsStorm(Ability))
	{
		// Blomstene staar i engen til stormen tar dem med seg.
		const float Gone = FMath::SmoothStep(0.25f, 0.7f, Time);
		for (int32 Index = 0; Index < NumFlowers; ++Index)
		{
			if (Gone < 1.f) { DrawFlower(Ground, ToView(Center, FMath::Lerp(GetFlower(Index), GetStorm(Time), Gone)), 17.f * FMath::Min(1.f, Time * 4.f), Tint); }
		}
	}

	for (int32 Index = 0; Index < NumEnemies; ++Index)
	{
		const FVector2f Stand = GetEnemy(Index);
		const float Hit = GetHitTime(Ability, Stand);
		const float Since = Hit < 0.f ? -1.f : Time - Hit;
		const bool bRooted = IsHolding(Ability);
		// De som ikke er truffet, kommer sakte naermere.
		const float Walk = 1.12f - 0.12f * FMath::Min(Since >= 0.f ? Hit : Time, Length) / Length;
		FVector2f Spot = Stand * Walk;
		// Kopien lokker dem til seg.
		if (Ability == TEXT("SecondDraft") && Hit >= 0.f) { Spot = FMath::Lerp(Spot, Double + (Stand - Double) * 0.4f, FMath::SmoothStep(0.5f, DoubleTime, Time)); }
		float Alive = FMath::Min(1.f, Time * 4.f) * End;
		if (Since >= 0.f && !bRooted)
		{
			Spot += Stand.GetSafeNormal() * (46.f * FMath::Min(1.f, Since * 5.f));
			Alive *= 1.f - FMath::Clamp((Since - 0.12f) / 0.3f, 0.f, 1.f);
			if (LeavesFlowers(Ability) && Since > 0.3f) { DrawFlower(Ground, ToView(Center, Spot), 16.f * FMath::Min(1.f, (Since - 0.3f) * 4.f) * End, Tint); }
		}
		const FVector2f Body = ToView(Center, Spot);
		if (IsBlast(Ability))
		{
			// De er merket foerst, og saa smeller de.
			if (Hit >= 0.f && Since < 0.f) { DrawGlow(Ground, Body, FVector2f(44.f, 40.f) * (0.8f + 0.2f * FMath::Sin(Time * 11.f + Index)), Tint.CopyWithNewOpacity(0.8f)); }
			if (Since >= 0.f && Since < 0.4f)
			{
				const float Share = Since / 0.4f;
				DrawGlow(Ground, Body, FVector2f(110.f, 74.f) * (0.4f + Share), Tint.CopyWithNewOpacity(1.f - Share));
				DrawEllipse(Ground, Body, FVector2f(84.f, 84.f * Flat) * Share, Cream(1.f - Share), 4.f);
			}
		}
		if (Alive <= 0.f) { continue; }
		// Etter dybden, saa den naermeste dekker den bak.
		const FPen Up = Above(Pen, 10 + FMath::Clamp(FMath::RoundToInt32((Body.Y - Place.Y) / 24.f), 0, 24));
		const bool bLit = Since >= 0.f && (Since < 0.14f || bRooted);
		DrawGlow(Ground, Body + FVector2f(0.f, 15.f), FVector2f(26.f, 11.f), Ink(0.9f * Alive));
		DrawDiamond(Up.Out, Up.Layer, Up.Geometry, Body, 19.f, FLinearColor(0.055f, 0.03f, 0.11f, Alive * Pen.Fade));
		DrawDiamondLine(Up.Out, Up.Layer + 1, Up.Geometry, Body, 19.f, (bLit ? Tint : FLinearColor(0.32f, 0.2f, 0.55f)).CopyWithNewOpacity(Alive * Pen.Fade), bLit ? 4.f : 2.f);
		for (const float Eye : { -5.f, 5.f }) { DrawDiamond(Up.Out, Up.Layer + 1, Up.Geometry, Body + FVector2f(Eye, -3.f), 3.f, FLinearColor(0.3f, 0.95f, 1.f, Alive * Pen.Fade)); }
	}

	const FPen Front = Above(Pen, 38);
	for (const FRing& Ring : GetRings(Ability))
	{
		const float Radius = (Time - Ring.Time) * RingSpeed;
		if (Radius <= 0.f || Radius > Ring.Reach * 1.35f) { continue; }
		const float Shown = 1.f - FMath::Clamp((Radius - Ring.Reach) / (0.35f * Ring.Reach), 0.f, 1.f);
		const float Now = FMath::Min(Radius, Ring.Reach);
		if (Ability == TEXT("PetalRing"))
		{
			for (int32 Petal = 0; Petal < 8; ++Petal)
			{
				const float Angle = UE_TWO_PI * Petal / 8.f + 4.f * (Time - Ring.Time);
				const FVector2f Spot = ToView(Center, FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Now);
				DrawGlow(Ground, Spot, FVector2f(40.f, 34.f), Tint.CopyWithNewOpacity(0.7f * Shown));
				DrawDiamond(Front.Out, Front.Layer, Front.Geometry, Spot, 15.f, Tint.CopyWithNewOpacity(Shown * Pen.Fade));
				DrawDiamond(Front.Out, Front.Layer + 1, Front.Geometry, Spot, 6.f, Cream(Shown * Pen.Fade));
			}
			continue;
		}
		DrawEllipse(Front, Center, FVector2f(Now, Now * Flat), Tint.CopyWithNewOpacity(Shown), 6.f);
		DrawEllipse(Front, Center, FVector2f(Now, Now * Flat) * 0.86f, Cream(0.6f * Shown), 2.f);
		DrawGlow(Ground, Center, FVector2f(Now, Now * Flat), Tint.CopyWithNewOpacity(0.3f * Shown));
	}
	for (const FSweep& Sweep : IsSweep(Ability) ? GetSweeps(Ability) : TArray<FSweep>())
	{
		const float Share = (Time - Sweep.Time) / 0.16f;
		if (Share > 0.f && Share < 2.2f) { DrawArc(Front, Center, Sweep, Share, Tint); }
	}
	for (int32 Shot = 0; Ability == TEXT("Fireball") && Shot < 4; ++Shot)
	{
		const FVector2f Target = GetEnemy(Shot);
		const float Share = (Time - 0.4f - 0.6f * Shot) / (GetHitTime(Ability, Target) - 0.4f - 0.6f * Shot);
		if (Share <= 0.f || Share > 1.f) { continue; }
		const FVector2f Spot = ToView(Center, Target * Share);
		DrawGlow(Front, Spot, FVector2f(46.f, 46.f), Tint);
		DrawDiamond(Front.Out, Front.Layer + 1, Front.Geometry, Spot, 13.f, Cream(Pen.Fade));
	}

	if (IsStorm(Ability) && Time > 0.5f)
	{
		const FVector2f Eye = GetStorm(Time);
		const float Power = FMath::SmoothStep(0.5f, 0.8f, Time) * (1.f - FMath::SmoothStep(0.6f + StormTime, 0.9f + StormTime, Time));
		DrawGlow(Ground, ToView(Center, Eye), FVector2f(StormReach, StormReach * Flat) * 1.3f, Gold(0.6f * Power));
		for (int32 Leaf = 0; Leaf < 34; ++Leaf)
		{
			// Bredere oppover, som en virvel.
			const float Height = FMath::Frac(0.618f * Leaf);
			const float Angle = 2.4f * Leaf + Time * (9.f - 4.f * Height);
			const float Reach = StormReach * (0.35f + 0.65f * Height);
			const FVector2f Spot = ToView(Center, Eye + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Reach) - FVector2f(0.f, 90.f * Height);
			DrawDiamond(Front.Out, Front.Layer, Front.Geometry, Spot, 5.f + 4.f * FMath::Frac(0.37f * Leaf), (Leaf % 3 == 0 ? Tint : Gold()).CopyWithNewOpacity(Power * Pen.Fade));
		}
	}

	const FVector2f Her = ToView(Center, Player);
	const FPen Up = Above(Pen, 36);
	DrawGlow(Ground, Her + FVector2f(0.f, 22.f), FVector2f(38.f, 14.f), Ink(0.9f));
	DrawDiamond(Up.Out, Up.Layer, Up.Geometry, Her, 25.f, Cream(Pen.Fade));
	DrawDiamond(Up.Out, Up.Layer + 1, Up.Geometry, Her, 15.f, Tint.CopyWithNewOpacity(Pen.Fade));
	DrawDiamondLine(Up.Out, Up.Layer + 1, Up.Geometry, Her, 25.f, Ink(0.6f * Pen.Fade), 1.5f);
}

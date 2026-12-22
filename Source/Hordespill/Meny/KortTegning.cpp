#include "KortTegning.h"

#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Upgrades/FusionRules.h"
#include "KortOeyeblikk.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Portrett.h"
#include "RundeTegning.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace
{
	/** Kommer litt for stort og setter seg. */
	float Pop(float Part) { return 1.f + 0.5f * (1.f - Part); }
}

void KortTegning::DrawMaxed(const FPen& Pen, const FMenyKort& Card, const FKortOeyeblikk& Moment)
{
	const float Fade = Pen.Fade * Moment.GetPart(0.f, 0.15f) * (1.f - Moment.GetPart(KortTider::Maxed - 0.2f, KortTider::Maxed));
	if (!Moment.IsOn() || Fade <= 0.f) { return; }
	const FVector2f Center(Pen.W * 0.5f, Pen.H * 0.4f);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.35f * Fade));
	const float FilledAt = KortTider::MaxedFirst + 4.f * KortTider::MaxedBetween;
	const float Full = Moment.GetPart(FilledAt, FilledAt + 0.25f);
	DrawRays(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, 900.f * (0.6f + 0.4f * Full), Moment.GetTime() * 0.08f, Gold((0.15f + 0.3f * Full) * Fade));
	DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 222.f * Pop(Moment.GetPart(0.f, 0.2f)), Card.Icon, Gold(Fade), Full);
	for (int32 Pip = 0; Pip < 5; ++Pip)
	{
		const FVector2f Place(Center.X + 100.f * (Pip - 2), Center.Y + 285.f);
		const float From = KortTider::MaxedFirst + KortTider::MaxedBetween * Pip;
		const float Part = Moment.GetPart(From, From + 0.15f);
		DrawDiamondLine(Pen.Out, Pen.Layer + 5, Pen.Geometry, Place, 34.f, Gold(0.7f * Fade), 2.f);
		if (Part > 0.f) { DrawDiamond(Pen.Out, Pen.Layer + 5, Pen.Geometry, Place, 32.f * Pop(Part), Gold(Part * Fade)); }
	}
	const FPen Words{ Pen.Out, Pen.Layer + 6, Pen.Geometry, Pen.W, Pen.H, Fade };
	Put(Words, GameText::Maxed(Card.Name), Heading(78.f, 30), Center.X, Center.Y + 420.f, EAlign::Center, Gold());
	Put(Words, Card.Text, Body(30.f, EWeight::Medium), Center.X, Center.Y + 505.f, EAlign::Center, Cream());
}

void KortTegning::DrawCardIcon(const FPen& Pen, const FMenyKort& Card, const FVector2f& Center, float Radius)
{
	auto Element = [&](EHordeElement Kind, const FVector2f& Place, float Size)
	{
		DrawElement(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, MenyFigurer::GetElementName(Kind), MenyFigurer::GetTint(Kind).CopyWithNewOpacity(Pen.Fade));
	};
	if (Card.Pair.Num() == 2)
	{
		// Ett tegn til hver side, i hver sin farge.
		for (int32 Side = 0; Side < 2; ++Side) { Element(Card.Pair[Side], Center + FVector2f(Radius * (Side - 0.5f), 0.f), Radius * 0.55f); }
		return;
	}
	if (Card.bSpecial)
	{
		const bool bPortrait = !Card.Portrait.IsNone() && Portrett::Draw(Pen.Out, Pen.Layer, Pen.Geometry, Card.Portrait, Center, Radius, 1.f, Pen.Fade);
		DrawDiamondLine(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Gold(Pen.Fade), 2.f);
		if (!bPortrait) { DrawIcon(FPen{ Pen.Out, Pen.Layer + 1, Pen.Geometry, Pen.W, Pen.H, Pen.Fade }, Card.Icon, Center, Radius * 0.42f, Gold(Pen.Fade), 3.f); }
		return;
	}
	if (Card.Element.IsSet()) { Element(*Card.Element, Center, Radius); }
	else { DrawUpgrade(Pen.Out, Pen.Layer, Pen.Geometry, Center, Radius, Card.Icon, Gold(Pen.Fade)); }
}

void KortTegning::DrawRevealRays(const FPen& Pen, const FKortOeyeblikk& Moment)
{
	if (!Moment.IsOn()) { return; }
	const float Turned = Moment.GetPart(KortTider::RevealTurn, KortTider::RevealTurned);
	const float Strength = (0.12f + 0.33f * Turned) * (1.f - Moment.GetPart(KortTider::Reveal - 0.3f, KortTider::Reveal));
	DrawRays(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W, Pen.H) * 0.5f, 500.f + 400.f * Turned, Moment.GetTime() * 0.1f, Gold(Strength * Pen.Fade));
}

void KortTegning::DrawRevealStars(const FPen& Pen, const FKortOeyeblikk& Moment)
{
	if (!Moment.IsOn()) { return; }
	const float Fade = Pen.Fade * (1.f - Moment.GetPart(KortTider::Reveal - 0.3f, KortTider::Reveal));
	for (int32 Star = 0; Star < 5; ++Star)
	{
		const float From = KortTider::RevealTurned + KortTider::RevealBetween * Star;
		const float Part = Moment.GetPart(From, From + 0.15f);
		if (Part > 0.f) { DrawStar(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W * 0.5f + 84.f * (Star - 2), Pen.H + 66.f), 34.f * Pop(Part), Gold(Part * Fade)); }
	}
}

namespace
{
	/** Buen er 0 opp, og gaar med klokka. From og To er andeler av hele veien rundt. */
	void Arc(const FPen& Pen, const FVector2f& Center, float Radius, float From, float To, const FLinearColor& Tint, float Thickness)
	{
		TArray<FVector2f> Points;
		const int32 Steps = FMath::Max(6, FMath::CeilToInt32(48.f * FMath::Abs(To - From)));
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * FMath::Lerp(From, To, static_cast<float>(Step) / Steps);
			Points.Add(Center + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * Radius);
		}
		Stroke(Pen, Points, Tint, Thickness);
	}

	void Path(const FPen& Pen, const FVector2f& Center, float Radius, const TArray<FVector2f>& Points, const FLinearColor& Tint, float Thickness)
	{
		TArray<FVector2f> Placed;
		for (const FVector2f& Point : Points) { Placed.Add(Center + Point * Radius); }
		Stroke(Pen, Placed, Tint, Thickness);
	}
}

void KortTegning::DrawFusion(const FPen& Pen, EHordeFusion Fusion, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness)
{
	using P = FVector2f;
	switch (Fusion)
	{
	case EHordeFusion::Daybreak:
	{
		// Solen over kanten.
		const FVector2f Sun = Center + P(0.f, 0.25f) * Radius;
		Arc(Pen, Sun, 0.52f * Radius, -0.25f, 0.25f, Tint, Thickness);
		for (int32 Ray = 0; Ray < 5; ++Ray)
		{
			const float Angle = UE_PI * (Ray - 2) * 0.2f;
			const FVector2f Way(FMath::Sin(Angle), -FMath::Cos(Angle));
			Stroke(Pen, { Sun + Way * (0.75f * Radius), Sun + Way * (1.15f * Radius) }, Tint, Thickness);
		}
		Path(Pen, Center, Radius, { P(-1.f, 0.25f), P(1.f, 0.25f) }, Tint, Thickness);
		Path(Pen, Center, Radius, { P(-0.62f, 0.53f), P(0.62f, 0.53f) }, Tint, Thickness);
		Path(Pen, Center, Radius, { P(-0.28f, 0.8f), P(0.28f, 0.8f) }, Tint, Thickness);
		break;
	}
	case EHordeFusion::WallOfSound:
	{
		const float Heights[] = { 0.3f, 0.62f, 1.f, 0.62f, 0.3f };
		for (int32 Bar = 0; Bar < 5; ++Bar) { Path(Pen, Center, Radius, { P((Bar - 2) * 0.24f, -Heights[Bar] * 0.6f), P((Bar - 2) * 0.24f, Heights[Bar] * 0.6f) }, Tint, Thickness); }
		for (const float Side : { 0.25f, 0.75f })
		{
			Arc(Pen, Center, 0.82f * Radius, Side - 0.11f, Side + 0.11f, Tint, Thickness);
			Arc(Pen, Center, 1.1f * Radius, Side - 0.11f, Side + 0.11f, Tint, Thickness);
		}
		break;
	}
	case EHordeFusion::WildGarden:
		Arc(Pen, Center, 0.24f * Radius, 0.f, 1.f, Tint, Thickness);
		for (int32 Petal = 0; Petal < 6; ++Petal)
		{
			const float Angle = Petal * UE_PI / 3.f;
			Arc(Pen, Center + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * (0.58f * Radius), 0.32f * Radius, 0.f, 1.f, Tint, Thickness);
		}
		Arc(Pen, Center, 1.1f * Radius, 0.f, 1.f, Tint, Thickness);
		break;
	case EHordeFusion::Noon:
		// Solen rett over.
		Arc(Pen, Center, 0.36f * Radius, 0.f, 1.f, Tint, Thickness);
		for (int32 Ray = 0; Ray < 8; ++Ray)
		{
			const float Angle = Ray * UE_PI * 0.25f;
			const FVector2f Way(FMath::Sin(Angle), -FMath::Cos(Angle));
			Stroke(Pen, { Center + Way * (0.6f * Radius), Center + Way * (1.05f * Radius) }, Tint, Thickness);
		}
		break;
	case EHordeFusion::Solo:
		// En hoey stolpe mellom to smaa.
		Path(Pen, Center, Radius, { P(0.f, -1.05f), P(0.f, 1.05f) }, Tint, Thickness * 1.6f);
		for (const float Side : { -1.f, 1.f })
		{
			Path(Pen, Center, Radius, { P(0.4f * Side, -0.35f), P(0.4f * Side, 0.35f) }, Tint, Thickness);
			Path(Pen, Center, Radius, { P(0.8f * Side, -0.15f), P(0.8f * Side, 0.15f) }, Tint, Thickness);
		}
		break;
	case EHordeFusion::HarvestMoon:
		// Maanesigd: den ytre buen, og en mindre som gaar samme vei tilbake.
		Arc(Pen, Center, Radius, 0.f, 0.5f, Tint, Thickness);
		Arc(Pen, Center - P(1.f, 0.f) * Radius, 1.414f * Radius, 0.125f, 0.375f, Tint, Thickness);
		break;
	default: break;
	}
}

FLinearColor KortTegning::GetFusionTint(EHordeFusion Fusion)
{
	switch (Fusion)
	{
	case EHordeFusion::WallOfSound:
	case EHordeFusion::Solo: return MenyFigurer::GetTint(EHordeElement::Sound);
	case EHordeFusion::WildGarden:
	case EHordeFusion::HarvestMoon: return MenyFigurer::GetTint(EHordeElement::Bloom);
	default: return MenyFigurer::GetTint(EHordeElement::Fire);
	}
}

void KortTegning::DrawWeapon(const FPen& Pen, EHordeHold Kind, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness)
{
	using P = FVector2f;
	auto Draw = [&](const TArray<FVector2f>& Points) { Path(Pen, Center, Radius, Points, Tint, Thickness); };
	switch (Kind)
	{
	case EHordeHold::Guitar:
		Draw({ P(0.f, 0.05f), P(-0.5f, 0.1f), P(-0.62f, 0.62f), P(-0.3f, 1.f), P(0.3f, 1.f), P(0.62f, 0.62f), P(0.5f, 0.1f), P(0.f, 0.05f) });
		Draw({ P(-0.08f, 0.05f), P(-0.08f, -0.75f), P(-0.2f, -1.f), P(0.2f, -1.f), P(0.08f, -0.75f), P(0.08f, 0.05f) });
		Draw({ P(-0.2f, 0.66f), P(0.2f, 0.66f) });
		break;
	case EHordeHold::Pole:
		Draw({ P(0.45f, 1.05f), P(-0.05f, -0.85f) });
		Draw({ P(-0.05f, -0.85f), P(-0.45f, -0.95f), P(-0.85f, -0.6f), P(-1.f, -0.05f), P(-0.7f, -0.42f), P(-0.35f, -0.55f), P(0.03f, -0.52f) });
		break;
	default:
		Draw({ P(0.f, -1.1f), P(0.16f, -0.85f), P(0.16f, 0.45f), P(-0.16f, 0.45f), P(-0.16f, -0.85f), P(0.f, -1.1f) });
		Draw({ P(-0.42f, 0.45f), P(0.42f, 0.45f) });
		Draw({ P(0.f, 0.45f), P(0.f, 1.05f) });
		break;
	}
}

void KortTegning::DrawFusionPath(const FPen& Pen, const FFusionPath& Fusion, FName Icon, const FString& Powerup, EHordeHold Weapon, const FVector2f& Place, float Time)
{
	if (!Fusion.Recipe) { return; }
	const FVector2f Size(460.f, 116.f);
	// Ett nivaa igjen: kanten puster.
	const float Lit = Fusion.IsClose() ? 0.65f + 0.35f * FMath::Sin(Time * 3.5f) : 0.f;
	const FLinearColor Edge = Gold((0.3f + 0.7f * Lit) * Pen.Fade);
	if (Lit > 0.f) { DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place - FVector2f(9.f, 9.f), Size + FVector2f(18.f, 18.f), Gold(0.14f * Lit * Pen.Fade)); }
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, Edge);
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place + FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Ink(0.94f * Pen.Fade));

	const FVector2f First = Place + FVector2f(60.f, 58.f);
	const FVector2f Second = Place + FVector2f(172.f, 58.f);
	const float Reached = static_cast<float>(FMath::Min(Fusion.Level, UpgradeRules::MaxLevel)) / UpgradeRules::MaxLevel;
	DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, First, 40.f, Icon, Gold((0.45f + 0.55f * Reached) * Pen.Fade), Reached >= 1.f ? 1.f : 0.f);
	// Kanten rundt ruteren fylles etter hvert, fra toppen og med klokka.
	const FVector2f Corners[] = { FVector2f(0.f, -46.f), FVector2f(46.f, 0.f), FVector2f(0.f, 46.f), FVector2f(-46.f, 0.f), FVector2f(0.f, -46.f) };
	TArray<FVector2f> Done = { First + Corners[0] };
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const float Part = FMath::Clamp(Reached * 4.f - Side, 0.f, 1.f);
		if (Part > 0.f) { Done.Add(First + FMath::Lerp(Corners[Side], Corners[Side + 1], Part)); }
	}
	if (Done.Num() > 1) { Stroke(Pen, Done, Gold(), 3.f); }
	Stroke(Pen, { Place + FVector2f(116.f, 50.f), Place + FVector2f(116.f, 66.f) }, Gold(), 2.5f);
	Stroke(Pen, { Place + FVector2f(108.f, 58.f), Place + FVector2f(124.f, 58.f) }, Gold(), 2.5f);
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Second, 40.f, Ink(Pen.Fade));
	DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Second, 40.f, Gold(Pen.Fade), 1.5f);
	DrawWeapon(Pen, Weapon, Second, 20.f, Gold(), 2.f);

	const float Left = Place.X + 232.f;
	// Navnet staar foerst naar valget er tatt.
	const FString Name = Fusion.Other && !Fusion.bFused ? GameText::Fusion : Fusion.Recipe->Name;
	Put(Pen, Name, Heading(22.f, 20), Left, Place.Y + 34.f, EAlign::Left, Gold());
	Put(Pen, FString::Printf(TEXT("%s %d / %d"), *Powerup, FMath::Min(Fusion.Level, UpgradeRules::MaxLevel), UpgradeRules::MaxLevel), Body(16.f), Left, Place.Y + 62.f, EAlign::Left, Cream(0.85f));
	const FString Status = Fusion.bFused ? FString(GameText::FusionActive) : GameText::LevelsTo(Fusion.GetMissing(), Name);
	Put(Pen, Status, Body(14.5f, EWeight::SemiBold), Left, Place.Y + 87.f, EAlign::Left, Fusion.bFused || Lit > 0.f ? Gold() : Cream(0.65f));
}

void KortTegning::DrawPreview(const FPen& Pen, EHordeFusion Fusion, bool bFused, const FVector2f& Center, float Radius, float Time)
{
	constexpr float Loop = 1.5f;
	const float Now = FMath::Fmod(Time, Loop);
	const FLinearColor Tint = GetFusionTint(Fusion);
	for (int32 Dot = 0; Dot < 16; ++Dot)
	{
		// Fiender rundt spilleren. Det er bare en skisse, saa de staar stille.
		const float Angle = Dot * 2.4f;
		const float Away = Radius * (0.42f + 0.55f * FMath::Frac(Dot * 0.618f));
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * Away, 7.f, Cream(0.35f * Pen.Fade));
	}
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 11.f, Gold(Pen.Fade));
	// En ring som brer seg fra Start, til den naar Reach.
	auto Ring = [&](float Start, float Reach, float Strength)
	{
		const float Part = (Now - Start) / 0.7f;
		if (Part <= 0.f || Part >= 1.f) { return; }
		Arc(Pen, Center, Reach * (0.15f + 0.85f * Part), 0.f, 1.f, Tint.CopyWithNewOpacity(FMath::Min(1.f, Strength) * FMath::Min(1.f, 3.f * (1.f - Part))), 2.f + 7.f * Strength);
	};
	// Hvert tredje angrep er det harde.
	const bool bHeavy = bFused && FMath::FloorToInt32(Time / Loop) % FusionRules::HeavyEvery == FusionRules::HeavyEvery - 1;
	auto Sweep = [&](float Reach, float Width, float Thick = 12.f)
	{
		const float Part = FMath::Clamp(Now / 0.3f, 0.f, 1.f);
		const float Fade = 1.f - FMath::Clamp((Now - 0.3f) / 0.35f, 0.f, 1.f);
		if (Fade > 0.f && Part > 0.f) { Arc(Pen, Center, Reach, -0.5f * Width, -0.5f * Width + Width * Part, Tint.CopyWithNewOpacity(Fade), Thick); }
	};
	switch (Fusion)
	{
	case EHordeFusion::Daybreak:
		Sweep(Radius * 0.5f, 0.38f);
		if (bFused) { Ring(0.2f, Radius, 0.9f); }
		break;
	case EHordeFusion::WallOfSound:
		for (int32 Echo = 0; Echo <= (bFused ? FusionRules::Echoes : 0); ++Echo) { Ring(Echo * FusionRules::EchoDelay, Radius * 0.85f, Echo == 0 ? 1.f : FusionRules::EchoDamage); }
		break;
	case EHordeFusion::WildGarden:
		Sweep(Radius * (bFused ? 0.62f * FusionRules::GardenArea : 0.62f), bFused ? 1.f : 0.45f);
		break;
	case EHordeFusion::Noon:
	{
		Sweep(Radius * 0.5f, 0.38f);
		const float Part = (Now - 0.2f) / 0.7f;
		if (bFused && Part > 0.f && Part < 1.f) { Arc(Pen, Center, Radius * (0.5f + 0.5f * Part), -0.19f, 0.19f, Tint.CopyWithNewOpacity(FMath::Min(1.f, 3.f * (1.f - Part))), 16.f); }
		break;
	}
	case EHordeFusion::Solo:
		Ring(0.f, Radius * 0.85f, bHeavy ? 2.6f : 1.f);
		break;
	case EHordeFusion::HarvestMoon:
		Sweep(Radius * 0.62f, 0.45f, bHeavy ? 32.f : 12.f);
		break;
	default: break;
	}
}

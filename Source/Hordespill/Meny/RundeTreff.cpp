#include "RundeTreff.h"

#include "../GameText.h"
#include "RundeVisning.h"

namespace
{
	FString GetKindName(EHordeKind Kind)
	{
		switch (Kind)
		{
		case EHordeKind::Gloamling: return GameText::Gloamling;
		case EHordeKind::Skitter: return GameText::Skitter;
		case EHordeKind::Thornback: return GameText::Thornback;
		case EHordeKind::Lancer: return GameText::Lancer;
		case EHordeKind::Lampwisp: return GameText::Lampwisp;
		case EHordeKind::Bellwether: return GameText::Bellwether;
		case EHordeKind::MotherLantern: return GameText::MotherLantern;
		default: return FString();
		}
	}
}

int32 FRundeTreff::GetDamage() const
{
	const float Most = FMath::Max(1.f, Before);
	return RundeTekst::Health(Before, Most) - RundeTekst::Health(After, Most);
}

FString FRundeDoed::GetName() const
{
	if (Hits.Num() == 0) { return FString(); }
	const EHordeKind Kind = Hits.Last().Kind;
	int32 Same = 0;
	for (const FRundeTreff& Hit : Hits) { Same += Hit.Kind == Kind ? 1 : 0; }
	const FString Name = GetKindName(Kind);
	return Same > 1 && !Name.IsEmpty() && !EnemyKinds::IsBoss(Kind) ? GameText::Several(Name) : Name;
}

FString FRundeDoed::GetSummary() const
{
	if (Hits.Num() == 0) { return FString(); }
	if (Hits.Num() == 1) { return GameText::OneHit; }
	return GameText::HitsIn(Hits.Num(), FMath::Max(1, FMath::RoundToInt32(Hits.Last().Time - Hits[0].Time)));
}

FString FRundeDoed::GetReason() const
{
	if (Hits.Num() == 0) { return FString(); }
	if (Hits.Last().bShot) { return GameText::WasShot; }
	return bSurrounded ? GameText::WasSurrounded : TEXT("");
}

void FRundeTreffLogg::Add(const FRundeTreff& Hit)
{
	if (Hits.Num() >= MaxHits) { Hits.RemoveAt(0, 1, EAllowShrinking::No); }
	Hits.Add(Hit);
}

FRundeDoed FRundeTreffLogg::GetDeath() const
{
	FRundeDoed Death;
	if (Hits.Num() == 0 || Hits.Last().After > 0.f) { return Death; }
	Death.bSurrounded = bSurrounded;
	for (const FRundeTreff& Hit : Hits)
	{
		if (Hits.Last().Time - Hit.Time <= Window) { Death.Hits.Add(Hit); }
	}
	return Death;
}

bool FRundeTreffLogg::IsSurrounded(TConstArrayView<FVector2f> Offsets)
{
	constexpr int32 Enough = 5;
	int32 Near = 0;
	bool bSides[4] = {};
	for (const FVector2f& Offset : Offsets)
	{
		if (Offset.SizeSquared() > SurroundRange * SurroundRange) { continue; }
		++Near;
		bSides[(Offset.X >= 0.f ? 1 : 0) + (Offset.Y >= 0.f ? 2 : 0)] = true;
	}
	int32 Sides = 0;
	for (const bool bSide : bSides) { Sides += bSide ? 1 : 0; }
	return Near >= Enough && Sides >= 3;
}

float RundeFare::GetDanger(float Health, float MaxHealth)
{
	const float Fraction = Health / FMath::Max(1.f, MaxHealth);
	if (Health <= 0.f || Fraction >= LowHealth) { return 0.f; }
	return FMath::Clamp(1.f - Fraction / LowHealth, 0.01f, 1.f);
}

float RundeFare::GetMark(float Age)
{
	return Age < 0.f ? 0.f : FMath::Clamp((MarkSeconds - Age) / (0.5f * MarkSeconds), 0.f, 1.f);
}

float RundeFare::GetAngle(const FVector2f& Toward)
{
	return FMath::Atan2(Toward.Y / Flat, Toward.X);
}

#include "RundePil.h"

bool RundePil::IsSeen(const FVector2f& Place)
{
	constexpr float Edge = 0.03f;
	return Place.X > Edge && Place.X < 1.f - Edge && Place.Y > Edge && Place.Y < 1.f - Edge;
}

FVector2f RundePil::GetPlace(const FVector2f& From, const FVector2f& Direction, float W, float H)
{
	// Luft til powerupene og tiden oeverst, og til livet og evnene nederst.
	constexpr float Side = 150.f;
	constexpr float Above = 230.f;
	constexpr float Below = 300.f;
	const FVector2f Least(Side, Above);
	const FVector2f Most(FMath::Max(Side, W - Side), FMath::Max(Above, H - Below));
	const FVector2f Start(FMath::Clamp(From.X, Least.X, Most.X), FMath::Clamp(From.Y, Least.Y, Most.Y));
	float Reach = W + H;
	if (FMath::Abs(Direction.X) > UE_KINDA_SMALL_NUMBER) { Reach = FMath::Min(Reach, ((Direction.X > 0.f ? Most.X : Least.X) - Start.X) / Direction.X); }
	if (FMath::Abs(Direction.Y) > UE_KINDA_SMALL_NUMBER) { Reach = FMath::Min(Reach, ((Direction.Y > 0.f ? Most.Y : Least.Y) - Start.Y) / Direction.Y); }
	return Start + Direction * FMath::Max(0.f, Reach);
}

FVector2f RundePil::Separate(const FVector2f& Place, const FVector2f& Direction, TConstArrayView<FVector2f> Taken)
{
	// Ruteren med navn og avstand under.
	constexpr float Room = 190.f;
	FVector2f Out = Place;
	for (const FVector2f& Other : Taken)
	{
		if (FVector2f::Distance(Out, Other) < Room) { Out = Other - Direction * Room; }
	}
	return Out;
}

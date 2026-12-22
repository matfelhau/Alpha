#include "KisteBilde.h"

#include "../GameText.h"

namespace
{
	/** Kantene mellom steinene. Her er bildet av kisten likt med og uten steiner, saa skjoetene ikke synes. */
	constexpr float Edges[KisteBilde::NumSlots + 1] = { 739.f, 808.f, 896.5f, 1013.5f, 1104.f, 1177.f };
	constexpr float GemTop = 691.f;
	constexpr float GemBottom = 953.f;

	constexpr float CardLeft[KisteBilde::NumSlots] = { 66.f, 376.f, 748.f, 1252.f, 1582.f };
}

KisteBilde::FRect KisteBilde::GetChest() { return { FVector2f(360.f, 530.f), FVector2f(1200.f, 526.f) }; }

KisteBilde::FRect KisteBilde::GetGems() { return { FVector2f(Edges[0], GemTop), FVector2f(Edges[NumSlots] - Edges[0], GemBottom - GemTop) }; }

int32 KisteBilde::GetSlot(int32 Place, int32 Num) { return FMath::Clamp(Place - Num / 2 + NumSlots / 2, 0, NumSlots - 1); }

KisteBilde::FRect KisteBilde::GetGem(int32 Slot)
{
	const int32 Index = FMath::Clamp(Slot, 0, NumSlots - 1);
	return { FVector2f(Edges[Index], GemTop), FVector2f(Edges[Index + 1] - Edges[Index], GemBottom - GemTop) };
}

KisteBilde::FRect KisteBilde::GetCard(int32 Slot)
{
	const int32 Index = FMath::Clamp(Slot, 0, NumSlots - 1);
	const int32 Out = FMath::Abs(Index - NumSlots / 2);
	const FVector2f Size = Out == 0 ? FVector2f(424.f, 390.f) : Out == 1 ? FVector2f(292.f, 380.f) : FVector2f(272.f, 356.f);
	return { FVector2f(CardLeft[Index], Out == 0 ? 134.f : Out == 1 ? 190.f : 246.f), Size };
}

KisteBilde::FLevelLine KisteBilde::GetLevelLine(int32 Level, int32 Gain, int32 MaxLevel)
{
	FLevelLine Line;
	if (MaxLevel <= 0) { return Line; }
	if (Gain > 1) { Line.Gain = FString::Printf(TEXT("+%d"), Gain); }
	if (Level > 0)
	{
		Line.From = GameText::LevelNumber(Level);
		Line.To = FString::FromInt(Level + Gain);
	}
	else { Line.From = Gain > 1 ? GameText::LevelNumber(Gain) : FString(GameText::NewUpgrade); }
	return Line;
}

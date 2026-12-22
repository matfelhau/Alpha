#include "TeamSpots.h"

FVector2f TeamSpots::GetPlace(int32 Spot)
{
	// To rett bak paa hver side, og fire lenger bak i mellomrommene. Venstre side er smal, for der ligger menyen.
	static const FVector2f Places[Num] = { { 130.f, 105.f }, { 130.f, -95.f }, { 300.f, 45.f }, { 300.f, 200.f }, { 300.f, -45.f }, { 320.f, -150.f } };
	return Places[Spot];
}

float TeamSpots::GetYaw(int32 Spot, float Look)
{
	const FVector2f Place = GetPlace(Spot);
	// Kameraet staar paa -X, altsaa 180 grader.
	const float Turn = FMath::RadiansToDegrees(FMath::Atan2(Place.Y, Place.X));
	return 180.f + Turn * FMath::Clamp(Look, 0.f, 1.f);
}

void TeamSpots::Assign(TArray<int32>& Spots, TConstArrayView<bool> CanStand, int32 Selected)
{
	while (Spots.Num() < Num) { Spots.Add(INDEX_NONE); }
	auto CanBeHere = [&](int32 Figure) { return CanStand.IsValidIndex(Figure) && CanStand[Figure] && Figure != Selected; };
	for (int32& Figure : Spots) { if (!CanBeHere(Figure)) { Figure = INDEX_NONE; } }
	int32 Next = 0;
	for (int32& Figure : Spots)
	{
		if (Figure != INDEX_NONE) { continue; }
		while (Next < CanStand.Num() && (!CanBeHere(Next) || Spots.Contains(Next))) { ++Next; }
		if (Next < CanStand.Num()) { Figure = Next; }
	}
}

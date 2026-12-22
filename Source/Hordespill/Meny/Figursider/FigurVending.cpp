#include "FigurVending.h"

void FFigurVending::Release()
{
	TargetYaw = 360.f * FMath::RoundToFloat(Yaw / 360.f);
	TargetZoom = 0.f;
}

void FFigurVending::Tick(float DeltaSeconds)
{
	// Like fort uansett bildefrekvens.
	const float Follow = 1.f - FMath::Exp(-9.f * FMath::Max(0.f, DeltaSeconds));
	Yaw = FMath::Lerp(Yaw, TargetYaw, Follow);
	CurrentZoom = FMath::Lerp(CurrentZoom, TargetZoom, Follow);
}

FVector FFigurVending::GetShot() const
{
	// Figurene er 215 cm. Avstanden krymper med samme forhold hele veien, saa zoomen kjennes jevn.
	const double Share = CurrentZoom;
	constexpr double Far = 840.0;
	constexpr double Near = 190.0;
	return FVector(Far * FMath::Pow(Near / Far, Share), 0.0, FMath::Lerp(112.0, 190.0, Share));
}

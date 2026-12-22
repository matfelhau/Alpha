#include "RundeLag.h"

#include "../HordeHUD.h"
#include "Algo/StableSort.h"

bool FRundeLagKilde::GetPlace(const FVector& World, FVector2f& OutPlace) const
{
	const FVector Seen = Hud.Project(World);
	if (Seen.Z <= 0.0 || Screen.X < 1.f || Screen.Y < 1.f) { return false; }
	OutPlace = FVector2f(static_cast<float>(Seen.X) / Screen.X, static_cast<float>(Seen.Y) / Screen.Y);
	return true;
}

FRundeLagListe FRundeLagListe::Make()
{
	TArray<const FRundeLag*> Parts;
	for (const FRundeLag& Part : TMeldt<FRundeLag>::All()) { if (Part.Make) { Parts.Add(&Part); } }
	Algo::StableSort(Parts, [](const FRundeLag* A, const FRundeLag* B) { return A->Order < B->Order; });
	FRundeLagListe Out;
	for (const FRundeLag* Part : Parts) { (Part->bUnder ? Out.Under : Out.Over).Add(Part->Make()); }
	return Out;
}

void FRundeLagListe::Read(const FRundeLagKilde& Source) const
{
	for (const TSharedRef<IRundeLag>& Part : Under) { Part->Read(Source); }
	for (const TSharedRef<IRundeLag>& Part : Over) { Part->Read(Source); }
}

int32 FRundeLagListe::Draw(const TArray<TSharedRef<IRundeLag>>& Layers, RundeTegning::FPen Pen, const FRundeVisning& View)
{
	for (const TSharedRef<IRundeLag>& Part : Layers)
	{
		Part->Draw(Pen, View);
		Pen.Layer += LayersEach;
	}
	return Pen.Layer;
}

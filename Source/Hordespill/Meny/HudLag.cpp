#include "HudLag.h"

#include "../HordeHUD.h"
#include "Algo/StableSort.h"
#include "HudPen.h"
#include "RundeVisning.h"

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
	for (const FRundeLag* Part : Parts) { (Part->bUnder ? Out.Under : Out.Over).Add({ Part->Make(), Part->bQuiet, Part->Place }); }
	return Out;
}

FRundeLagListe FRundeLagListe::MakeSample(const UObject* World)
{
	FRundeLagListe Out = Make();
	auto IsEmpty = [World](const FDel& Part) { return !Part.Layer->ShowSample(World); };
	Out.Under.RemoveAll(IsEmpty);
	Out.Over.RemoveAll(IsEmpty);
	return Out;
}

void FRundeLagListe::Read(const FRundeLagKilde& Source) const
{
	for (const FDel& Part : Under) { Part.Layer->Read(Source); }
	for (const FDel& Part : Over) { Part.Layer->Read(Source); }
}

int32 FRundeLagListe::Draw(const TArray<FDel>& Layers, RundeTegning::FPen Pen, const FRundeVisning& View)
{
	const float Fade = Pen.Fade;
	for (const FDel& Part : Layers)
	{
		Pen.Fade = Part.bQuiet ? Fade * View.Awake * (1.f - View.Quiet) : Fade;
		if (Pen.Fade > 0.f) { Part.Layer->Draw(FHudPen(Pen, View.Places, Part.Place).Pen, View); }
		Pen.Layer += LayersEach;
	}
	return Pen.Layer;
}

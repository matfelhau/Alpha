#include "FigurRekke.h"

#include "../HordeRoster.h"
#include "../IldriFigure.h"
#include "Components/PrimitiveComponent.h"
#include "MenyFigurer.h"

AFigurRekke::AFigurRekke()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Rot")));
}

void AFigurRekke::SetFigures(const TArray<int32>& Wanted, TConstArrayView<double> Sides)
{
	if (Wanted == Shown) { return; }
	TArray<TObjectPtr<UIldriFigure>> Next;
	for (const int32 Index : Wanted)
	{
		// Den som allerede staar der, flyttes bare, saa det ikke hakker naar man blar.
		const int32 Old = Shown.Find(Index);
		Next.Add(Old != INDEX_NONE ? Figures[Old].Get() : MakeFigure(Index));
	}
	for (int32 Old = 0; Old < Shown.Num(); ++Old) { if (!Wanted.Contains(Shown[Old])) { RemoveFigure(Figures[Old]); } }
	Figures = MoveTemp(Next);
	Shown = Wanted;
	for (int32 Place = 0; Place < Figures.Num(); ++Place)
	{
		if (Figures[Place] && Sides.IsValidIndex(Place)) { Figures[Place]->SetWorldLocation(FVector(0.0, Sides[Place], 0.0)); }
	}
}

void AFigurRekke::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FIldriFigureState State;
	State.FacingYaw = 180.f; // mot kameraet
	State.FlameLit = 0.f;
	State.bLively = true;
	for (UIldriFigure* Figure : Figures) { if (Figure) { Figure->UpdateFigure(State, DeltaSeconds); } }
}

UIldriFigure* AFigurRekke::MakeFigure(int32 Index)
{
	const TArray<FMenyFigur>& All = MenyFigurer::All();
	const FHordeCharacter* Character = All.IsValidIndex(Index) ? UHordeRoster::Get().Find(All[Index].Id) : nullptr;
	if (!Character || !UHordeRoster::HasModel(*Character)) { return nullptr; }
	UIldriFigure* Figure = NewObject<UIldriFigure>(this);
	Figure->SetupAttachment(RootComponent);
	Figure->RegisterComponent();
	if (!Figure->Build(*Character))
	{
		RemoveFigure(Figure);
		return nullptr;
	}
	// Tegneseriestilen med en gang, landskapet merker nye deler bare to ganger i sekundet.
	ForEachComponent<UPrimitiveComponent>(false, [](UPrimitiveComponent* Part) { Part->SetRenderCustomDepth(true); });
	return Figure;
}

void AFigurRekke::RemoveFigure(UIldriFigure* Figure)
{
	if (!Figure) { return; }
	// Kropp, haar og vaapen er egne komponenter og forsvinner ikke av seg selv.
	TArray<USceneComponent*> Parts;
	Figure->GetChildrenComponents(true, Parts);
	for (USceneComponent* Part : Parts) { Part->DestroyComponent(); }
	Figure->DestroyComponent();
}

#include "HjelperScene.h"

#include "../../HordeRoster.h"
#include "../../IldriFigure.h"
#include "../MenyActor.h"
#include "../MenyMelding.h"
#include "Components/PrimitiveComponent.h"
#include "FigurSider.h"

namespace
{
	/** Litt bak figuren man spiller, saa de ser mindre ut. Passer til FigurSider::PrepareShot. */
	FVector GetSpot(int32 Place) { return FVector(255.0, Place == 0 ? -200.0 : 200.0, 0.0); }
}

UHjelperScene::UHjelperScene()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true;
}

UHjelperScene& UHjelperScene::Get(AActor& Menu)
{
	if (UHjelperScene* Known = Menu.FindComponentByClass<UHjelperScene>()) { return *Known; }
	UHjelperScene* Scene = NewObject<UHjelperScene>(&Menu);
	Scene->RegisterComponent();
	return *Scene;
}

void UHjelperScene::TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function)
{
	Super::TickComponent(DeltaSeconds, Type, Function);
	const AMenyActor* Menu = Cast<AMenyActor>(GetOwner());
	const FMenySide* Page = Menu ? MenyMelding::FindSide(Menu->GetFlow().GetSide()) : nullptr;
	const bool bPrepare = Page && Page->Id == FigurSider::Prepare;
	for (int32 Place = 0; Place < NumPlaces; ++Place)
	{
		const FName Id = bPrepare ? FigurSider::GetHelper(*Menu, Place) : FName();
		if (Id.IsNone()) { Clear(Place); }
		else { Show(Place, Id, DeltaSeconds); }
	}
}

void UHjelperScene::Clear(int32 Place)
{
	Shown[Place] = FName();
	UIldriFigure* Figure = Figures[Place];
	Figures[Place] = nullptr;
	if (!Figure) { return; }
	// Kropp, haar og vaapen er egne komponenter og forsvinner ikke av seg selv.
	TArray<USceneComponent*> Parts;
	Figure->GetChildrenComponents(true, Parts);
	for (USceneComponent* Part : Parts) { Part->DestroyComponent(); }
	Figure->DestroyComponent();
}

void UHjelperScene::Show(int32 Place, FName Id, float DeltaSeconds)
{
	if (Shown[Place] != Id)
	{
		Clear(Place);
		// Huskes ogsaa naar modellen mangler, saa den ikke bygges paa nytt i hver rute.
		Shown[Place] = Id;
		const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
		if (!Character || !UHordeRoster::HasModel(*Character)) { return; }
		UIldriFigure* Figure = NewObject<UIldriFigure>(GetOwner());
		Figure->SetupAttachment(GetOwner()->GetRootComponent());
		Figure->RegisterComponent();
		Figure->SetWorldLocation(GetSpot(Place));
		Figures[Place] = Figure;
		if (!Figure->Build(*Character))
		{
			Clear(Place);
			Shown[Place] = Id;
			return;
		}
		TArray<USceneComponent*> Parts;
		Figure->GetChildrenComponents(true, Parts);
		// Tegneseriestilen med en gang, som figuren i midten.
		for (USceneComponent* Part : Parts)
		{
			if (UPrimitiveComponent* Drawn = Cast<UPrimitiveComponent>(Part)) { Drawn->SetRenderCustomDepth(true); }
		}
	}
	if (!Figures[Place]) { return; }
	FIldriFigureState State;
	State.FacingYaw = 180.f; // mot kameraet
	State.FlameLit = 0.f;
	State.bLively = true;
	Figures[Place]->UpdateFigure(State, DeltaSeconds);
}

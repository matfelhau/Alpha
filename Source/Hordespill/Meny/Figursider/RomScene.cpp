#include "RomScene.h"

#include "../../HordeGameMode.h"
#include "../MenyActor.h"
#include "Components/PrimitiveComponent.h"
#include "FigurSider.h"
#include "Figurside.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
	/** Kvadratrot gir jevnere trinn i 8 bit, og M_ToonVertex kvadrerer. Alfa er glow / 4: akkurat nok til at flaten lyser selv og figuren beholder streken. */
	FColor PackColor(const FLinearColor& Color)
	{
		auto Channel = [](float Value) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Sqrt(FMath::Clamp(Value, 0.f, 1.f)) * 255.f)); };
		return FColor(Channel(Color.R), Channel(Color.G), Channel(Color.B), 16);
	}
}

URomScene::URomScene()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true;
}

URomScene& URomScene::Get(AActor& Menu)
{
	if (URomScene* Known = Menu.FindComponentByClass<URomScene>()) { return *Known; }
	URomScene* Scene = NewObject<URomScene>(&Menu);
	Scene->RegisterComponent();
	return *Scene;
}

TArray<FColor> URomScene::Pack(const TArray<FLinearColor>& Colors)
{
	TArray<FColor> Out;
	for (const FLinearColor& Color : Colors) { Out.Add(PackColor(Color)); }
	return Out;
}

void URomScene::Paint(int32 Section, const ElementRom::FFlate& Surface)
{
	Packed.Reset();
	for (const FLinearColor& Color : Surface.Colors) { Packed.Add(PackColor(Color)); }
	const FProcMeshSection* Known = Room->GetProcMeshSection(Section);
	// Samme form og bare nye farger eller plasser gaar fortere enn en ny.
	if (Known && Known->ProcVertexBuffer.Num() == Surface.Places.Num() && Known->ProcIndexBuffer.Num() == Surface.Triangles.Num())
	{
		Room->UpdateMeshSection(Section, Surface.Places, {}, {}, Packed, {});
		return;
	}
	Room->CreateMeshSection(Section, Surface.Places, Surface.Triangles, {}, {}, Packed, {}, false);
	Room->SetMaterial(Section, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_ToonVertex")));
}

void URomScene::SetMeadowHidden(bool bHidden)
{
	if (!bHidden)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& Part : Hidden) { if (Part.IsValid()) { Part->SetVisibility(true); } }
		Hidden.Reset();
		return;
	}
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AActor* Meadow = GameMode ? GameMode->GetArena() : nullptr;
	if (!Meadow) { return; }
	// Bare flatene. Solen og himmellyset skal fortsatt lyse paa figuren.
	TArray<UPrimitiveComponent*> Parts;
	Meadow->GetComponents(Parts);
	for (UPrimitiveComponent* Part : Parts)
	{
		if (!Part->IsVisible()) { continue; }
		Part->SetVisibility(false);
		Hidden.Add(Part);
	}
}

void URomScene::SetShown(bool bWanted)
{
	if (bShown == bWanted) { return; }
	bShown = bWanted;
	SetMeadowHidden(bWanted);
	if (!Room)
	{
		Room = NewObject<UProceduralMeshComponent>(GetOwner());
		Room->SetupAttachment(GetOwner()->GetRootComponent());
		Room->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Room->SetCastShadow(false);
		Room->bAffectDynamicIndirectLighting = false;
		Room->bAffectDistanceFieldLighting = false;
		Room->RegisterComponent();
		Room->SetWorldTransform(FTransform::Identity);
		Room->SetRenderCustomDepth(true);
	}
	Room->SetVisibility(bWanted);
	// Rommet tennes paa nytt hver gang siden aapnes.
	Light = 0.f;
	Grow = 0.f;
}

void URomScene::TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function)
{
	Super::TickComponent(DeltaSeconds, Type, Function);
	const AMenyActor* Menu = Cast<AMenyActor>(GetOwner());
	SetShown(Menu && Menu->GetFlow().IsBeforeRun() && Menu->GetFlow().IsBrowsing());
	if (!bShown) { return; }
	const FSidefigur Figure = FigurSider::GetShown(*Menu);
	Clock += DeltaSeconds;
	const bool bOpening = Light <= 0.f;
	if (bOpening)
	{
		Tint = Figure.Tint;
		Element = Figure.Element;
	}
	const bool bChanging = Element != Figure.Element;
	Grow = FMath::Clamp(Grow + DeltaSeconds * (bChanging ? -4.f : 2.5f), 0.f, 1.f);
	if (bChanging && Grow <= 0.f) { Element = Figure.Element; }
	const bool bPaint = Light < 1.f || !Tint.Equals(Figure.Tint, 0.002f);
	Light = FMath::Min(1.f, Light + DeltaSeconds / 0.7f);
	Tint = FMath::Lerp(Tint, Figure.Tint, 1.f - FMath::Exp(-6.f * DeltaSeconds));
	if (bPaint)
	{
		ElementRom::BuildSheet(Work, Tint, Light);
		Paint(Sheet, Work);
		ElementRom::BuildShadow(Work, Tint, Light);
		Paint(Shadow, Work);
	}
	ElementRom::BuildMotes(Work, Element, Tint, Light, Grow, Clock);
	Paint(Motes, Work);
}

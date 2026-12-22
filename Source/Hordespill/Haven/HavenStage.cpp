#include "HavenStage.h"

#include "../LandskapActor.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyFigurer.h"
#include "../Meny/MenyMelding.h"
#include "../Meny/Samtale.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HavenKeeper.h"
#include "HavenLife.h"
#include "HavenPages.h"
#include "HavenPlan.h"

// --- Hagen ---

AHavenGarden::AHavenGarden()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Rot")));
	Tags.Add(ALandskapActor::NatureTag);
}

void AHavenGarden::Plant(int32 Level, const FHavenBook& Book)
{
	if (PlantedLevel == Level && PlantedPlaces == Book.Built) { return; }
	PlantedLevel = Level;
	PlantedPlaces = Book.Built;
	constexpr int32 Num = static_cast<int32>(EHavenModel::Count);
	for (int32 Index = Models.Num(); Index < Num; ++Index)
	{
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(ALandskapActor::LoadModel(HavenPlan::GetPath(static_cast<EHavenModel>(Index))));
		Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->RegisterComponent();
		Models.Add(Mesh);
	}
	for (UInstancedStaticMeshComponent* Mesh : Models) { Mesh->ClearInstances(); }
	for (const FHavenProp& Prop : HavenPlan::GetProps(Level, Book))
	{
		const FVector Place(Prop.Place.X, Prop.Place.Y, Landskap::Height(Prop.Place.X, Prop.Place.Y) - 3.f);
		Models[static_cast<int32>(Prop.Model)]->AddInstance(FTransform(FRotator(0.f, Prop.Yaw, 0.f), Place, FVector(Prop.Scale)), true);
	}
}

// --- Bak sidene ---

bool UHavenStage::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

EMenuScene UHavenStage::GetScene(EMenuScene Chosen) const
{
	return Page == HavenPages::Stage ? EMenuScene::Evening : Chosen;
}

bool UHavenStage::Follow(const AMenyActor& Menu)
{
	const FMenySide* Side = Menu.IsBeforeRun() ? MenyMelding::FindSide(Menu.GetFlow().GetSide()) : nullptr;
	const FName Now = Side && HavenPages::IsHaven(Side->Id) ? Side->Id : FName();
	if (Page != Now)
	{
		Page = Now;
		if (!Page.IsNone()) { ReadCast(Menu); }
		if (Garden) { Garden->SetActorHiddenInGame(Page.IsNone()); }
	}
	return !Page.IsNone();
}

void UHavenStage::ReadCast(const AMenyActor& Menu)
{
	People.Reset();
	const UHavenKeeper* Keeper = UHavenKeeper::Get(&Menu);
	if (!Keeper) { return; }
	const FHavenFacts Facts = Keeper->GetFacts();
	if (ALandskapActor::IsAvailable())
	{
		if (!Garden) { Garden = GetWorld()->SpawnActor<AHavenGarden>(); }
		if (Garden) { Garden->Plant(HavenRules::GetLevel(Facts.Runs), Keeper->GetBook()); }
	}
	// Paa scenen staar hun alene.
	if (Page == HavenPages::Stage) { return; }
	const bool bTalking = Page == Samtale::Page;
	const FName Talking = bTalking ? Samtale::GetSpeaker() : FName();
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	int32 Spot = 0;
	for (const FHavenVisitor& Each : HavenLife::GetHome(Facts, Keeper->GetBook()))
	{
		const int32 Figure = Figures.IndexOfByPredicate([&Each](const FMenyFigur& Other) { return Other.Id == Each.Figure; });
		FVector2f Place = HavenPlan::GetSpot(Spot++);
		if (Figure == INDEX_NONE || Each.Figure == Talking) { continue; }
		// Kameraet er tett paa den som snakker, saa de andre trekker seg bakover og ut til sidene.
		if (bTalking) { Place = FVector2f(Place.X + 330.f, Place.Y * 1.8f); }
		People.Add({ Figure, Place, HavenPlan::GetYaw(Place) });
	}
}

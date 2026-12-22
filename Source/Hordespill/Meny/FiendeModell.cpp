#include "FiendeModell.h"

#include "../Fiender/EnemyKinds.h"
#include "../Fiender/MonsterLook.h"
#include "../HordespillTypes.h"
#include "../Records/RecordBook.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

AFiendeModell::AFiendeModell()
{
	Shown = EHordeKind::Count;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Rot")));
}

void AFiendeModell::SetKind(EHordeKind Kind)
{
	if (Kind != Shown) { Show(Kind); }
}

void AFiendeModell::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SetActorHiddenInGame(IsShown && !IsShown());
	Clock += DeltaSeconds;
	// Paa skraa mot kameraet, som staar i -X, med en langsom sving.
	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(180.0 + 28.0 + 14.0 * FMath::Sin(Clock * 0.5)));
	for (UInstancedStaticMeshComponent* Part : Parts)
	{
		Part->SetWorldScale3D(FVector(Scale));
		Part->SetWorldLocationAndRotation(-Turn.RotateVector(Base * Scale), Turn);
	}
}

void AFiendeModell::Show(EHordeKind Kind)
{
	for (UInstancedStaticMeshComponent* Part : Parts) { if (Part) { Part->DestroyComponent(); } }
	Parts.Reset();
	Shown = Kind;
	if (Kind == EHordeKind::Count) { return; }

	auto AddPart = [this](UStaticMesh* Mesh, const TArray<FTransform>& Places, const FLinearColor& Color, float Glow)
	{
		UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this);
		Part->SetupAttachment(RootComponent);
		Part->SetUsingAbsoluteLocation(true);
		Part->SetUsingAbsoluteRotation(true);
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Part->SetStaticMesh(Mesh);
		Part->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
		Part->SetRenderCustomDepth(true);
		Part->RegisterComponent();
		for (const FTransform& Place : Places)
		{
			const int32 Index = Part->AddInstance(Place);
			// Farge, blink og gloed, se M_ToonInstanced.
			const float Data[] = { Color.R, Color.G, Color.B, 0.f, Glow };
			for (int32 Slot = 0; Slot < Hordespill::ToonCustomDataFloats; ++Slot) { Part->SetCustomDataValue(Index, Slot, Data[Slot]); }
		}
		Parts.Add(Part);
		return Part;
	};

	const bool bBoss = EnemyKinds::IsBoss(Kind);
	FMonsterPose Pose;
	Pose.Radius = EnemyKinds::Get(Kind).Radius;
	const FString Name = RecordRules::GetKey(Kind).ToString();
	const FString Path = bBoss ? FString::Printf(TEXT("/Game/Monstre/%s/SM_%s"), *Name, *Name) : FString(MonsterLook::GetModel(Kind).Path);
	UStaticMesh* Model = FPackageName::DoesPackageExist(Path) ? LoadObject<UStaticMesh>(nullptr, *Path) : nullptr;
	if (Model)
	{
		// Modellens egne materialer og farger.
		AddPart(Model, { bBoss ? FTransform::Identity : MonsterLook::WriteModel(Kind, Pose) }, FLinearColor::White, 0.f);
	}
	else if (!bBoss)
	{
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath);
		int32 NumParts = 0;
		const MonsterLook::FPartLook* Looks = MonsterLook::GetParts(Kind, NumParts);
		TArray<FTransform> Places[MonsterLook::MaxParts];
		FTransform* Out[MonsterLook::MaxParts] = {};
		for (int32 Part = 0; Part < NumParts; ++Part)
		{
			Places[Part].SetNum(Looks[Part].PerSlot);
			Out[Part] = Places[Part].GetData();
		}
		MonsterLook::WriteShapes(Kind, Pose, Out);
		for (int32 Part = 0; Part < NumParts; ++Part)
		{
			UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, Looks[Part].bCone ? TEXT("/Engine/BasicShapes/Cone.Cone") : TEXT("/Engine/BasicShapes/Sphere.Sphere"));
			UInstancedStaticMeshComponent* Mesh = AddPart(Shape, Places[Part], FLinearColor(Looks[Part].ColorB), Looks[Part].Glow);
			if (Material) { Mesh->SetMaterial(0, Material); }
		}
	}

	FBox Box(ForceInit);
	for (const UInstancedStaticMeshComponent* Part : Parts) { Box += Part->CalcBounds(FTransform::Identity).GetBox(); }
	if (!Box.IsValid) { return; }
	const FVector Size = Box.GetSize();
	// Den snur seg, saa bredden er den stoerste av lengde og bredde.
	Scale = FMath::Min(150.0 / FMath::Max(Size.Z, 1.0), 185.0 / FMath::Max3(Size.X, Size.Y, 1.0));
	Base = FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
}

#include "LandskapActor.h"

#include "ArenaActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "EngineUtils.h"
#include "HordespillTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"

namespace LandskapPriv
{
	const FString Pack = TEXT("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/");
	const TCHAR* const GroundMaterial = TEXT("/Game/Materialer/M_Bakke.M_Bakke");
	const TCHAR* const GrassMaterial = TEXT("/Game/Materialer/M_Gress.M_Gress");
	constexpr float Edge = Hordespill::ArenaHalfSize;
	constexpr float AmbientStrength = 2.4f;
	/** Styrken er PI som i arenaen, saa eksponeringen kan staa fast paa 1. */
	constexpr float SunStrength = UE_PI * 1.25f;

	/** Avstand utenfor slagfeltet, 0 inne. */
	float Outside(float X, float Y)
	{
		return FVector2f(FMath::Max(FMath::Abs(X) - Edge, 0.f), FMath::Max(FMath::Abs(Y) - Edge, 0.f)).Size();
	}

	/** Stien gaar midt her. */
	float PathCenter(float X) { return 700.f * FMath::Sin(X / 1300.f) + 220.f * FMath::Sin(X / 470.f + 1.f); }

	// Samme stoey som FStoy i Verktoy/lag_innhold.py, med heltall, saa gresset og bakken er enige om kanten.
	float NoiseCorner(int32 X, int32 Y)
	{
		uint32 N = (static_cast<uint32>(X + 100000) * 73856093u) ^ (static_cast<uint32>(Y + 100000) * 19349663u);
		N = (N ^ 61u) ^ (N >> 16);
		N *= 9u;
		N ^= N >> 4;
		N *= 0x27d4eb2du;
		N ^= N >> 15;
		return static_cast<float>(N & 0xFFFFFFu) / 16777215.f;
	}

	float SoftNoise(float X, float Y)
	{
		const int32 Column = FMath::FloorToInt32(X);
		const int32 Row = FMath::FloorToInt32(Y);
		float Along = X - Column;
		float Across = Y - Row;
		Along = Along * Along * (3.f - 2.f * Along);
		Across = Across * Across * (3.f - 2.f * Across);
		return FMath::Lerp(FMath::Lerp(NoiseCorner(Column, Row), NoiseCorner(Column + 1, Row), Along), FMath::Lerp(NoiseCorner(Column, Row + 1), NoiseCorner(Column + 1, Row + 1), Along), Across);
	}

	float LayeredNoise(float X, float Y)
	{
		return SoftNoise(X, Y) * 0.55f + SoftNoise(X * 2.1f + 17.f, Y * 2.1f + 17.f) * 0.3f + SoftNoise(X * 4.3f + 41.f, Y * 4.3f + 41.f) * 0.15f;
	}

	FTransform Place(FRandomStream& Random, float X, float Y, float Scale, float Sink = 0.f)
	{
		return FTransform(FRotator(0.f, Random.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, Landskap::Height(X, Y) - Sink), FVector(Scale));
	}
}

float Landskap::Height(float X, float Y)
{
	const float Out = LandskapPriv::Outside(X, Y);
	if (Out <= 150.f) { return 0.f; }
	const float Rise = FMath::SmoothStep(150.f, 4500.f, Out);
	const float Hills = 420.f + 520.f * FMath::PerlinNoise2D(FVector2D(X, Y) / 2600.0) + 160.f * FMath::PerlinNoise2D(FVector2D(X, Y) / 900.0);
	// Kameraet staar paa -X-siden. Der maa bakken holde seg lav.
	const float Low = FMath::Lerp(0.25f, 1.f, FMath::SmoothStep(-LandskapPriv::Edge, 0.f, X));
	return Rise * Hills * Low;
}

float Landskap::PathDistance(float X, float Y)
{
	using namespace LandskapPriv;
	return FMath::Abs(Y - PathCenter(X)) + (LayeredNoise(X / 380.f + 3.f, Y / 380.f + 3.f) - 0.5f) * 110.f + (LayeredNoise(X / 90.f + 11.f, Y / 90.f + 11.f) - 0.5f) * 44.f;
}

float Landskap::Path(float X, float Y)
{
	return 1.f - FMath::SmoothStep(148.f, 168.f, PathDistance(X, Y));
}

TArray<Landskap::FPathStone> Landskap::GetPathStones()
{
	using namespace LandskapPriv;
	TArray<FPathStone> Stones;
	FRandomStream Random(17);
	for (float Along = -Edge; Along < Edge; Along += Random.FRandRange(150.f, 420.f))
	{
		const float Side = Random.FRand() < 0.5f ? -1.f : 1.f;
		const FVector2f Large(Along, PathCenter(Along) + Side * Random.FRandRange(235.f, 330.f));
		// Kameraet i menyen staar paa -X og ser paa origo.
		const bool bInView = Large.X > -1100.f && Large.X < 500.f && FMath::Abs(Large.Y) < 420.f;
		if (!bInView && Path(Large.X, Large.Y) <= 0.f)
		{
			Stones.Add({ Large, Random.RandRange(0, 2), static_cast<float>(Random.FRandRange(0.35f, 0.7f)), false });
			// En liten ved foten av den store.
			Stones.Add({ Large + FVector2f(Random.FRandRange(-70.f, 70.f), Random.FRandRange(40.f, 75.f)), Random.RandRange(0, 2), static_cast<float>(Random.FRandRange(0.15f, 0.25f)), false });
		}
		const FVector2f Cluster(Along + Random.FRandRange(-60.f, 60.f), PathCenter(Along) + Random.FRandRange(-110.f, 110.f));
		for (int32 Count = Random.RandRange(0, 7); Count > 0; --Count)
		{
			const FVector2f Small = Cluster + FVector2f(Random.FRandRange(-60.f, 60.f), Random.FRandRange(-45.f, 45.f));
			if (Path(Small.X, Small.Y) >= 1.f) { Stones.Add({ Small, Random.RandRange(0, 2), static_cast<float>(Random.FRandRange(0.05f, 0.12f)), true }); }
		}
	}
	return Stones;
}

bool ALandskapActor::IsAvailable()
{
	return FPackageName::DoesPackageExist(LandskapPriv::Pack + TEXT("Meshes/Foliage/SM_Fol_Grass_Clump_1"))
		&& FPackageName::DoesPackageExist(TEXT("/Game/Materialer/M_Gress"));
}

const FName ALandskapActor::NatureTag(TEXT("Natur"));

UStaticMesh* ALandskapActor::LoadModel(const TCHAR* Path)
{
	return LoadObject<UStaticMesh>(nullptr, *(LandskapPriv::Pack + TEXT("Meshes/") + Path));
}

ALandskapActor::ALandskapActor()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	SetRootComponent(Root);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sol"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	const FSceneLight Day;
	Sun->SetRelativeRotation(FRotator(Day.Pitch, Day.Yaw, 0.f));
	Sun->SetIntensity(LandskapPriv::SunStrength * Day.Strength);
	Sun->SetLightColor(Day.Color);
	Sun->SetLightSourceAngle(1.2f);
	Sun->SetDynamicShadowDistanceMovableLight(9000.f);
	Sun->SetDynamicShadowCascades(3);
	Sun->bAtmosphereSunLight = true;

	Sky = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Himmel"));
	Sky->SetupAttachment(Root);

	Ambient = CreateDefaultSubobject<USkyLightComponent>(TEXT("Himmellys"));
	Ambient->SetupAttachment(Root);
	Ambient->SetMobility(EComponentMobility::Movable);
	Ambient->bRealTimeCapture = true;
	Ambient->Intensity = LandskapPriv::AmbientStrength;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Taake"));
	Fog->SetupAttachment(Root);
	Fog->FogDensity = 0.03f;
	Fog->FogHeightFalloff = 0.05f;
	Fog->StartDistance = 3200.f;
	Fog->FogMaxOpacity = 0.85f;

	Ground = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Bakke"));
	Ground->SetupAttachment(Root);
	Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;
	AArenaActor::SetUpPostProcess(PostProcess->Settings);
	FPostProcessSettings& PP = PostProcess->Settings;
	PP.AmbientOcclusionIntensity = 0.6f;
	PP.bOverride_AmbientOcclusionRadius = true;
	PP.AmbientOcclusionRadius = 90.f;
	PP.bOverride_ColorSaturation = true;
	PP.ColorSaturation = FVector4(1.08, 1.08, 1.08, 1.0);
}

void ALandskapActor::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* Toon = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonPostProcessPath))
	{
		// Himmellyset loefter skyggene, saa trinnene ligger hoeyere enn i arenaen.
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Toon, this);
		Look->SetScalarParameterValue(TEXT("Natural"), 1.f);
		Look->SetScalarParameterValue(TEXT("ShadowStep"), 0.35f);
		Look->SetScalarParameterValue(TEXT("LightStep"), 0.62f);
		PostProcess->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Look));
	}
	BuildGround();
	BuildGrass();
	BuildFlowers();
	BuildPathStones();
	BuildEdge();
	BuildForest();
	MarkToonActors();
}

void ALandskapActor::SetMenuSky(float Amount)
{
	Amount = FMath::Clamp(Amount, 0.f, 1.f);
	if (Amount == MenuSky) { return; }
	MenuSky = Amount;
	UpdateSky();
}

void ALandskapActor::SetMenuScene(const FSceneLight& Light)
{
	MenuLight = Light;
	if (MenuSky > 0.f) { UpdateSky(); }
}

void ALandskapActor::UpdateSky()
{
	const FSceneLight Light = MenuScene::Blend(FSceneLight(), MenuLight, MenuSky);
	Sun->SetRelativeRotation(FRotator(Light.Pitch, Light.Yaw, 0.f));
	Sun->SetIntensity(LandskapPriv::SunStrength * Light.Strength);
	Sun->SetLightColor(Light.Color);
	// Eksponeringen staar fast, saa himmelen loeftes for seg selv. Loeftet deles bort igjen i himmellyset og taaken, saa bakken er som foer.
	const float Lift = FMath::Lerp(1.f, 4.f, MenuSky);
	Sky->SetSkyLuminanceFactor(Light.Sky * Lift);
	Ambient->SetIntensity(LandskapPriv::AmbientStrength * Light.Ambient / Lift);
	Fog->SetSkyAtmosphereAmbientContributionColorScale(FLinearColor(1.f / Lift, 1.f / Lift, 1.f / Lift));
	// Taaken ligger foran skogen, ikke foran himmelen. 0 = ingen grense, som i runden.
	Fog->SetFogCutoffDistance(MenuSky > 0.f ? 100000.f : 0.f);
}

void ALandskapActor::SetMeadowTexture(UTexture* Burn)
{
	if (GrassPaint) { GrassPaint->SetTextureParameterValue(TEXT("Brann"), Burn); }
	if (GroundPaint) { GroundPaint->SetTextureParameterValue(TEXT("Brann"), Burn); }
}

void ALandskapActor::UpdateFlowers(TFunctionRef<float(const FVector2f& Position)> Burnt)
{
	constexpr float Steps = 12.f;
	for (FFlowerKind& Flower : Flowers)
	{
		bool bChanged = false;
		for (int32 Index = 0; Index < Flower.Full.Num(); ++Index)
		{
			const FTransform& Full = Flower.Full[Index];
			const uint8 Step = static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Burnt(FVector2f(FVector2D(Full.GetLocation()))), 0.f, 1.f) * Steps));
			if (Step == Flower.Step[Index]) { continue; }
			Flower.Step[Index] = Step;
			Flower.Now[Index].SetScale3D(Full.GetScale3D() * (1.0 - Step / Steps));
			bChanged = true;
		}
		if (bChanged) { Flower.Mesh->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Flower.Now), false, false, true); }
	}
}

void ALandskapActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (const APawn* Player = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr)
	{
		// Gresset boeyer seg unna der hun gaar.
		if (GrassPaint) { GrassPaint->SetVectorParameterValue(TEXT("Spiller"), FLinearColor(Player->GetActorLocation())); }
	}
	MarkTime += DeltaSeconds;
	if (MarkTime > 0.5f)
	{
		MarkTime = 0.f;
		MarkToonActors();
	}
}

void ALandskapActor::MarkToonActors()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (*It == this || It->ActorHasTag(NatureTag)) { continue; }
		It->ForEachComponent<UPrimitiveComponent>(false, [](UPrimitiveComponent* Part)
		{
			if (!Part->bRenderCustomDepth) { Part->SetRenderCustomDepth(true); }
		});
	}
}

UInstancedStaticMeshComponent* ALandskapActor::AddModel(const TCHAR* Path, bool bShadow, float CullDistance, bool bTree)
{
	UInstancedStaticMeshComponent* Mesh = bTree ? NewObject<UHierarchicalInstancedStaticMeshComponent>(this) : NewObject<UInstancedStaticMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(LoadModel(Path));
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(bShadow);
	Mesh->bAffectDistanceFieldLighting = false;
	if (CullDistance > 0.f) { Mesh->SetCullDistances(static_cast<int32>(CullDistance * 0.8f), static_cast<int32>(CullDistance)); }
	Mesh->RegisterComponent();
	return Mesh;
}

void ALandskapActor::BuildGround()
{
	constexpr int32 Cells = 180;
	constexpr float Reach = 20000.f;
	TArray<FVector> Vertices, Normals;
	TArray<int32> Triangles;
	auto Coordinate = [](int32 Index)
	{
		// Tettest rundt slagfeltet.
		const float T = 2.f * Index / Cells - 1.f;
		return Reach * T * (0.35f + 0.65f * T * T);
	};
	for (int32 Row = 0; Row <= Cells; ++Row)
	{
		for (int32 Column = 0; Column <= Cells; ++Column)
		{
			const float X = Coordinate(Row);
			const float Y = Coordinate(Column);
			constexpr float D = 60.f;
			Vertices.Add(FVector(X, Y, Landskap::Height(X, Y)));
			Normals.Add(FVector(Landskap::Height(X - D, Y) - Landskap::Height(X + D, Y), Landskap::Height(X, Y - D) - Landskap::Height(X, Y + D), 2.f * D).GetSafeNormal());
		}
	}
	for (int32 Row = 0; Row < Cells; ++Row)
	{
		for (int32 Column = 0; Column < Cells; ++Column)
		{
			const int32 A = Row * (Cells + 1) + Column;
			const int32 B = A + Cells + 1;
			Triangles.Append({ A, A + 1, B, A + 1, B + 1, B });
		}
	}
	Ground->CreateMeshSection(0, Vertices, Triangles, Normals, {}, TArray<FColor>(), {}, false);
	GroundPaint = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, LandskapPriv::GroundMaterial), this);
	Ground->SetMaterial(0, GroundPaint);
	Ground->SetCastShadow(true);
}

void ALandskapActor::BuildGrass()
{
	using namespace LandskapPriv;
	GrassPaint = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, GrassMaterial), this);
	GrassPaint->SetTextureParameterValue(TEXT("Maske"), LoadObject<UTexture>(nullptr, *(Pack + TEXT("Textures/Foliage/T_Grass_Opacity"))));

	constexpr int32 Kinds = 5;
	UInstancedStaticMeshComponent* Meshes[Kinds];
	TArray<FTransform> Transforms[Kinds];
	TArray<float> Data[Kinds];
	float Tall[Kinds];
	for (int32 Kind = 0; Kind < Kinds; ++Kind)
	{
		Meshes[Kind] = AddModel(*FString::Printf(TEXT("Foliage/SM_Fol_Grass_Clump_%d"), Kind + 1), false, 9000.f);
		Meshes[Kind]->SetMaterial(0, GrassPaint);
		Meshes[Kind]->SetNumCustomDataFloats(2);
		Tall[Kind] = Meshes[Kind]->GetStaticMesh()->GetBoundingBox().Max.Z;
	}

	FRandomStream Random(11);
	auto Fill = [&](float From, float To, float Spacing, float MinScale, float MaxScale)
	{
		for (float X = -To; X < To; X += Spacing)
		{
			for (float Y = -To; Y < To; Y += Spacing)
			{
				const float Px = X + Random.FRandRange(0.f, Spacing);
				const float Py = Y + Random.FRandRange(0.f, Spacing);
				const float Far = FMath::Max(FMath::Abs(Px), FMath::Abs(Py));
				// Stien holdes aapen, og gresset blir glissent mot kanten av den.
				if (Far < From || Far > To || Random.FRand() < Landskap::Path(Px, Py) * 1.3f) { continue; }
				const float Lush = 0.5f + 0.5f * FMath::PerlinNoise2D(FVector2D(Px, Py) / 700.0);
				const int32 Kind = Random.RandRange(0, Kinds - 1);
				const float Scale = FMath::Lerp(MinScale, MaxScale, 0.7f * Lush + 0.3f * Random.FRand());
				const FTransform Transform = Place(Random, Px, Py, Scale, 2.f);
				Transforms[Kind].Add(Transform);
				Data[Kind].Add(static_cast<float>(Transform.GetLocation().Z));
				Data[Kind].Add(Tall[Kind] * Scale);
			}
		}
	};
	// Lavt inne paa slagfeltet, saa EXP, foetter og fiender synes.
	Fill(0.f, Edge + 100.f, 38.f, 0.60f, 1.10f);
	Fill(Edge + 100.f, Edge + 3600.f, 88.f, 1.0f, 1.8f);
	int32 Total = 0;
	for (int32 Kind = 0; Kind < Kinds; ++Kind)
	{
		Meshes[Kind]->AddInstances(Transforms[Kind], false, true, false);
		Meshes[Kind]->SetCustomData(0, Transforms[Kind].Num() - 1, TConstArrayView<float>(Data[Kind]), true);
		Total += Transforms[Kind].Num();
	}
	UE_LOG(LogTemp, Display, TEXT("LANDSKAP gresstuer=%d"), Total);
}

void ALandskapActor::BuildFlowers()
{
	using namespace LandskapPriv;
	FRandomStream Random(5);
	for (int32 Kind = 1; Kind <= 3; ++Kind)
	{
		TArray<FTransform> Transforms;
		for (int32 Patch = 0; Patch < 34; ++Patch)
		{
			const FVector2f Center(Random.FRandRange(-Edge - 900.f, Edge + 900.f), Random.FRandRange(-Edge - 900.f, Edge + 900.f));
			const int32 Count = Random.RandRange(6, 16);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float X = Center.X + Random.FRandRange(-170.f, 170.f);
				const float Y = Center.Y + Random.FRandRange(-170.f, 170.f);
				if (Landskap::Path(X, Y) < 0.1f) { Transforms.Add(Place(Random, X, Y, Random.FRandRange(0.9f, 1.4f))); }
			}
		}
		// Uten tre: noen hundre per slag, og de flyttes naar engen brenner.
		UInstancedStaticMeshComponent* Mesh = AddModel(*FString::Printf(TEXT("Foliage/SM_Fol_Flower_Clump_%d"), Kind), false, 8000.f, false);
		Mesh->AddInstances(Transforms, false, true, false);
		FFlowerKind& Flower = Flowers.AddDefaulted_GetRef();
		Flower.Mesh = Mesh;
		Flower.Step.Init(0, Transforms.Num());
		Flower.Now = Transforms;
		Flower.Full = MoveTemp(Transforms);
	}
}

void ALandskapActor::BuildPathStones()
{
	constexpr int32 Kinds = 3;
	TArray<FTransform> Transforms[2 * Kinds];
	FRandomStream Random(18);
	for (const Landskap::FPathStone& Stone : Landskap::GetPathStones())
	{
		Transforms[Stone.Kind + (Stone.bPebble ? Kinds : 0)].Add(LandskapPriv::Place(Random, Stone.Place.X, Stone.Place.Y, Stone.Scale, 4.f * Stone.Scale));
	}
	for (int32 Index = 0; Index < 2 * Kinds; ++Index)
	{
		if (Transforms[Index].Num() == 0) { continue; }
		// Skyggen av de smaa synes ikke, saa de lages uten.
		AddModel(*FString::Printf(TEXT("Stones/SM_Stone_%d"), Index % Kinds + 1), Index < Kinds, 8000.f)->AddInstances(Transforms[Index], false, true, false);
	}
}

void ALandskapActor::BuildEdge()
{
	using namespace LandskapPriv;
	// Steiner og busker viser hvor slagfeltet slutter, uten mur.
	const TCHAR* const Names[] = { TEXT("Stones/SM_Stone_1"), TEXT("Stones/SM_Stone_2"), TEXT("Stones/SM_Stone_3"), TEXT("Stones/SM_Stone_Boulder_1"), TEXT("Foliage/SM_Fol_Bush_1"), TEXT("Foliage/SM_Fol_Bush_2") };
	const float Scales[] = { 1.5f, 1.4f, 1.0f, 0.75f, 1.0f, 0.85f };
	TArray<FTransform> Transforms[UE_ARRAY_COUNT(Names)];
	FRandomStream Random(9);
	for (int32 Side = 0; Side < 4; ++Side)
	{
		for (float Along = -Edge - 250.f; Along < Edge + 250.f; Along += Random.FRandRange(130.f, 260.f))
		{
			const FVector Spot = FRotator(0.f, 90.f * Side, 0.f).RotateVector(FVector(Edge + Random.FRandRange(150.f, 380.f), Along, 0.f));
			const int32 Kind = Random.RandRange(0, UE_ARRAY_COUNT(Names) - 1);
			Transforms[Kind].Add(Place(Random, Spot.X, Spot.Y, Scales[Kind] * Random.FRandRange(0.75f, 1.2f)));
		}
	}
	for (int32 Kind = 0; Kind < UE_ARRAY_COUNT(Names); ++Kind) { AddModel(Names[Kind], true, 0.f)->AddInstances(Transforms[Kind], false, true, false); }
}

void ALandskapActor::BuildForest()
{
	using namespace LandskapPriv;
	const TCHAR* const Names[] = { TEXT("Trees/SM_Tree_Birch_1"), TEXT("Trees/SM_Tree_Birch_2"), TEXT("Trees/SM_Tree_Broadleaf_1"), TEXT("Trees/SM_Tree_Broadleaf_2") };
	TArray<FTransform> Transforms[UE_ARRAY_COUNT(Names)];
	FRandomStream Random(3);
	constexpr float Reach = Edge + 9000.f;
	constexpr float Spacing = 760.f;
	for (float GridX = -Reach; GridX < Reach; GridX += Spacing)
	{
		for (float GridY = -Reach; GridY < Reach; GridY += Spacing)
		{
			const float X = GridX + Random.FRandRange(0.f, Spacing * 0.8f);
			const float Y = GridY + Random.FRandRange(0.f, Spacing * 0.8f);
			const float Out = Outside(X, Y);
			// Aapent mot kameraet, ellers staar kronene foran spilleren.
			if (Out < 750.f || X < -Edge - 200.f || Random.FRand() < 0.18f || Landskap::Path(X, Y) > 0.f) { continue; }
			Transforms[Random.RandRange(0, UE_ARRAY_COUNT(Names) - 1)].Add(Place(Random, X, Y, Random.FRandRange(0.75f, 1.2f), 10.f));
		}
	}
	for (int32 Kind = 0; Kind < UE_ARRAY_COUNT(Names); ++Kind) { AddModel(Names[Kind], true, 0.f)->AddInstances(Transforms[Kind], false, true, false); }
}

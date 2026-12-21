#include "ArenaActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/EngineTypes.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "HordespillTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"

// Eget navn, saa hjelperne ikke kolliderer med andre filer i unity-bygg.
namespace ArenaParts
{
	// Murens innside ligger litt utenfor der spilleren stopper.
	constexpr float WallInner = Hordespill::ArenaHalfSize + 60.f;
	constexpr float WallThickness = 90.f;

	// Alle BasicShapes er 100 cm store med origo i midten.
	void AddShape(UInstancedStaticMeshComponent* Mesh, const FTransform& Transform, const FLinearColor& Color, float Glow = 0.f)
	{
		const int32 Index = Mesh->AddInstance(Transform);
		const float Data[Hordespill::ToonCustomDataFloats] = { Color.R, Color.G, Color.B, 0.f, Glow };
		Mesh->SetCustomData(Index, MakeArrayView(Data));
	}

	FTransform Shape(const FVector& Location, const FVector& SizeCm, const FRotator& Rotation = FRotator::ZeroRotator)
	{
		return FTransform(Rotation, Location, SizeCm / 100.0);
	}

	FLinearColor Shade(const FColor& Color, float Factor)
	{
		const FLinearColor Linear(Color);
		return FLinearColor(Linear.R * Factor, Linear.G * Factor, Linear.B * Factor);
	}
}

AArenaActor::AArenaActor()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ToonMaterial(Hordespill::ToonInstancedMaterialPath);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ToonPostProcess(Hordespill::ToonPostProcessPath);

	auto MakeMesh = [this, Root](const TCHAR* Name, UStaticMesh* Mesh, bool bCastShadow)
	{
		UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Component->SetupAttachment(Root);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(Mesh);
		Component->SetMaterial(0, ToonMaterial.Object);
		Component->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
		Component->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Component->SetCanEverAffectNavigation(false);
		Component->SetCastShadow(bCastShadow);
		return Component;
	};
	FloorPlanes = MakeMesh(TEXT("FloorPlanes"), PlaneMesh.Object, false);
	FloorDiscs = MakeMesh(TEXT("FloorDiscs"), CylinderMesh.Object, false);
	Cubes = MakeMesh(TEXT("Cubes"), CubeMesh.Object, true);
	Cylinders = MakeMesh(TEXT("Cylinders"), CylinderMesh.Object, true);
	Cones = MakeMesh(TEXT("Cones"), ConeMesh.Object, true);
	Spheres = MakeMesh(TEXT("Spheres"), SphereMesh.Object, true);

	// Hvit sol paa styrke PI: PP_Toon leser da NoL * skygge direkte. Skyggefargen kommer fra PP_Toon,
	// saa et SkyLight trengs ikke. Endres styrken, flyttes ogsaa lystrinnene.
	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetIntensity(UE_PI);
	Sun->SetLightColor(FLinearColor::White);
	Sun->SetLightSourceAngle(0.f);
	Sun->SetLightSourceSoftAngle(0.f);
	Sun->SetDynamicShadowDistanceMovableLight(6000.f);
	Sun->SetDynamicShadowCascades(2);

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;

	FPostProcessSettings& PP = PostProcess->Settings;
	// Fast eksponering paa 1 og ingen filmkurve, saa fargene blir som i HordespillTypes.h.
	PP.bOverride_AutoExposureMethod = true;
	PP.AutoExposureMethod = AEM_Manual;
	PP.bOverride_AutoExposureBias = true;
	PP.AutoExposureBias = 0.f;
	PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PP.AutoExposureApplyPhysicalCameraExposure = false;
	PP.bOverride_LocalExposureHighlightContrastScale = true;
	PP.LocalExposureHighlightContrastScale = 1.f;
	PP.bOverride_LocalExposureShadowContrastScale = true;
	PP.LocalExposureShadowContrastScale = 1.f;
	PP.bOverride_ToneCurveAmount = true;
	PP.ToneCurveAmount = 0.f;
	PP.bOverride_ExpandGamut = true;
	PP.ExpandGamut = 0.f;
	PP.bOverride_BlueCorrection = true;
	PP.BlueCorrection = 0.f;
	// Bare flater lysere enn 1 (Glow) gir bloom.
	PP.bOverride_BloomMethod = true;
	PP.BloomMethod = BM_SOG;
	PP.bOverride_BloomIntensity = true;
	PP.BloomIntensity = 0.5f;
	PP.bOverride_BloomThreshold = true;
	PP.BloomThreshold = 1.f;
	PP.bOverride_MotionBlurAmount = true;
	PP.MotionBlurAmount = 0.f;
	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = 0.f;
	PP.bOverride_SceneFringeIntensity = true;
	PP.SceneFringeIntensity = 0.f;
	PP.bOverride_FilmGrainIntensity = true;
	PP.FilmGrainIntensity = 0.f;
	// PP_Toon lager lyset selv, saa GI, refleksjoner og AO er bortkastet tid.
	PP.bOverride_DynamicGlobalIlluminationMethod = true;
	PP.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	PP.bOverride_ReflectionMethod = true;
	PP.ReflectionMethod = EReflectionMethod::None;
	PP.bOverride_AmbientOcclusionIntensity = true;
	PP.AmbientOcclusionIntensity = 0.f;
	if (ToonPostProcess.Succeeded())
	{
		PP.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, ToonPostProcess.Object));
	}
}

void AArenaActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// -HordeKart=1 starter paa det andre kartet.
	int32 Start = LookIndex;
	FParse::Value(FCommandLine::Get(), TEXT("HordeKart="), Start);
	SetLook(Start);
}

void AArenaActor::NextLook()
{
	SetLook(LookIndex + 1);
}

void AArenaActor::SetLook(int32 Index)
{
	const TConstArrayView<FArenaLook> Looks = Hordespill::GetArenaLooks();
	LookIndex = FMath::Max(Index, 0) % Looks.Num();
	const FArenaLook& Look = Looks[LookIndex];

	UInstancedStaticMeshComponent* const All[] = { FloorPlanes, FloorDiscs, Cubes, Cylinders, Cones, Spheres };
	for (UInstancedStaticMeshComponent* Mesh : All) { Mesh->ClearInstances(); }

	BuildFloor(Look);
	BuildGround(Look);
	BuildWalls(Look);
	BuildLanterns(Look);
	BuildSurroundings(Look);
	BuildGate(Look);
	UE_LOG(LogTemp, Display, TEXT("KART %d %s"), LookIndex, Look.Name);

	Sun->SetRelativeRotation(Look.Sun);
	TArray<FWeightedBlendable>& Blendables = PostProcess->Settings.WeightedBlendables.Array;
	if (!ToonLook && Blendables.Num() > 0)
	{
		ToonLook = UMaterialInstanceDynamic::Create(Cast<UMaterialInterface>(Blendables[0].Object), this);
		Blendables[0].Object = ToonLook;
	}
	if (ToonLook)
	{
		ToonLook->SetVectorParameterValue(TEXT("LightTint"), Look.LightTint);
		ToonLook->SetVectorParameterValue(TEXT("MidTint"), Look.MidTint);
		ToonLook->SetVectorParameterValue(TEXT("ShadowTint"), Look.ShadowTint);
		ToonLook->SetVectorParameterValue(TEXT("Background"), FLinearColor(Look.Background));
	}
}

void AArenaActor::BuildFloor(const FArenaLook& Look)
{
	using namespace ArenaParts;

	FRandomStream Random(7);

	// Moerk grunn utenfor, fuge under hellene. Hellene ligger i Z = 0.
	AddShape(FloorPlanes, Shape(FVector(0, 0, -8), FVector(40000, 40000, 100)), FLinearColor(Look.Outside));
	const float FloorSize = (WallInner + WallThickness * 0.5f) * 2.f;
	AddShape(FloorPlanes, Shape(FVector(0, 0, -1), FVector(FloorSize, FloorSize, 100)), FLinearColor(Look.Joint));

	// Heller i murforband: annenhver rad er forskjoevet, saa bevegelse leses i begge retninger.
	constexpr int32 Rows = 24;
	constexpr float Joint = 9.f;
	const float Cell = WallInner * 2.f / Rows;
	for (int32 Row = 0; Row < Rows; ++Row)
	{
		const float X = -WallInner + (Row + 0.5f) * Cell;
		const bool bShifted = (Row % 2) != 0;
		for (int32 Column = 0; Column < Rows + (bShifted ? 1 : 0); ++Column)
		{
			const float Left = -WallInner + (Column - (bShifted ? 0.5f : 0.f)) * Cell;
			const float Y0 = FMath::Max(Left, -WallInner);
			const float Y1 = FMath::Min(Left + Cell, WallInner);
			const FLinearColor Color = Shade(Random.FRand() < 0.3f ? Look.TileAlt : Look.Tile, 1.f + Random.FRandRange(-Look.TileVariation, Look.TileVariation));
			const FVector Center(X, (Y0 + Y1) * 0.5f, 0.f);
			if (Random.FRand() < Look.MissingTiles)
			{
				// Knust helle: to skjeve biter med grunnen synlig mellom.
				AddShape(FloorPlanes, Shape(Center + FVector(0, -Cell * 0.24f, 0), FVector(Cell * 0.72f, (Y1 - Y0) * 0.4f, 100), FRotator(0, 7, 0)), Color);
				AddShape(FloorPlanes, Shape(Center + FVector(Cell * 0.1f, Cell * 0.24f, 0), FVector(Cell * 0.6f, (Y1 - Y0) * 0.34f, 100), FRotator(0, -9, 0)), Color);
				continue;
			}
			AddShape(FloorPlanes, Shape(Center, FVector(Cell - Joint, Y1 - Y0 - Joint, 100)), Color);
		}
	}

	// To ringer lagt i gulvet, slitt bort her og der.
	for (const float Radius : { 620.f, 1900.f })
	{
		const int32 Segments = FMath::CeilToInt(Radius / 16.f);
		const float Length = UE_TWO_PI * Radius / Segments + 2.f;
		int32 Worn = 0;
		for (int32 i = 0; i < Segments; ++i)
		{
			if (Worn == 0 && Random.FRand() < 0.05f) { Worn = Random.RandRange(2, 7); }
			if (Worn > 0) { --Worn; continue; }
			const FRotator Yaw(0.f, 360.f * i / Segments, 0.f);
			AddShape(FloorPlanes, Shape(Yaw.RotateVector(FVector(Radius, 0, 0.4)), FVector(20, Length, 100), Yaw), FLinearColor(Look.Inlay));
			if (i % 10 == 0) { AddShape(FloorPlanes, Shape(Yaw.RotateVector(FVector(Radius, 0, 0.5)), FVector(62, 62, 100), Yaw + FRotator(0, 45, 0)), FLinearColor(Look.Inlay)); }
		}
	}
}

void AArenaActor::BuildGround(const FArenaLook& Look)
{
	using namespace ArenaParts;

	FRandomStream Random(11);
	auto Anywhere = [&Random](float Margin) { return FVector(Random.FRandRange(-WallInner + Margin, WallInner - Margin), Random.FRandRange(-WallInner + Margin, WallInner - Margin), 0.0); };

	// Flekker av mose eller stoev: noen flate skiver i klynge. Papirtynne, saa de faar ingen kontur.
	for (int32 i = 0; i < Look.Patches; ++i)
	{
		const FVector Center = Anywhere(200.f);
		const float Size = Random.FRandRange(90.f, 230.f);
		for (int32 Part = 0; Part < 11; ++Part)
		{
			const FVector Offset = FRotator(0, Random.FRandRange(0.f, 360.f), 0).RotateVector(FVector(Size * Random.FRandRange(0.05f, 0.75f), 0, 0.2));
			const float Width = Size * Random.FRandRange(0.18f, 0.6f);
			AddShape(FloorDiscs, Shape(Center + Offset, FVector(Width, Width * Random.FRandRange(0.6f, 1.f), 0.05), FRotator(0, Random.FRandRange(0.f, 180.f), 0)), FLinearColor(Look.Patch));
		}
	}

	// Sprekker: brukne linjer som smalner mot endene, moerk kant under en smal kjerne.
	for (int32 i = 0; i < Look.Cracks; ++i)
	{
		FVector From = Anywhere(400.f);
		float Heading = Random.FRandRange(0.f, 360.f);
		const int32 Steps = Random.RandRange(9, 18);
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Heading += Random.FRandRange(-50.f, 50.f);
			const float Length = Random.FRandRange(34.f, 92.f);
			const float Width = 2.f + 7.f * FMath::Sin(UE_PI * (Step + 0.6f) / Steps);
			auto Segment = [&](float Yaw, float Long, float Wide)
			{
				const FVector Middle = From + FRotator(0, Yaw, 0).RotateVector(FVector(Long * 0.5, 0, 0));
				AddShape(FloorPlanes, Shape(Middle + FVector(0, 0, 0.6), FVector(Long + Wide * 1.6f, Wide * 2.6f, 100), FRotator(0, Yaw, 0)), FLinearColor(Look.CrackRim));
				AddShape(FloorPlanes, Shape(Middle + FVector(0, 0, 0.9), FVector(Long + Wide * 0.4f, Wide, 100), FRotator(0, Yaw, 0)), FLinearColor(Look.CrackCore), Look.CrackGlow);
			};
			Segment(Heading, Length, Width);
			if (Random.FRand() < 0.35f) { Segment(Heading + (Random.FRand() < 0.5f ? 55.f : -55.f), Length * 0.8f, Width * 0.5f); }
			From += FRotator(0, Heading, 0).RotateVector(FVector(Length, 0, 0));
			if (FMath::Max(FMath::Abs(From.X), FMath::Abs(From.Y)) > WallInner - 160.f) { break; }
		}
	}

	// Gresstuster som flate blad i vifte, tettest langs muren. Flate, saa de verken faar kontur eller skjuler noe.
	for (int32 i = 0; i < Look.GrassTufts; ++i)
	{
		FVector Center = Anywhere(30.f);
		if (Random.FRand() < 0.6f)
		{
			const float Edge = (WallInner - Random.FRandRange(15.f, 230.f)) * (Random.FRand() < 0.5f ? -1.f : 1.f);
			(Random.FRand() < 0.5f ? Center.X : Center.Y) = Edge;
		}
		const float Heading = Random.FRandRange(-50.f, 50.f);
		const float Size = Random.FRandRange(0.7f, 1.25f);
		for (int32 Blade = 0; Blade < 5; ++Blade)
		{
			const FRotator Yaw(0.f, Heading + (Blade - 2) * 27.f, 0.f);
			const float Length = Size * (Blade == 2 ? 58.f : Random.FRandRange(34.f, 50.f));
			AddShape(FloorDiscs, Shape(Center + Yaw.RotateVector(FVector(Length * 0.5f, 0, 1.2 + Blade * 0.1)), FVector(Length, 10.f * Size, 0.05), Yaw), Shade(Look.Grass, Blade % 2 ? 0.75f : 1.1f));
		}
	}
}

void AArenaActor::BuildWalls(const FArenaLook& Look)
{
	using namespace ArenaParts;

	FRandomStream Random(21);
	constexpr int32 Blocks = 22;
	const float Length = WallInner * 2.f / Blocks;
	const float Center = WallInner + WallThickness * 0.5f;

	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FTransform SideTransform(FRotator(0.f, 90.f * Side, 0.f));
		for (int32 i = 0; i < Blocks; ++i)
		{
			const float Y = -WallInner + (i + 0.5f) * Length;
			if (Random.FRand() < Look.WallMissing)
			{
				// Rast: noen steiner markerer fortsatt kanten.
				for (int32 Rock = 0; Rock < 4; ++Rock)
				{
					const float Size = Random.FRandRange(38.f, 78.f);
					AddShape(Cubes, Shape(FVector(Center + Random.FRandRange(-20.f, 50.f), Y + (Rock - 1.5f) * Length * 0.24f, Size * 0.25f), FVector(Size, Size * 1.2f, Size * 0.8f),
						FRotator(Random.FRandRange(-20.f, 20.f), Random.FRandRange(0.f, 90.f), Random.FRandRange(-20.f, 20.f))) * SideTransform, Shade(Look.Wall, Random.FRandRange(0.85f, 1.05f)));
				}
				continue;
			}
			const float Height = Random.FRandRange(52.f, 84.f);
			AddShape(Cubes, Shape(FVector(Center, Y, Height * 0.5f - 5.f), FVector(WallThickness, Length - 6.f, Height + 10.f)) * SideTransform,
				Shade(Look.Wall, Random.FRandRange(0.88f, 1.08f)));
			AddShape(Cubes, Shape(FVector(Center, Y, Height + 7.f), FVector(WallThickness + 16.f, Length - 14.f, 14.f)) * SideTransform, FLinearColor(Look.WallCap));
		}
		// Hjoernestein
		AddShape(Cubes, Shape(FVector(Center, Center, 60.f), FVector(150, 150, 140)) * SideTransform, FLinearColor(Look.Wall));
		AddShape(Cubes, Shape(FVector(Center, Center, 139.f), FVector(172, 172, 18)) * SideTransform, FLinearColor(Look.Trim));
	}
}

void AArenaActor::BuildLanterns(const FArenaLook& Look)
{
	using namespace ArenaParts;

	// Steinlykter. Staar saa langt ute at de ikke dekker figuren naar den er ved kanten.
	const float Out = WallInner + 200.f;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FTransform SideTransform(FRotator(0.f, 90.f * Side, 0.f));
		for (const float Y : { -2250.f, -750.f, 750.f, 2250.f })
		{
			AddShape(Cubes, Shape(FVector(Out, Y, 14), FVector(104, 104, 44)) * SideTransform, FLinearColor(Look.Wall));
			AddShape(Cylinders, Shape(FVector(Out, Y, 92), FVector(38, 38, 130)) * SideTransform, FLinearColor(Look.Stone));
			AddShape(Cubes, Shape(FVector(Out, Y, 162), FVector(92, 92, 14)) * SideTransform, FLinearColor(Look.WallCap));
			AddShape(Cubes, Shape(FVector(Out, Y, 196), FVector(54, 54, 56)) * SideTransform, FLinearColor(Look.Lantern), Look.LanternGlow);
			AddShape(Spheres, Shape(FVector(Out - 27, Y, 196), FVector(12, 30, 34)) * SideTransform, FLinearColor(Look.LanternCore), Look.LanternGlow);
			AddShape(Cones, Shape(FVector(Out, Y, 250), FVector(150, 150, 56)) * SideTransform, FLinearColor(Look.Stone));
			AddShape(Spheres, Shape(FVector(Out, Y, 282), FVector(24, 24, 24)) * SideTransform, FLinearColor(Look.Trim));
		}
	}
}

void AArenaActor::AddPart(const FArenaLook& Look, EArenaPart Part, const FTransform& Place, FRandomStream& Random)
{
	using namespace ArenaParts;

	// -X peker mot arenaen.
	switch (Part)
	{
	case EArenaPart::Pillar:
	{
		const float Height = Random.FRandRange(170.f, 460.f);
		AddShape(Cubes, Shape(FVector(0, 0, 18), FVector(150, 150, 50)) * Place, FLinearColor(Look.Wall));
		AddShape(Cylinders, Shape(FVector(0, 0, 40 + Height * 0.5f), FVector(96, 96, Height)) * Place, FLinearColor(Look.Stone));
		// Knekt topp
		AddShape(Cylinders, Shape(FVector(6, 0, 40 + Height), FVector(92, 92, 60), FRotator(14, 0, 9)) * Place, FLinearColor(Look.WallCap));
		AddShape(Cylinders, Shape(FVector(0, 0, 64), FVector(112, 112, 16)) * Place, FLinearColor(Look.Trim));
		break;
	}
	case EArenaPart::FallenPillar:
		for (int32 i = 0; i < 3; ++i)
		{
			AddShape(Cylinders, Shape(FVector(i * 14.f, (i - 1) * 190.f, 40), FVector(92, 92, 165), FRotator(0, Random.FRandRange(-10.f, 10.f), 90)) * Place, Shade(Look.Stone, 1.f + 0.08f * i));
		}
		break;
	case EArenaPart::Stone:
	{
		const float Height = Random.FRandRange(230.f, 380.f);
		AddShape(Cubes, Shape(FVector(0, 0, Height * 0.5f), FVector(80, 160, Height)) * Place, FLinearColor(Look.Stone));
		AddShape(Cubes, Shape(FVector(0, 0, Height + 22.f), FVector(58, 108, 46)) * Place, FLinearColor(Look.Stone));
		AddShape(Spheres, Shape(FVector(-40, 0, Height * 0.66f), FVector(8, 42, 100)) * Place, FLinearColor(Look.Lantern), Look.LanternGlow * 0.6f);
		AddShape(Spheres, Shape(FVector(-40, 0, Height * 0.38f), FVector(8, 26, 48)) * Place, FLinearColor(Look.Trim));
		break;
	}
	case EArenaPart::Tree:
	{
		const float Size = Random.FRandRange(0.8f, 1.3f);
		AddShape(Cylinders, Shape(FVector(0, 0, 100) * Size, FVector(44, 44, 240) * Size) * Place, FLinearColor(Look.Trunk));
		const float Tint = Random.FRandRange(0.85f, 1.15f);
		AddShape(Spheres, Shape(FVector(0, 0, 280) * Size, FVector(330, 330, 210) * Size) * Place, Shade(Look.LeafDark, Tint));
		AddShape(Spheres, Shape(FVector(-50, 60, 370) * Size, FVector(240, 250, 180) * Size) * Place, Shade(Look.Leaf, Tint));
		AddShape(Spheres, Shape(FVector(40, -60, 410) * Size, FVector(190, 190, 150) * Size) * Place, Shade(Look.Leaf, Tint * 1.12f));
		break;
	}
	case EArenaPart::Bush:
		for (int32 i = 0; i < 4; ++i)
		{
			const float Size = Random.FRandRange(80.f, 150.f);
			AddShape(Spheres, Shape(FVector(Random.FRandRange(-60.f, 60.f), (i - 1.5f) * 75.f, Size * 0.25f), FVector(Size, Size, Size * 0.8f)) * Place, FLinearColor(i % 2 ? Look.Leaf : Look.LeafDark));
		}
		break;
	default:
		for (int32 i = 0; i < 4; ++i)
		{
			const float Size = Random.FRandRange(50.f, 140.f);
			AddShape(Cubes, Shape(FVector(Random.FRandRange(-90.f, 90.f), (i - 1.5f) * 85.f, Size * 0.2f), FVector(Size, Size * 1.2f, Size * 0.8f),
				FRotator(Random.FRandRange(-25.f, 25.f), Random.FRandRange(0.f, 90.f), Random.FRandRange(-25.f, 25.f))) * Place, Shade(Look.Stone, Random.FRandRange(0.85f, 1.2f)));
		}
		break;
	}
}

void AArenaActor::BuildSurroundings(const FArenaLook& Look)
{
	using namespace ArenaParts;

	FRandomStream Random(42);
	float Total = 0.f;
	for (const float Weight : Look.Weights) { Total += Weight; }

	// Kameraet ser inn fra -X. Alt her er lavt nok, eller langt nok ute, til aldri aa dekke spilleren.
	struct FRow { float Out; float Step; };
	const FRow Rows[] = { { 560.f, 430.f }, { 1050.f, 480.f }, { 1600.f, 560.f } };
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FTransform SideTransform(FRotator(0.f, 90.f * Side, 0.f));
		for (const FRow& Row : Rows)
		{
			const float Reach = WallInner + Row.Out;
			for (float Y = -Reach; Y < Reach; Y += Row.Step)
			{
				// Plass til porten midt paa siden lengst fra kameraet.
				if (Side == 0 && FMath::Abs(Y) < 620.f) { continue; }
				float Pick = Random.FRandRange(0.f, Total);
				int32 Part = 0;
				while (Part + 1 < static_cast<int32>(EArenaPart::Count) && Pick >= Look.Weights[Part]) { Pick -= Look.Weights[Part++]; }
				const FTransform Place = FTransform(FRotator(0.f, Random.FRandRange(-25.f, 25.f), 0.f),
					FVector(Reach + Random.FRandRange(-80.f, 160.f), Y + Random.FRandRange(-110.f, 110.f), 0.f)) * SideTransform;
				AddPart(Look, static_cast<EArenaPart>(Part), Place, Random);
			}
		}
	}
}

void AArenaActor::BuildGate(const FArenaLook& Look)
{
	using namespace ArenaParts;

	// Landemerket: en stor port oeverst i bildet.
	const FTransform Place(FVector(WallInner + 250.f, 0.f, 0.f));
	for (int32 Step = 0; Step < 3; ++Step)
	{
		AddShape(Cubes, Shape(FVector(Step * 50.f, 0, 10.f + Step * 22.f), FVector(420 - Step * 60, 960 - Step * 70, 30)) * Place, FLinearColor(Step == 1 ? Look.WallCap : Look.Wall));
	}
	if (Look.bRoundGate)
	{
		// Maaneport: ring av steiner, med en smal lysende ring inni.
		constexpr int32 Segments = 26;
		for (int32 i = 0; i < Segments; ++i)
		{
			const float Angle = 360.f * i / Segments;
			const FRotator Roll(0.f, 0.f, Angle);
			const FVector Center(80, 0, 370);
			AddShape(Cubes, Shape(Center + Roll.RotateVector(FVector(0, 0, 310)), FVector(120, 82, 78), Roll) * Place, Shade(i % 2 ? Look.Stone : Look.Wall, 1.f));
			AddShape(Cubes, Shape(Center + Roll.RotateVector(FVector(0, 0, 262)), FVector(60, 70, 10), Roll) * Place, FLinearColor(Look.Lantern), Look.LanternGlow * 0.6f);
		}
		return;
	}
	for (const float Y : { -300.f, 300.f })
	{
		AddShape(Cubes, Shape(FVector(80, Y, 270), FVector(150, 150, 460)) * Place, FLinearColor(Look.Stone));
		AddShape(Cubes, Shape(FVector(80, Y, 490), FVector(190, 190, 40)) * Place, FLinearColor(Look.WallCap));
		AddShape(Spheres, Shape(FVector(2, Y, 300), FVector(10, 50, 170)) * Place, FLinearColor(Look.Lantern), Look.LanternGlow * 0.6f);
	}
	// Bjelken er knekt: den ene halvdelen ligger skjevt.
	AddShape(Cubes, Shape(FVector(80, -190, 555), FVector(170, 440, 90)) * Place, FLinearColor(Look.Stone));
	AddShape(Cubes, Shape(FVector(80, -190, 610), FVector(200, 480, 24)) * Place, FLinearColor(Look.Trim));
	AddShape(Cubes, Shape(FVector(-20, 170, 150), FVector(160, 330, 90), FRotator(0, 12, 38)) * Place, FLinearColor(Look.Stone));
}

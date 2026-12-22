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
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "UObject/ConstructorHelpers.h"

// Eget navn, saa hjelperne ikke kolliderer med andre filer i unity-bygg.
namespace ArenaParts
{
	// Murens innside ligger litt utenfor der spilleren stopper.
	constexpr float WallInner = Hordespill::ArenaHalfSize + 60.f;
	constexpr float WallThickness = 90.f;

	// Varm sand. Verken svarte fiender, roed kappe eller kremhvit hette forsvinner mot den.
	const FColor SandJoint(0xAE, 0x94, 0x78);
	const FColor SandTile(0xCD, 0xB5, 0x93);
	const FColor SandInlay(0xE2, 0xCD, 0xAB);
	const FColor SandDark(0xB9, 0x9C, 0x7E);
	const FColor WallStone(0xA5, 0x92, 0x8C);
	const FColor WallCap(0xC8, 0xB4, 0xA4);
	const FColor PillarStone(0x7A, 0x68, 0x72);
	const FColor Outside(0x2A, 0x1C, 0x33);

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
		Component->SetMobility(EComponentMobility::Static);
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
	Sun->SetRelativeRotation(FRotator(-52.f, -40.f, 0.f));
	Sun->SetIntensity(UE_PI);
	Sun->SetLightColor(FLinearColor::White);
	Sun->SetLightSourceAngle(0.f);
	Sun->SetLightSourceSoftAngle(0.f);
	Sun->SetDynamicShadowDistanceMovableLight(6000.f);
	Sun->SetDynamicShadowCascades(2);

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;

	SetUpPostProcess(PostProcess->Settings);
	if (ToonPostProcess.Succeeded())
	{
		PostProcess->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, ToonPostProcess.Object));
	}
}

void AArenaActor::SetUpPostProcess(FPostProcessSettings& PP)
{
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
}

void AArenaActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	UInstancedStaticMeshComponent* const All[] = { FloorPlanes, FloorDiscs, Cubes, Cylinders, Cones, Spheres };
	for (UInstancedStaticMeshComponent* Mesh : All) { Mesh->ClearInstances(); }

	BuildFloor();
	BuildWalls();
	BuildLanterns();
	BuildStones();
}

void AArenaActor::BuildFloor()
{
	using namespace ArenaParts;

	FRandomStream Random(7);

	// Moerk grunn utenfor, fuge under hellene. Hellene ligger i Z = 0.
	AddShape(FloorPlanes, Shape(FVector(0, 0, -8), FVector(40000, 40000, 100)), FLinearColor(Outside));
	const float FloorSize = (WallInner + WallThickness * 0.5f) * 2.f;
	AddShape(FloorPlanes, Shape(FVector(0, 0, -1), FVector(FloorSize, FloorSize, 100)), FLinearColor(SandJoint));

	// Heller i murforband: annenhver rad er forskjoevet, saa bevegelse leses i begge retninger.
	constexpr int32 Rows = 20;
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
			AddShape(FloorPlanes, Shape(FVector(X, (Y0 + Y1) * 0.5f, 0.f), FVector(Cell - Joint, Y1 - Y0 - Joint, 100)),
				Shade(SandTile, Random.FRandRange(0.93f, 1.05f)));
		}
	}

	// Ringer med kronblad, samme motiv som bak Ildri paa karakterarket.
	struct FRing { float Radius; float Width; int32 Petals; FVector2f PetalSize; };
	const FRing Rings[] = {
		{ 420.f, 16.f, 8, FVector2f(190.f, 54.f) },
		{ 1300.f, 22.f, 16, FVector2f(260.f, 74.f) },
		{ 2350.f, 26.f, 28, FVector2f(300.f, 84.f) },
	};
	for (const FRing& Ring : Rings)
	{
		const int32 Segments = FMath::CeilToInt(Ring.Radius / 14.f);
		const float Length = UE_TWO_PI * Ring.Radius / Segments + 2.f;
		for (int32 i = 0; i < Segments; ++i)
		{
			const float Angle = 360.f * i / Segments;
			const FRotator Yaw(0.f, Angle, 0.f);
			AddShape(FloorPlanes, Shape(Yaw.RotateVector(FVector(Ring.Radius, 0, 0.4)), FVector(Ring.Width, Length, 100), Yaw), FLinearColor(SandInlay));
		}
		for (int32 i = 0; i < Ring.Petals; ++i)
		{
			const FRotator Yaw(0.f, 360.f * (i + 0.5f) / Ring.Petals, 0.f);
			// Papirtynne sylindre: toppen har normal rett opp, saa de faar ingen kontur. Klemte kuler beholder kulenormaler.
			AddShape(FloorDiscs, Shape(Yaw.RotateVector(FVector(Ring.Radius, 0, 0.5)), FVector(Ring.PetalSize.X, Ring.PetalSize.Y, 0.05), Yaw), FLinearColor(SandInlay));
			AddShape(FloorDiscs, Shape(Yaw.RotateVector(FVector(Ring.Radius, 0, 0.9)), FVector(Ring.PetalSize.X * 0.55f, Ring.PetalSize.Y * 0.4f, 0.05), Yaw), FLinearColor(SandDark));
			const FRotator Between(0.f, 360.f * i / Ring.Petals, 0.f);
			AddShape(FloorDiscs, Shape(Between.RotateVector(FVector(Ring.Radius + 110.f, 0, 0.5)), FVector(26, 26, 0.05)), FLinearColor(SandInlay));
		}
	}
}

void AArenaActor::BuildWalls()
{
	using namespace ArenaParts;

	FRandomStream Random(21);
	constexpr int32 Blocks = 20;
	const float Length = WallInner * 2.f / Blocks;
	const float Center = WallInner + WallThickness * 0.5f;

	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FTransform SideTransform(FRotator(0.f, 90.f * Side, 0.f));
		for (int32 i = 0; i < Blocks; ++i)
		{
			const float Y = -WallInner + (i + 0.5f) * Length;
			const float Height = Random.FRandRange(58.f, 78.f);
			AddShape(Cubes, Shape(FVector(Center, Y, Height * 0.5f - 5.f), FVector(WallThickness, Length - 6.f, Height + 10.f)) * SideTransform,
				Shade(WallStone, Random.FRandRange(0.88f, 1.08f)));
			AddShape(Cubes, Shape(FVector(Center, Y, Height + 7.f), FVector(WallThickness + 16.f, Length - 14.f, 14.f)) * SideTransform, FLinearColor(WallCap));
		}
		// Hjoernestein
		AddShape(Cubes, Shape(FVector(Center, Center, 60.f), FVector(150, 150, 140)) * SideTransform, FLinearColor(WallStone));
		AddShape(Cubes, Shape(FVector(Center, Center, 139.f), FVector(172, 172, 18)) * SideTransform, FLinearColor(Hordespill::Gold));
	}
}

void AArenaActor::BuildLanterns()
{
	using namespace ArenaParts;

	// Stolper med gloestein. Staar saa langt ute at de ikke dekker figuren naar den er ved kanten.
	const float Out = WallInner + 330.f;
	const float Along[] = { -2250.f, -750.f, 750.f, 2250.f };
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FTransform SideTransform(FRotator(0.f, 90.f * Side, 0.f));
		for (const float Y : Along)
		{
			AddShape(Cubes, Shape(FVector(Out, Y, 20), FVector(110, 110, 56)) * SideTransform, FLinearColor(WallStone));
			AddShape(Cylinders, Shape(FVector(Out, Y, 130), FVector(34, 34, 180)) * SideTransform, FLinearColor(PillarStone));
			// Skaal av gull, opp ned kjegle
			AddShape(Cones, Shape(FVector(Out, Y, 226), FVector(110, 110, 50), FRotator(0, 0, 180)) * SideTransform, FLinearColor(Hordespill::Gold));
			AddShape(Cones, Shape(FVector(Out, Y, 262), FVector(58, 58, 46), FRotator(0, 0, 180)) * SideTransform, FLinearColor(Hordespill::Orange), 2.f);
			AddShape(Cones, Shape(FVector(Out, Y, 330), FVector(58, 58, 90)) * SideTransform, FLinearColor(Hordespill::Orange), 3.f);
		}
	}
}

void AArenaActor::BuildStones()
{
	using namespace ArenaParts;

	// Skjeve bautaer med gloedende kronblad mellom lyktene.
	FRandomStream Random(42);
	const float Out = WallInner + 480.f;
	const float Along[] = { -1500.f, 0.f, 1500.f };
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FTransform SideTransform(FRotator(0.f, 90.f * Side, 0.f));
		for (const float Y : Along)
		{
			const float Height = Random.FRandRange(300.f, 420.f);
			const FTransform Stone = FTransform(
				FRotator(Random.FRandRange(-5.f, 7.f), Random.FRandRange(-20.f, 20.f), Random.FRandRange(-6.f, 6.f)),
				FVector(Out + Random.FRandRange(0.f, 120.f), Y + Random.FRandRange(-150.f, 150.f), -20.f)) * SideTransform;

			AddShape(Cubes, Shape(FVector(0, 0, Height * 0.5f), FVector(90, 170, Height)) * Stone, FLinearColor(PillarStone));
			AddShape(Cubes, Shape(FVector(0, 0, Height + 25.f), FVector(64, 118, 50)) * Stone, FLinearColor(PillarStone));
			AddShape(Cubes, Shape(FVector(10, 135, Height * 0.2f), FVector(80, 90, Height * 0.4f)) * Stone, FLinearColor(WallStone));
			// Siden mot arenaen er -X
			AddShape(Spheres, Shape(FVector(-45, 0, Height * 0.68f), FVector(8, 46, 120)) * Stone, FLinearColor(Hordespill::Orange), 2.f);
			AddShape(Spheres, Shape(FVector(-45, 0, Height * 0.36f), FVector(8, 30, 60)) * Stone, FLinearColor(Hordespill::Yellow), 2.f);
		}
	}
}

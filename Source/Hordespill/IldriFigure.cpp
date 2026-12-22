#include "IldriFigure.h"

#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "FigurRegler.h"
#include "HordeRoster.h"
#include "HordespillTypes.h"
#include "IldriAnim.h"
#include "Meny/Figursider/FigurPositur.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "ReferenceSkeleton.h"
#include "Vaapengrep.h"

DEFINE_LOG_CATEGORY_STATIC(LogIldri, Log, All);

namespace
{
	const TCHAR* const MeshPath = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple");
	const TCHAR* const IdlePath = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle");
	const TCHAR* const RunPath = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd");
	const TCHAR* const FallPath = TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01");
	const TCHAR* const BodyMaterialPath = TEXT("/Game/Materialer/M_ToonFigur");
	const TCHAR* const VertexMaterialPath = TEXT("/Game/Materialer/M_ToonVertex");

	// Samme farger som i Verktoy/ildri_drakt.hlsl
	const FLinearColor HairLight = FLinearColor(FColor(0xDE, 0xDA, 0xEE));
	const FLinearColor HairShade = FLinearColor(FColor(0xB9, 0xB3, 0xDA));
	const FLinearColor Black = FLinearColor(FColor(0x23, 0x22, 0x2E));
	const FLinearColor White = FLinearColor(FColor(0xF1, 0xF1, 0xF7));
	const FLinearColor Blue = FLinearColor(FColor(0x4A, 0x62, 0xB8));
	const FLinearColor Gold = FLinearColor(FColor(0xC0, 0x9A, 0x6B));

	constexpr int32 RibbonPoints = 9;
	constexpr double RibbonSegment = 9.5;
	constexpr int32 TailPoints = 9;
	constexpr double TailSegment = 12.5;
	constexpr int32 RingSides = 10;

	constexpr float StepTime = 1.f / 120.f;
	constexpr double AirDrag = 2.6;
	constexpr double Gravity = 900.0;

	/** Kvadratrot gir jevnere trinn i 8 bit. Materialet kvadrerer. Alfa er glow / 4. */
	FColor Pack(const FLinearColor& Color, float Glow)
	{
		auto Channel = [](float Value) { return static_cast<uint8>(FMath::RoundToInt(FMath::Sqrt(FMath::Clamp(Value, 0.f, 1.f)) * 255.f)); };
		return FColor(Channel(Color.R), Channel(Color.G), Channel(Color.B), static_cast<uint8>(FMath::Clamp(Glow / 4.f, 0.f, 1.f) * 255.f));
	}

	template <typename T>
	T* LoadAsset(const FString& Path)
	{
		return !Path.IsEmpty() && FPackageName::DoesPackageExist(Path) ? LoadObject<T>(nullptr, *Path) : nullptr;
	}
}

// --- Oppbygging ---

bool UIldriFigure::Build(const FHordeCharacter& Character)
{
	if (!BuildModel(Character) && !BuildMannequin()) { return false; }
	CharacterId = Character.Id;
	SetUpHand(Character.Hand);
	UHordeSelection* Selection = UHordeSelection::Get(this);
	if ((Selection ? Selection->GetElement(CharacterId) : Character.Element) == EHordeElement::Fire) { BuildFlame(); }
	SetWeapon(Selection ? Selection->GetWeapon(CharacterId) : UHordeRoster::Get().FindWeapon(Character.DefaultWeapon));
	if (Selection)
	{
		Selection->OnWeaponChanged.AddWeakLambda(this, [this, Selection](FName Who, FName)
		{
			if (Who == CharacterId) { SetWeapon(Selection->GetWeapon(Who)); }
		});
	}
	bSnap = true;
	return true;
}

bool UIldriFigure::AddBody(USkeletalMesh* Mesh)
{
	Body = NewObject<USkeletalMeshComponent>(this);
	Body->SetupAttachment(this);
	Body->SetSkeletalMesh(Mesh);
	Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Body->SetGenerateOverlapEvents(false);
	Body->SetDisablePostProcessBlueprint(true);
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Body->SetAnimInstanceClass(UIldriAnim::StaticClass());
	Body->RegisterComponent();
	Anim = Cast<UIldriAnim>(Body->GetAnimInstance());
	return Anim != nullptr;
}

bool UIldriFigure::BuildModel(const FHordeCharacter& Character)
{
	if (!UHordeRoster::HasModel(Character)) { return false; }
	USkeletalMesh* Mesh = LoadAsset<USkeletalMesh>(Character.Model);
	UMaterialInterface* VertexMaterial = LoadAsset<UMaterialInterface>(VertexMaterialPath);
	if (!Mesh || !VertexMaterial || !AddBody(Mesh))
	{
		UE_LOG(LogIldri, Warning, TEXT("Fant ikke modellen %s, bruker den midlertidige figuren"), *Character.Model);
		return false;
	}
	auto LoadAnimation = [Mesh](const FString& Path)
	{
		UAnimSequence* Sequence = LoadAsset<UAnimSequence>(Path);
		const bool bFits = Sequence && Sequence->GetSkeleton() == Mesh->GetSkeleton();
		if (!bFits) { UE_LOG(LogIldri, Warning, TEXT("Animasjonen '%s' mangler eller har et annet skjelett"), *Path); }
		return bFits ? Sequence : nullptr;
	};
	Anim->Idle = LoadAnimation(Character.Idle);
	for (const FString& Path : UHordeRoster::Get().GetIdleActs(Character))
	{
		// Klippene er pynt og kan mangle, men et klipp som er importert, maa passe.
		if (!FPackageName::DoesPackageExist(Path)) { continue; }
		if (UAnimSequence* Act = LoadAnimation(Path))
		{
			Anim->Acts.Add(Act);
			ActLengths.Add(Act->GetPlayLength());
		}
	}
	const FString Reveal = UHordeRoster::GetRevealPath(Character);
	if (!Reveal.IsEmpty() && FPackageName::DoesPackageExist(Reveal)) { Anim->Reveal = LoadAnimation(Reveal); }
	Anim->Run = LoadAnimation(Character.Run);
	Anim->Fall = LoadAnimation(Character.Death);
	if (!Character.Cast.IsEmpty()) { Anim->Cast = LoadAnimation(Character.Cast); }
	for (const FString& Path : Character.Sweeps) { Anim->Sweeps.Add(LoadAnimation(Path)); }
	SetUpThrow(Character);
	Anim->UpperArmBone = Character.UpperArm;
	Anim->LowerArmBone = Character.LowerArm;
	Anim->HandBone = Character.HandBone;
	HandBone = Character.HandBone;
	Anim->bRightHand = FigurRegler::IsRightHand(HandBone);
	if (Body->GetBoneIndex(HandBone) == INDEX_NONE) { UE_LOG(LogIldri, Warning, TEXT("Modellen har ikke benet '%s'"), *HandBone.ToString()); }
	FlameLift = Character.FlameLift;
	RunRate = Character.RunRate;
	FallRate = Character.DeathRate;
	Turn = Character.Rotation;
	const double Height = Mesh->GetBounds().BoxExtent.Z * 2.0;
	const double Scale = Character.Scale > 0.f ? Character.Scale : Character.Height / FMath::Max(Height, 0.01);
	Body->SetRelativeScale3D(FVector(Scale));
	UE_LOG(LogIldri, Display, TEXT("Modell %s, hoeyde %.1f, skala %.3f"), *Character.Model, Height, Scale);

	Paints.Add(UMaterialInstanceDynamic::Create(VertexMaterial, this));
	TArray<bool> HasBlink;
	for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot)
	{
		UMaterialInstanceDynamic* Paint = Body->CreateDynamicMaterialInstance(Slot);
		float Value = 0.f;
		HasBlink.Add(Paint && Paint->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Blink")), Value));
		if (HasBlink.Last()) { Paints.Add(Paint); }
	}
	bCanBlink = FigurRegler::BlinksWithMaterial(HasBlink);
	return true;
}

bool UIldriFigure::BuildMannequin()
{
	USkeletalMesh* Mesh = LoadAsset<USkeletalMesh>(MeshPath);
	UMaterialInterface* BodyMaterial = LoadAsset<UMaterialInterface>(BodyMaterialPath);
	UMaterialInterface* VertexMaterial = LoadAsset<UMaterialInterface>(VertexMaterialPath);
	UAnimSequence* Idle = LoadAsset<UAnimSequence>(IdlePath);
	UAnimSequence* Run = LoadAsset<UAnimSequence>(RunPath);
	if (!Mesh || !BodyMaterial || !VertexMaterial || !Idle || !Run || !AddBody(Mesh))
	{
		UE_LOG(LogIldri, Warning, TEXT("Mannequinen mangler, bruker enkel figur. Kjoer Verktoy/hent_figur.ps1 og Verktoy/lag_innhold.py"));
		return false;
	}
	bMannequin = true;
	Paints.Add(UMaterialInstanceDynamic::Create(VertexMaterial, this));
	Paints.Add(UMaterialInstanceDynamic::Create(BodyMaterial, this));
	for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot) { Body->SetMaterial(Slot, Paints[1]); }
	Anim->Idle = Idle;
	Anim->Run = Run;
	Anim->Fall = LoadAsset<UAnimSequence>(FallPath);
	Anim->UpperArmBone = TEXT("upperarm_l");
	Anim->LowerArmBone = TEXT("lowerarm_l");
	Anim->HandBone = HandBone = TEXT("hand_l");
	Anim->HeadBone = TEXT("head");
	Anim->HeadScale = 1.28f;
	RunRate = 1.25f;
	FallRate = 1.7f;

	HeadRest = GetRest(TEXT("head"));
	BuildHair();
	BuildSleeves();
	Cloth = AddMesh(this, true);
	for (TArray<FPoint>& Ribbon : Ribbons) { Ribbon.SetNum(RibbonPoints); }
	Tail.SetNum(TailPoints);
	return true;
}

FTransform UIldriFigure::GetRest(FName Bone) const
{
	// Hvilestillingen brukes til aa plassere haar og ermer.
	const FReferenceSkeleton& Skeleton = Body->GetSkeletalMeshAsset()->GetRefSkeleton();
	FTransform Result = FTransform::Identity;
	for (int32 Index = Skeleton.FindBoneIndex(Bone); Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
	{
		Result = Result * Skeleton.GetRefBonePose()[Index];
	}
	return Result;
}

void UIldriFigure::AddToBone(FSurface& Surface, FName Bone)
{
	// Flaten er bygget i figurens hvilestilling og foelger benet derfra.
	UProceduralMeshComponent* Mesh = AddMesh(Body, false);
	Mesh->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, Bone);
	Mesh->SetRelativeTransform(GetRest(Bone).Inverse());
	Mesh->CreateMeshSection(0, Surface.Vertices, Surface.Triangles, Surface.Normals, {}, Surface.Colors, {}, false);
	Mesh->SetMaterial(0, Paints[0]);
}

UProceduralMeshComponent* UIldriFigure::AddMesh(USceneComponent* Parent, bool bWorldSpace)
{
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(Parent);
	Mesh->SetUsingAbsoluteRotation(bWorldSpace);
	Mesh->SetUsingAbsoluteLocation(bWorldSpace);
	Mesh->SetUsingAbsoluteScale(bWorldSpace);
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->RegisterComponent();
	return Mesh;
}

// --- Flater ---

void UIldriFigure::OrientTriangles(FSurface& Surface, int32 FirstIndex)
{
	// Baksiden av et materiale med to sider snur normalen, saa vindingen maa stemme med normalene.
	for (int32 Index = FirstIndex; Index + 2 < Surface.Triangles.Num(); Index += 3)
	{
		int32& A = Surface.Triangles[Index];
		int32& B = Surface.Triangles[Index + 1];
		int32& C = Surface.Triangles[Index + 2];
		const FVector Face = FVector::CrossProduct(Surface.Vertices[B] - Surface.Vertices[C], Surface.Vertices[A] - Surface.Vertices[C]);
		if (FVector::DotProduct(Face, Surface.Normals[A] + Surface.Normals[B] + Surface.Normals[C]) < 0.0) { Swap(B, C); }
	}
}

void UIldriFigure::AddStrand(FSurface& Surface, TConstArrayView<FVector> Centers, TConstArrayView<FVector2D> HalfSizes, const FVector& Side, const FLinearColor& Root, const FLinearColor& Tip, float Glow)
{
	const int32 Count = Centers.Num();
	const int32 FirstVertex = Surface.Vertices.Num();
	const int32 FirstIndex = Surface.Triangles.Num();
	for (int32 Row = 0; Row < Count; ++Row)
	{
		const FVector Along = (Centers[FMath::Min(Row + 1, Count - 1)] - Centers[FMath::Max(Row - 1, 0)]).GetSafeNormal();
		const FVector Out = FVector::CrossProduct(Side, Along).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FVector Wide = FVector::CrossProduct(Along, Out);
		const float T = static_cast<float>(Row) / (Count - 1);
		// Tydelig skille mellom rot og tupp, som paa karakterarket.
		const FColor Color = Pack(FMath::Lerp(Root, Tip, FMath::SmoothStep(0.55f, 0.85f, T)), Glow);
		const FVector2D Half(FMath::Max(HalfSizes[Row].X, 0.05), FMath::Max(HalfSizes[Row].Y, 0.05));
		for (int32 Corner = 0; Corner < RingSides; ++Corner)
		{
			double Sine, Cosine;
			FMath::SinCos(&Sine, &Cosine, UE_DOUBLE_TWO_PI * Corner / RingSides);
			Surface.Vertices.Add(Centers[Row] + Wide * (Cosine * Half.X) + Out * (Sine * Half.Y));
			Surface.Normals.Add((Wide * (Cosine / Half.X) + Out * (Sine / Half.Y)).GetSafeNormal());
			Surface.Colors.Add(Color);
		}
	}
	for (int32 Row = 0; Row + 1 < Count; ++Row)
	{
		for (int32 Corner = 0; Corner < RingSides; ++Corner)
		{
			const int32 Next = (Corner + 1) % RingSides;
			const int32 A = FirstVertex + Row * RingSides + Corner;
			const int32 B = FirstVertex + Row * RingSides + Next;
			Surface.Triangles.Append({ A, B, A + RingSides, B, B + RingSides, A + RingSides });
		}
	}
	OrientTriangles(Surface, FirstIndex);
}

void UIldriFigure::BuildHair()
{
	// Bygges i figurens hvilestilling (X = hennes venstre, Y = framover, Z = opp) rundt hodets midte.
	const FVector Center = HeadRest.GetLocation() + FVector(0.0, 1.0, 8.0);
	FSurface Surface;

	// Hette over isse og bakhode, aapen foran ansiktet.
	{
		constexpr int32 Rows = 14;
		constexpr int32 Columns = 32;
		const FVector Radius(10.2, 11.6, 12.0);
		const FVector CapCenter = Center + FVector(0.0, -1.6, 1.4);
		TArray<bool> Open;
		for (int32 Row = 0; Row <= Rows; ++Row)
		{
			for (int32 Column = 0; Column <= Columns; ++Column)
			{
				const double Polar = UE_DOUBLE_PI * 0.80 * Row / Rows;
				const double Around = UE_DOUBLE_TWO_PI * Column / Columns;
				const FVector Unit(FMath::Sin(Polar) * FMath::Sin(Around), FMath::Sin(Polar) * FMath::Cos(Around), FMath::Cos(Polar));
				Surface.Vertices.Add(CapCenter + Unit * Radius);
				Surface.Normals.Add((Unit / Radius).GetSafeNormal());
				Surface.Colors.Add(Pack(HairLight, 0.f));
				Open.Add(Unit.Y > 0.35 && Unit.Z < 0.52);
			}
		}
		const int32 Stride = Columns + 1;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			for (int32 Column = 0; Column < Columns; ++Column)
			{
				const int32 A = Row * Stride + Column;
				if (Open[A] || Open[A + 1] || Open[A + Stride] || Open[A + Stride + 1]) { continue; }
				Surface.Triangles.Append({ A, A + 1, A + Stride, A + 1, A + Stride + 1, A + Stride });
			}
		}
		OrientTriangles(Surface, 0);
	}

	// Lokker: start, bue, tupp rundt hodets midte, og halv bredde og tykkelse.
	// Lokker: start, bue, tupp rundt hodets midte, og halv bredde og tykkelse.
	struct FLock { FVector A, B, C; double Width, Depth; FLinearColor Root, Tip; };
	const FLock Locks[] = {
		// Pannelugg
		{ { 0.5, 4.5, 12.5 }, { 0.5, 13.0, 9.5 }, { -1.2, 11.6, 0.2 }, 2.7, 1.3, HairLight, HairLight },
		{ { 2.5, 4.5, 12.3 }, { 4.8, 12.6, 9.0 }, { 3.0, 11.2, 1.0 }, 2.7, 1.3, HairShade, HairLight },
		{ { -2.0, 4.5, 12.3 }, { -4.6, 12.6, 9.0 }, { -5.0, 10.6, 0.8 }, 2.7, 1.3, HairLight, HairLight },
		{ { 4.0, 4.0, 12.0 }, { 8.6, 10.2, 8.0 }, { 7.2, 9.2, -0.5 }, 2.6, 1.3, HairLight, HairShade },
		{ { -4.0, 4.0, 12.0 }, { -8.6, 10.2, 8.0 }, { -8.4, 8.6, -0.8 }, 2.6, 1.3, HairShade, HairLight },
		// Lange sidelokker
		{ { 7.0, 4.0, 8.5 }, { 12.0, 7.5, -3.0 }, { 8.8, 9.0, -20.0 }, 2.3, 1.4, HairLight, HairShade },
		{ { -7.0, 4.0, 8.5 }, { -12.0, 7.5, -3.0 }, { -8.8, 9.0, -20.0 }, 2.3, 1.4, HairLight, HairShade },
		// Ytterst paa hetten, saa kanten mot nakken blir myk naar resten er samlet i halen
		{ { 6.5, -6.0, 2.0 }, { 9.4, -9.0, -5.0 }, { 6.0, -8.0, -11.0 }, 3.0, 1.5, HairLight, HairShade },
		{ { -6.5, -6.0, 2.0 }, { -9.4, -9.0, -5.0 }, { -6.0, -8.0, -11.0 }, 3.0, 1.5, HairLight, HairShade },
		// Svart haarpynt som to vinger rundt festet til halen
		{ { 1.5, -8.0, 14.5 }, { 7.5, -9.0, 19.0 }, { 13.5, -7.0, 19.5 }, 2.6, 1.0, Black, Blue },
		{ { -1.5, -8.0, 14.5 }, { -7.5, -9.0, 19.0 }, { -13.5, -7.0, 19.5 }, 2.6, 1.0, Black, Blue },
	};
	for (const FLock& Lock : Locks)
	{
		constexpr int32 Rows = 10;
		TArray<FVector, TInlineAllocator<Rows>> Centers;
		TArray<FVector2D, TInlineAllocator<Rows>> Sizes;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			const double T = static_cast<double>(Row) / (Rows - 1);
			// Kurven gaar gjennom B paa midten.
			const FVector Control = Lock.B * 2.0 - (Lock.A + Lock.C) * 0.5;
			Centers.Add(Center + Lock.A * FMath::Square(1.0 - T) + Control * (2.0 * T * (1.0 - T)) + Lock.C * (T * T));
			const double Taper = T < 0.45 ? FMath::Lerp(0.55, 1.0, T / 0.45) : FMath::Sqrt(FMath::Max(0.0, 1.0 - FMath::Square((T - 0.45) / 0.55)));
			Sizes.Add(FVector2D(Lock.Width * Taper, Lock.Depth * Taper));
		}
		const FVector Middle(Lock.B.X, Lock.B.Y, 0.0);
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Middle).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		AddStrand(Surface, Centers, Sizes, Side, Lock.Root, Lock.Tip, 0.f);
	}
	// Svart holk med gullring der halen starter.
	const FVector Knot = Center + FVector(0.0, -8.5, 11.5);
	const FVector Up = FVector(0.0, -0.75, 0.66);
	AddStrand(Surface, { Knot, Knot, Knot + Up * 6.0, Knot + Up * 6.0 }, { FVector2D(0.1, 0.1), FVector2D(5.2, 5.2), FVector2D(4.6, 4.6), FVector2D(0.1, 0.1) }, FVector::ForwardVector, Black, Black, 0.f);
	AddStrand(Surface, { Knot + Up * 4.6, Knot + Up * 4.6, Knot + Up * 6.4, Knot + Up * 6.4 }, { FVector2D(0.1, 0.1), FVector2D(5.4, 5.4), FVector2D(5.4, 5.4), FVector2D(0.1, 0.1) }, FVector::ForwardVector, Gold, Gold, 0.f);
	AddToBone(Surface, TEXT("head"));
}

void UIldriFigure::BuildSleeves()
{
	// Loese, vide ermer som starter under bare skuldre: hvite med svart og blaa kant.
	for (const TCHAR* Side : { TEXT("l"), TEXT("r") })
	{
		const FName Bone(*FString::Printf(TEXT("lowerarm_%s"), Side));
		const FVector Elbow = GetRest(Bone).GetLocation();
		const FVector Wrist = GetRest(FName(*FString::Printf(TEXT("hand_%s"), Side))).GetLocation();
		FSurface Surface;
		auto Cone = [&](double From, double To, double RadiusFrom, double RadiusTo, const FLinearColor& Color)
		{
			const FVector A = FMath::Lerp(Elbow, Wrist, From);
			const FVector B = FMath::Lerp(Elbow, Wrist, To);
			AddStrand(Surface, { A, A, B, B }, { FVector2D(0.1, 0.1), FVector2D(RadiusFrom, RadiusFrom), FVector2D(RadiusTo, RadiusTo), FVector2D(0.1, 0.1) }, FVector::RightVector, Color, Color, 0.f);
		};
		Cone(-0.12, 0.74, 5.2, 9.2, White);
		Cone(0.74, 0.86, 9.3, 9.9, Black);
		Cone(0.86, 0.96, 9.9, 10.4, Blue);
		AddToBone(Surface, Bone);
	}
}

void UIldriFigure::SetUpHand(const FHordeHandMount& Mount)
{
	const FReferenceSkeleton& Skeleton = Body->GetSkeletalMeshAsset()->GetRefSkeleton();
	MountBone = bMannequin ? FName(TEXT("hand_r")) : Mount.Bone;
	const int32 Bone = Skeleton.FindBoneIndex(MountBone);
	const bool bAligned = Mount.bAligned && !bMannequin;
	const int32 Hand = bAligned && Bone != INDEX_NONE ? Skeleton.GetParentIndex(Bone) : Bone;
	const int32 Lower = Hand != INDEX_NONE ? Skeleton.GetParentIndex(Hand) : INDEX_NONE;
	const int32 Upper = Lower != INDEX_NONE ? Skeleton.GetParentIndex(Lower) : INDEX_NONE;
	if (Upper == INDEX_NONE)
	{
		UE_LOG(LogIldri, Warning, TEXT("Modellen har ikke haandfestet '%s'"), *MountBone.ToString());
		MountBone = NAME_None;
		return;
	}
	Palm = FTransform::Identity;
	if (!bAligned)
	{
		const FTransform Wrist = GetRest(MountBone);
		const FQuat Axes = Vaapengrep::HandAxes(Wrist.GetLocation(), GetRest(Skeleton.GetBoneName(Lower)).GetLocation());
		Palm.SetRotation((Wrist.GetRotation().Inverse() * Axes).GetNormalized());
		Palm.SetLocation(Palm.GetRotation().RotateVector(Mount.Offset));
	}
	const FQuat BoneInHand = Hand == Bone ? FQuat::Identity : Skeleton.GetRefBonePose()[Bone].GetRotation();
	Anim->HoldHand = Skeleton.GetBoneName(Hand);
	Anim->HoldLowerArm = Skeleton.GetBoneName(Lower);
	Anim->HoldUpperArm = Skeleton.GetBoneName(Upper);
	Anim->HandToWeapon = BoneInHand * Palm.GetRotation();
	Anim->bPoseHold = Mount.bPoseArm;
}

void UIldriFigure::SetWeapon(const FHordeWeapon* Choice)
{
	if (Weapon) { Weapon->DestroyComponent(); }
	Weapon = nullptr;
	if (!Body || !Anim) { return; }
	Anim->bHolding = false;
	// -HordeVaapen=last-harvest proever et vaapen paa figuren, -HordeUtenVaapen viser bare figuren.
	FString Forced;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeVaapen="), Forced)) { Choice = UHordeRoster::Get().FindWeapon(FName(*Forced)); }
	else if (!UHordeRoster::Get().bShowWeapons) { return; }
	if (!Choice || MountBone.IsNone() || !UHordeRoster::HasWeaponModel(*Choice) || FParse::Param(FCommandLine::Get(), TEXT("HordeUtenVaapen"))) { return; }
	UStaticMesh* Mesh = LoadAsset<UStaticMesh>(Choice->Model);
	if (!Mesh) { return; }
	Weapon = NewObject<UStaticMeshComponent>(this);
	Weapon->SetupAttachment(Body, MountBone);
	Weapon->SetStaticMesh(Mesh);
	Weapon->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Weapon->SetGenerateOverlapEvents(false);
	Weapon->SetCanEverAffectNavigation(false);
	// Et vaapen som byttes inn senere, skal ha samme strek og lys som kroppen.
	Weapon->SetRenderCustomDepth(Body->bRenderCustomDepth);
	Weapon->SetCustomDepthStencilValue(Body->CustomDepthStencilValue);
	Weapon->SetLightingChannels(Body->LightingChannels.bChannel0, Body->LightingChannels.bChannel1, Body->LightingChannels.bChannel2);
	const FBoxSphereBounds MeshBounds = Mesh->GetBounds();
	const double Longest = FMath::Max(MeshBounds.BoxExtent.GetMax() * 2.0, 0.01);
	// Lengden gjelder i spillet, uansett hvor mye kroppen er skalert.
	const double Scale = (Choice->Length > 0.f ? Choice->Length / Longest : 1.0) / Body->GetRelativeScale3D().X;
	const FVector Grip = Choice->bGripAtOrigin ? FVector::ZeroVector : MeshBounds.Origin + Choice->Grip * MeshBounds.BoxExtent * 2.0;
	const FQuat Rotation = Palm.GetRotation() * FQuat(Choice->Rotation);
	Weapon->SetRelativeScale3D(FVector(Scale));
	Weapon->SetRelativeRotation(Rotation);
	Weapon->SetRelativeLocation(Palm.GetLocation() - Rotation.RotateVector(Grip * Scale));
	Weapon->RegisterComponent();
	Anim->bHolding = true;
	Anim->Hold = Choice->Hold;
}

void UIldriFigure::BuildFlame()
{
	auto Teardrop = [](FSurface& Surface, const FVector& Offset, double Radius, double Height, const FLinearColor& Color, float Glow)
	{
		constexpr int32 Rows = 12;
		TArray<FVector, TInlineAllocator<Rows>> Centers;
		TArray<FVector2D, TInlineAllocator<Rows>> Sizes;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			const double T = static_cast<double>(Row) / (Rows - 1);
			Centers.Add(Offset + FVector(0.0, FMath::Sin(T * 4.0) * Radius * 0.18, T * Height));
			const double Half = Radius * 1.55 * FMath::Pow(T, 0.55) * FMath::Pow(1.0 - T, 0.95) * 1.25;
			Sizes.Add(FVector2D(Half, Half));
		}
		AddStrand(Surface, Centers, Sizes, FVector::RightVector, Color, Color, Glow);
	};
	Flame = AddMesh(this, true);
	FSurface Surface;
	// De indre lagene staar naermere kameraet, saa alle tre synes.
	const FVector ToCamera(-0.55, 0.0, 0.84);
	Teardrop(Surface, FVector::ZeroVector, 9.0, 34.0, FLinearColor(Hordespill::Orange), 2.f);
	Teardrop(Surface, ToCamera * 6.5, 5.6, 22.0, FLinearColor(Hordespill::Yellow), 2.6f);
	Teardrop(Surface, ToCamera * 11.0, 3.0, 12.0, FLinearColor(Hordespill::Cream), 3.2f);
	Flame->CreateMeshSection(0, Surface.Vertices, Surface.Triangles, Surface.Normals, {}, Surface.Colors, {}, false);
	Flame->SetMaterial(0, Paints[0]);
	Flame->SetCastShadow(false);
	// Vises foerst naar figuren oppdateres. En figur som ikke er i bruk, skal ikke ha en flamme i midten av scenen.
	Flame->SetVisibility(false);
}

// --- Oppdatering ---

FVector UIldriFigure::GetMuzzle() const
{
	return Body ? Body->GetSocketLocation(HandBone) + FVector(0.0, 0.0, 14.0) : GetComponentLocation() + FVector(0.0, 0.0, 120.0);
}

double UIldriFigure::GetHandHeight() const
{
	return Body ? Body->GetSocketLocation(HandBone).Z : GetComponentLocation().Z + 120.0;
}

void UIldriFigure::SnapFigure()
{
	bSnap = true;
}

void UIldriFigure::UpdateFigure(const FIldriFigureState& State, float DeltaSeconds)
{
	if (!Body || !Anim) { return; }
	Yaw = State.FacingYaw;
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	// Modellen ser langs +Y. Uten fallanimasjon velter hun som en stokk.
	const float Topple = State.bAlive || Anim->Fall ? 0.f : FMath::Square(FMath::Min(1.f, State.TimeSinceDeath / 0.45f)) * 88.f;
	Body->SetRelativeRotation(FQuat(FRotator(0.f, Yaw - 90.f, 0.f)) * FQuat(FRotator(0.f, 0.f, Topple)) * FQuat(Turn));

	const float Blend = 1.f - FMath::Exp(-14.f * DeltaSeconds);
	Anim->RunWeight = FMath::Lerp(Anim->RunWeight, State.Speed01, Blend);
	Anim->CastPose = State.CastPose;
	UpdateThrow(State, DeltaSeconds);
	Anim->DeathTime = State.bAlive ? -1.f : State.TimeSinceDeath * FallRate;
	if (Anim->Idle)
	{
		Resting.Step(DeltaSeconds, State.bLively, Anim->Idle->GetPlayLength(), ActLengths, UFigurPositur::GetClip(this, CharacterId));
		auto GetSequence = [this](int32 Clip) { return Anim->Acts.IsValidIndex(Clip) ? Anim->Acts[Clip] : Anim->Idle; };
		Anim->Standing = GetSequence(Resting.GetClip());
		Anim->IdleTime = Resting.GetTime();
		Anim->Leaving = GetSequence(Resting.GetOldClip());
		Anim->LeavingTime = Resting.GetOldTime();
		Anim->LeavingWeight = Resting.GetOldWeight();
	}
	RevealTime = State.bReveal ? RevealTime + DeltaSeconds : 0.0;
	if (State.bReveal && Anim->Reveal)
	{
		// Klippet gaar rundt av seg selv, saa det stoppes rett foer slutten.
		Anim->Standing = Anim->Reveal;
		Anim->IdleTime = FMath::Clamp(RevealTime, 0.0, FMath::Max(0.0, Anim->Reveal->GetPlayLength() - 0.01));
		Anim->LeavingWeight = 0.f;
	}
	if (Anim->Run) { Anim->RunTime = FMath::Fmod(Anim->RunTime + DeltaSeconds * RunRate, static_cast<double>(Anim->Run->GetPlayLength())); }

	if (!FMath::IsNearlyEqual(State.Flash, Flash, 0.005f))
	{
		Flash = State.Flash;
		for (UMaterialInstanceDynamic* Paint : Paints) { Paint->SetScalarParameterValue(TEXT("Blink"), Flash); }
		// Et materiale uten Blink blinker av og paa i stedet.
		if (!bMannequin && !bCanBlink) { Body->SetVisibility(Flash < 0.5f); }
	}

	if (Flame)
	{
	// Flammen staar rett opp over haandflaten og slukner naar hun doer.
	const float Flicker = 1.f + 0.10f * FMath::Sin(Clock * 23.f) + 0.07f * FMath::Sin(Clock * 37.f + 1.f);
	const float Size = State.FlameLit * (State.bAlive ? 1.f + 0.4f * State.CastPose : FMath::Max(0.f, 1.f - State.TimeSinceDeath * 3.f));
	Flame->SetVisibility(Size > 0.02f);
	Flame->SetWorldLocationAndRotation(Body->GetSocketLocation(HandBone) + FVector(0.0, 0.0, FlameLift), FRotator(FMath::Clamp(State.Velocity.X * 0.03, -20.0, 20.0), 0.0, FMath::Clamp(-State.Velocity.Y * 0.03, -20.0, 20.0)));
	Flame->SetWorldScale3D(FVector(Size, Size, Size * Flicker));
	}

	if (bMannequin)
	{
		StepCloth(DeltaSeconds, State.Velocity, State.bAlive);
		DrawCloth();
	}
}

void UIldriFigure::SetUpThrow(const FHordeCharacter& Character)
{
	ThrowRelease = Character.CastRelease;
	const FReferenceSkeleton& Skeleton = Body->GetSkeletalMeshAsset()->GetRefSkeleton();
	const int32 First = Skeleton.FindBoneIndex(Character.CastFrom);
	if (First == INDEX_NONE) { return; }
	for (int32 Bone = First; Bone < Skeleton.GetNum(); ++Bone)
	{
		const FName Name = Skeleton.GetBoneName(Bone);
		const bool bLoose = Character.CastLoose.ContainsByPredicate([&Name](const FString& Word) { return Name.ToString().StartsWith(Word); });
		if (!bLoose && (Bone == First || Skeleton.BoneIsChildOf(Bone, First))) { Anim->CastBones.Add(Name); }
	}
	const int32 Root = Character.SweepFrom.IsNone() ? INDEX_NONE : Skeleton.FindBoneIndex(Character.SweepFrom);
	for (int32 Bone = Root; Root != INDEX_NONE && Bone < Skeleton.GetNum(); ++Bone)
	{
		const FName Name = Skeleton.GetBoneName(Bone);
		const bool bLoose = Character.CastLoose.ContainsByPredicate([&Name](const FString& Word) { return Name.ToString().StartsWith(Word); });
		if (!bLoose && !Anim->CastBones.Contains(Name) && (Bone == Root || Skeleton.BoneIsChildOf(Bone, Root))) { Anim->LegBones.Add(Name); }
	}
}

void UIldriFigure::UpdateThrow(const FIldriFigureState& State, float DeltaSeconds)
{
	Anim->LegWeight = 0.f;
	// Uten egne sveip, eller foer klippet er importert, brukes kastet.
	if (Anim->Sweeps.IsValidIndex(State.Sweep) && Anim->Sweeps[State.Sweep]) { UpdateSweep(State, DeltaSeconds); return; }
	if (!Anim->Cast) { return; }
	Anim->CastOld = Anim->CastNew = Anim->Cast;
	Anim->CastTwist = 0.f;
	// Skuddet bestemmer. Animasjonen er paa slippet naar kula gaar, og kortes ned naar hun skyter tettere enn den varer.
	const float Length = Anim->Cast->GetPlayLength();
	const bool bNext = State.TimeToCast < ThrowRelease;
	const float Gap = State.TimeSinceCast + State.TimeToCast;
	const float Rate = FMath::Clamp(Length / FMath::Max(Gap, 0.05f), 1.f, 2.f);
	Anim->CastAfter = FMath::Min(ThrowRelease + State.TimeSinceCast * Rate, Length);
	Anim->CastBefore = bNext ? FMath::Max(0.f, ThrowRelease - State.TimeToCast * Rate) : 0.f;
	const bool bThrowing = Anim->CastAfter < Length;
	Anim->CastMix = !bThrowing ? 1.f : bNext ? FMath::SmoothStep(0.3f, 0.7f, State.TimeSinceCast / FMath::Max(Gap, 0.05f)) : 0.f;
	const float Goal = State.bAlive && (bNext || bThrowing) ? 1.f : 0.f;
	Anim->CastWeight = FMath::Lerp(Goal, Anim->CastWeight, FMath::Exp((Goal > 0.f ? -30.f : -10.f) * DeltaSeconds));
}

void UIldriFigure::UpdateSweep(const FIldriFigureState& State, float DeltaSeconds)
{
	UAnimSequence* Clip = Anim->Sweeps.IsValidIndex(State.Sweep) ? Anim->Sweeps[State.Sweep].Get() : nullptr;
	if (!Clip) { Anim->CastWeight = 0.f; return; }
	if (SweepCount != State.SweepCount)
	{
		// Neste sveip tar over fra der armen er i det forrige.
		SweepCount = State.SweepCount;
		Anim->CastOld = Anim->CastNew && Anim->CastWeight > 0.01f ? Anim->CastNew.Get() : Clip;
		Anim->CastAfter = Anim->CastOld == Clip ? 0.f : Anim->CastBefore;
		Anim->CastNew = Clip;
	}
	const float Length = Clip->GetPlayLength();
	Anim->CastBefore = FMath::Min(State.SweepTime, Length);
	Anim->CastMix = FMath::SmoothStep(0.f, 0.07f, State.SweepTime);
	Anim->CastTwist = FMath::Lerp(State.SweepTwist, Anim->CastTwist, FMath::Exp(-30.f * DeltaSeconds));
	// Holdes til neste sveip kan ta over, og slippes rolig hvis det ikke kommer noe.
	const float Goal = State.bAlive && State.SweepTime < Length ? 1.f : 0.f;
	Anim->CastWeight = FMath::Lerp(Goal, Anim->CastWeight, FMath::Exp((Goal > 0.f ? -35.f : -14.f) * DeltaSeconds));
	// Loeper hun, tar sparket bare beina rundt treffet. Staar hun, er de med hele veien.
	const float Kick = FMath::SmoothStep(0.08f, 0.24f, State.SweepTime) * (1.f - FMath::SmoothStep(0.44f, 0.62f, State.SweepTime));
	Anim->LegWeight = Anim->CastWeight * FMath::Lerp(1.f, Kick, Anim->RunWeight);
}

FVector UIldriFigure::RibbonAnchor(int32 Side) const
{
	const FTransform Hips = Body->GetSocketTransform(TEXT("pelvis"));
	const FVector Rest = GetRest(TEXT("pelvis")).GetLocation() + FVector(Side == 0 ? 9.0 : -9.0, -15.0, 2.0);
	return Hips.TransformPosition(GetRest(TEXT("pelvis")).InverseTransformPosition(Rest));
}

FVector UIldriFigure::TailAnchor() const
{
	const FTransform Head = Body->GetSocketTransform(TEXT("head"));
	const FVector Rest = HeadRest.GetLocation() + FVector(0.0, -11.5, 23.0);
	return Head.TransformPosition(HeadRest.InverseTransformPosition(Rest));
}

void UIldriFigure::StepCloth(float DeltaSeconds, const FVector& Velocity, bool bAlive)
{
	struct FChain { TArray<FPoint>* Points; FVector Target; FVector Start; double Segment, Wind, Behind, Phase; };
	FChain Chains[] = {
		{ &Tail, TailAnchor(), FVector::ZeroVector, TailSegment, 200.0, 17.0, 2.0 },
		{ &Ribbons[0], RibbonAnchor(0), FVector::ZeroVector, RibbonSegment, 240.0, 16.0, 0.0 },
		{ &Ribbons[1], RibbonAnchor(1), FVector::ZeroVector, RibbonSegment, 240.0, 16.0, 1.3 },
	};
	const FVector Origin = GetComponentLocation();
	const FVector Forward = FRotator(0.f, Yaw, 0.f).Vector();
	const FVector Left(Forward.Y, -Forward.X, 0.0);
	if (bSnap)
	{
		bSnap = false;
		StepRest = 0.f;
		for (const FChain& Chain : Chains)
		{
			for (int32 Index = 0; Index < Chain.Points->Num(); ++Index)
			{
				FPoint& Point = (*Chain.Points)[Index];
				Point.Now = Point.Before = Chain.Target + (-Forward * 0.3 - FVector::UpVector).GetSafeNormal() * (Index * Chain.Segment);
			}
		}
		return;
	}

	StepRest += FMath::Min(DeltaSeconds, 0.1f);
	const int32 Steps = FMath::FloorToInt(StepRest / StepTime);
	StepRest -= Steps * StepTime;
	if (Steps == 0) { return; }
	// Festepunktene glir jevnt gjennom delstegene, ellers napper stoffet ved lav bildefrekvens.
	for (FChain& Chain : Chains) { Chain.Start = (*Chain.Points)[0].Now; }
	const FVector HeadCenter = Body->GetSocketTransform(TEXT("head")).TransformPosition(HeadRest.InverseTransformPosition(HeadRest.GetLocation() + FVector(0.0, 0.0, 9.0)));
	const double Keep = FMath::Exp(-AirDrag * StepTime);

	for (int32 Step = 1; Step <= Steps; ++Step)
	{
		const double Part = static_cast<double>(Step) / Steps;
		for (FChain& Chain : Chains)
		{
			TArray<FPoint>& Points = *Chain.Points;
			Points[0].Now = Points[0].Before = FMath::Lerp(Chain.Start, Chain.Target, Part);
			for (int32 Index = 1; Index < Points.Num(); ++Index)
			{
				FPoint& Point = Points[Index];
				const FVector Old = Point.Now;
				const double Phase = Chain.Phase + Index * 0.8;
				const double Wave = FMath::Sin(Clock * 6.0 + Phase) + 0.6 * FMath::Sin(Clock * 9.7 + Phase * 1.7);
				const FVector Push = (Left * 0.6 - Forward) * (Wave * Chain.Wind * (0.35 + Velocity.Size2D() / 500.0)) - FVector::UpVector * Gravity;
				Point.Now += (Point.Now - Point.Before) * Keep + Push * (StepTime * StepTime);
				Point.Before = Old;
			}
			for (int32 Pass = 0; Pass < 4; ++Pass)
			{
				for (int32 Index = 1; Index < Points.Num(); ++Index)
				{
					FPoint& A = Points[Index - 1];
					FPoint& B = Points[Index];
					const FVector Delta = B.Now - A.Now;
					const double Distance = Delta.Size();
					if (Distance < UE_KINDA_SMALL_NUMBER) { continue; }
					const FVector Fix = Delta * ((Distance - Chain.Segment) / Distance);
					if (Index == 1) { B.Now -= Fix; }
					else { A.Now += Fix * 0.5; B.Now -= Fix * 0.5; }
				}
			}
			for (int32 Index = 1; Index < Points.Num(); ++Index)
			{
				FVector& Now = Points[Index].Now;
				const FVector FromHead = Now - HeadCenter;
				const double Distance = FromHead.Size();
				if (Distance < 17.0 && Distance > UE_KINDA_SMALL_NUMBER) { Now = HeadCenter + FromHead * (17.0 / Distance); }
				// Haar og baand holder seg bak ryggen og over gulvet.
				const double Along = FVector::DotProduct(Now - Origin, Forward);
				if (bAlive && Along > -Chain.Behind) { Now -= Forward * (Along + Chain.Behind); }
				Now.Z = FMath::Max(Now.Z, Origin.Z + 3.0);
			}
		}
	}
}

void UIldriFigure::DrawCloth()
{
	const FVector Origin = GetComponentLocation();
	Cloth->SetWorldLocation(Origin);
	auto Curve = [](const FVector& A, const FVector& B, const FVector& C, const FVector& D, double T)
	{
		return B + (C - A) * (0.5 * T) + (A * 2.0 - B * 5.0 + C * 4.0 - D) * (0.5 * T * T) + (B * 3.0 - A - C * 3.0 + D) * (0.5 * T * T * T);
	};
	const FVector Side = FRotator(0.f, Yaw + 90.f, 0.f).Vector();
	auto Draw = [&](int32 Section, const TArray<FPoint>& Points, TFunctionRef<FVector2D(double)> Size, const FLinearColor& Root, const FLinearColor& Tip)
	{
		const int32 Rows = (Points.Num() - 1) * 3 + 1;
		TArray<FVector, TInlineAllocator<32>> Centers;
		TArray<FVector2D, TInlineAllocator<32>> Sizes;
		auto Node = [&Points](int32 Index) { return Points[FMath::Clamp(Index, 0, Points.Num() - 1)].Now; };
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			const int32 I = FMath::Min(Row / 3, Points.Num() - 2);
			Centers.Add(Curve(Node(I - 1), Node(I), Node(I + 1), Node(I + 2), Row / 3.0 - I) - Origin);
			Sizes.Add(Size(static_cast<double>(Row) / (Rows - 1)));
		}
		FSurface Surface;
		AddStrand(Surface, Centers, Sizes, Side, Root, Tip, 0.f);
		if (bClothDrawn) { Cloth->UpdateMeshSection(Section, Surface.Vertices, Surface.Normals, {}, Surface.Colors, {}); return; }
		Cloth->CreateMeshSection(Section, Surface.Vertices, Surface.Triangles, Surface.Normals, {}, Surface.Colors, {}, false);
		Cloth->SetMaterial(Section, Paints[0]);
	};
	// Halen er smal ved holken og spiss nederst.
	Draw(0, Tail, [](double T)
	{
		const double Half = 8.5 * FMath::Pow(FMath::Max(0.0, FMath::Sin(UE_DOUBLE_PI * FMath::Pow(T, 0.55))), 0.75);
		return FVector2D(Half, Half * 0.7);
	}, HairLight, HairShade);
	auto RibbonSize = [](double T) { return FVector2D(T > 0.9 ? 4.4 * (1.0 - T) * 10.0 : FMath::Lerp(2.6, 4.4, T), 0.5); };
	Draw(1, Ribbons[0], RibbonSize, Black, Blue);
	Draw(2, Ribbons[1], RibbonSize, Black, Blue);
	bClothDrawn = true;
}

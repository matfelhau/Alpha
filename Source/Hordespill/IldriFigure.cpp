#include "IldriFigure.h"

#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/SkeletalMesh.h"
#include "HordespillTypes.h"
#include "IldriAnim.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "ReferenceSkeleton.h"

DEFINE_LOG_CATEGORY_STATIC(LogIldri, Log, All);

namespace
{
	const TCHAR* const MeshPath = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple");
	const TCHAR* const IdlePath = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle");
	const TCHAR* const RunPath = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd");
	const TCHAR* const FallPath = TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01");
	const TCHAR* const BodyMaterialPath = TEXT("/Game/Materialer/M_ToonFigur");
	const TCHAR* const VertexMaterialPath = TEXT("/Game/Materialer/M_ToonVertex");

	constexpr float RunRate = 1.25f;
	constexpr float FallRate = 1.7f;

	constexpr int32 CapeColumns = 7;
	constexpr int32 CapeRows = 10;
	constexpr double CapeRowLength = 9.5;
	constexpr int32 TailPoints = 8;
	constexpr double TailSegment = 11.0;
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
	T* LoadAsset(const TCHAR* Path)
	{
		return FPackageName::DoesPackageExist(Path) ? LoadObject<T>(nullptr, Path) : nullptr;
	}

	double CapeHalfWidth(int32 Row)
	{
		return FMath::Lerp(14.0, 24.0, static_cast<double>(Row) / (CapeRows - 1));
	}
}

bool UIldriFigure::Build()
{
	USkeletalMesh* Mesh = LoadAsset<USkeletalMesh>(MeshPath);
	UMaterialInterface* BodyMaterial = LoadAsset<UMaterialInterface>(BodyMaterialPath);
	UMaterialInterface* VertexMaterial = LoadAsset<UMaterialInterface>(VertexMaterialPath);
	UAnimSequence* Idle = LoadAsset<UAnimSequence>(IdlePath);
	UAnimSequence* Run = LoadAsset<UAnimSequence>(RunPath);
	if (!Mesh || !BodyMaterial || !VertexMaterial || !Idle || !Run)
	{
		UE_LOG(LogIldri, Warning, TEXT("Mannequinen mangler, bruker enkel figur. Kjoer Verktoy/hent_figur.ps1 og Verktoy/lag_innhold.py"));
		return false;
	}

	Paints.Add(UMaterialInstanceDynamic::Create(BodyMaterial, this));
	Paints.Add(UMaterialInstanceDynamic::Create(VertexMaterial, this));

	Body = NewObject<USkeletalMeshComponent>(this);
	Body->SetupAttachment(this);
	Body->SetSkeletalMesh(Mesh);
	Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Body->SetGenerateOverlapEvents(false);
	Body->SetDisablePostProcessBlueprint(true);
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Body->SetAnimInstanceClass(UIldriAnim::StaticClass());
	for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot) { Body->SetMaterial(Slot, Paints[0]); }
	Body->RegisterComponent();
	Anim = Cast<UIldriAnim>(Body->GetAnimInstance());
	if (!Anim) { return false; }
	Anim->Idle = Idle;
	Anim->Run = Run;
	Anim->Fall = LoadAsset<UAnimSequence>(FallPath);

	// Hvilestillingen brukes til aa plassere haaret og male drakten.
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	auto RestOf = [&Skeleton](const TCHAR* Name)
	{
		FTransform Result = FTransform::Identity;
		for (int32 Index = Skeleton.FindBoneIndex(FName(Name)); Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
		{
			Result = Result * Skeleton.GetRefBonePose()[Index];
		}
		return Result;
	};
	HeadRest = RestOf(TEXT("head"));
	for (const TCHAR* Name : { TEXT("head"), TEXT("neck_01"), TEXT("spine_05"), TEXT("pelvis"), TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"), TEXT("calf_l"), TEXT("foot_l") })
	{
		UE_LOG(LogIldri, Display, TEXT("Hvile %s: %s"), Name, *RestOf(Name).GetLocation().ToCompactString());
	}
	UE_LOG(LogIldri, Display, TEXT("Hvile ramme: %s"), *Mesh->GetBounds().ToString());

	BuildHair();
	BuildFlame();
	Cloth = AddMesh(this, true);
	Cape.SetNum(CapeColumns * CapeRows);
	Tail.SetNum(TailPoints);
	bSnap = true;
	return true;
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
	const FLinearColor Red(Hordespill::Red);
	const FLinearColor DarkRed = Red * 0.62f;
	const FLinearColor Orange(Hordespill::Orange);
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
				Surface.Colors.Add(Pack(Red, 0.f));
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
	struct FLock { FVector A, B, C; double Width, Depth; FLinearColor Root, Tip; };
	const FLock Locks[] = {
		// Pannelugg
		{ { 0.5, 4.5, 12.5 }, { 0.5, 13.0, 9.5 }, { -1.2, 11.6, 0.2 }, 2.7, 1.3, Red, Red },
		{ { 2.5, 4.5, 12.3 }, { 4.8, 12.6, 9.0 }, { 3.0, 11.2, 1.0 }, 2.7, 1.3, DarkRed, Red },
		{ { -2.0, 4.5, 12.3 }, { -4.6, 12.6, 9.0 }, { -5.0, 10.6, 0.8 }, 2.7, 1.3, Red, Red },
		{ { 4.0, 4.0, 12.0 }, { 8.6, 10.2, 8.0 }, { 7.2, 9.2, -0.5 }, 2.6, 1.3, Red, Orange },
		{ { -4.0, 4.0, 12.0 }, { -8.6, 10.2, 8.0 }, { -8.4, 8.6, -0.8 }, 2.6, 1.3, DarkRed, Orange },
		// Lange sidelokker med oransje tupper
		{ { 7.0, 4.0, 8.5 }, { 12.2, 7.5, -2.0 }, { 8.8, 9.0, -17.0 }, 2.5, 1.5, Red, Orange },
		{ { -7.0, 4.0, 8.5 }, { -12.2, 7.5, -2.0 }, { -8.8, 9.0, -17.0 }, 2.5, 1.5, Red, Orange },
		{ { 8.0, 0.5, 7.0 }, { 13.0, 2.0, -4.0 }, { 11.5, 3.5, -14.0 }, 2.7, 1.6, DarkRed, Red },
		{ { -8.0, 0.5, 7.0 }, { -13.0, 2.0, -4.0 }, { -11.5, 3.5, -14.0 }, 2.7, 1.6, DarkRed, Red },
		// Nakke
		{ { 6.0, -7.0, 2.0 }, { 10.0, -12.0, -8.0 }, { 9.0, -9.0, -16.5 }, 3.4, 1.8, Red, DarkRed },
		{ { 2.2, -8.5, 2.0 }, { 3.5, -14.5, -8.0 }, { 4.2, -11.5, -18.0 }, 3.4, 1.8, Red, DarkRed },
		{ { -2.2, -8.5, 2.0 }, { -3.5, -14.5, -8.0 }, { -4.2, -11.5, -18.0 }, 3.4, 1.8, Red, DarkRed },
		{ { -6.0, -7.0, 2.0 }, { -10.0, -12.0, -8.0 }, { -9.0, -9.0, -16.5 }, 3.4, 1.8, Red, DarkRed },
		// Den ene viltre lokken paa toppen
		{ { 0.0, 1.0, 12.5 }, { 1.0, 1.0, 20.0 }, { 5.0, 7.5, 18.5 }, 0.7, 0.5, Red, Red },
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

	Hair = AddMesh(Body, false);
	Hair->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, TEXT("head"));
	Hair->SetRelativeTransform(HeadRest.Inverse());
	Hair->CreateMeshSection(0, Surface.Vertices, Surface.Triangles, Surface.Normals, {}, Surface.Colors, {}, false);
	Hair->SetMaterial(0, Paints[1]);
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
	Flame->SetMaterial(0, Paints[1]);
	Flame->SetCastShadow(false);
}

// --- Oppdatering ---

FVector UIldriFigure::GetMuzzle() const
{
	return Body ? Body->GetBoneLocation(TEXT("hand_l")) + FVector(0.0, 0.0, 14.0) : GetComponentLocation() + FVector(0.0, 0.0, 120.0);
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
	// Mannequinen ser langs +Y.
	Body->SetRelativeRotation(FRotator(0.f, Yaw - 90.f, 0.f));

	const float Blend = 1.f - FMath::Exp(-14.f * DeltaSeconds);
	Anim->RunWeight = FMath::Lerp(Anim->RunWeight, State.Speed01, Blend);
	Anim->CastPose = State.CastPose;
	Anim->DeathTime = State.bAlive ? -1.f : State.TimeSinceDeath * FallRate;
	if (Anim->Idle) { Anim->IdleTime = FMath::Fmod(Anim->IdleTime + DeltaSeconds, static_cast<double>(Anim->Idle->GetPlayLength())); }
	if (Anim->Run) { Anim->RunTime = FMath::Fmod(Anim->RunTime + DeltaSeconds * RunRate, static_cast<double>(Anim->Run->GetPlayLength())); }

	if (!FMath::IsNearlyEqual(State.Flash, Flash, 0.005f))
	{
		Flash = State.Flash;
		for (UMaterialInstanceDynamic* Paint : Paints) { Paint->SetScalarParameterValue(TEXT("Blink"), Flash); }
	}

	// Flammen staar rett opp over haandflaten og slukner naar hun doer.
	const float Flicker = 1.f + 0.10f * FMath::Sin(Clock * 23.f) + 0.07f * FMath::Sin(Clock * 37.f + 1.f);
	const float Size = State.bAlive ? 1.f + 0.4f * State.CastPose : FMath::Max(0.f, 1.f - State.TimeSinceDeath * 3.f);
	Flame->SetVisibility(Size > 0.02f);
	Flame->SetWorldLocationAndRotation(Body->GetBoneLocation(TEXT("hand_l")) + FVector(0.0, 0.0, 5.0), FRotator(FMath::Clamp(State.Velocity.X * 0.03, -20.0, 20.0), 0.0, FMath::Clamp(-State.Velocity.Y * 0.03, -20.0, 20.0)));
	Flame->SetWorldScale3D(FVector(Size, Size, Size * Flicker));

	StepCloth(DeltaSeconds, State.Velocity, State.bAlive);
	DrawCloth();
}

FVector UIldriFigure::CapeAnchor(int32 Column) const
{
	const FVector Left = Body->GetBoneLocation(TEXT("upperarm_l"));
	const FVector Right = Body->GetBoneLocation(TEXT("upperarm_r"));
	const FVector Forward = Body->GetComponentQuat().GetAxisY();
	const FVector Across = (Left - Right).GetSafeNormal();
	const FVector Up = FVector::CrossProduct(FVector::CrossProduct(Across, FVector::UpVector), Across).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	const double U = static_cast<double>(Column) / (CapeColumns - 1) * 2.0 - 1.0;
	// Buer rundt nakken og ligger utenpaa ryggen.
	return (Left + Right) * 0.5 + Across * (U * 15.0) - Forward * (11.0 - 4.0 * U * U) + Up * (5.0 - 2.0 * U * U);
}

FVector UIldriFigure::TailAnchor() const
{
	const FTransform Head = Body->GetSocketTransform(TEXT("head"));
	const FVector Rest = HeadRest.GetLocation() + FVector(6.0, -8.0, 17.0);
	return Head.TransformPosition(HeadRest.InverseTransformPosition(Rest));
}

void UIldriFigure::StepCloth(float DeltaSeconds, const FVector& Velocity, bool bAlive)
{
	const FVector Origin = GetComponentLocation();
	const FVector Forward = FRotator(0.f, Yaw, 0.f).Vector();
	const FVector Left(Forward.Y, -Forward.X, 0.0);
	if (bSnap)
	{
		bSnap = false;
		StepRest = 0.f;
		for (int32 Row = 0; Row < CapeRows; ++Row)
		{
			for (int32 Column = 0; Column < CapeColumns; ++Column)
			{
				const double U = static_cast<double>(Column) / (CapeColumns - 1) * 2.0 - 1.0;
				FPoint& Point = Cape[Row * CapeColumns + Column];
				Point.Now = CapeAnchor(Column) - FVector::UpVector * (Row * CapeRowLength) - Forward * (Row * 1.5) + Left * (U * (CapeHalfWidth(Row) - CapeHalfWidth(0)));
				Point.Before = Point.Now;
			}
		}
		for (int32 Index = 0; Index < TailPoints; ++Index)
		{
			Tail[Index].Now = TailAnchor() + (Left * 0.4 - Forward * 0.5 - FVector::UpVector * 0.7).GetSafeNormal() * (Index * TailSegment);
			Tail[Index].Before = Tail[Index].Now;
		}
		return;
	}

	// Festepunktene glir jevnt gjennom delstegene, ellers napper stoffet ved lav bildefrekvens.
	TArray<FVector, TInlineAllocator<CapeColumns>> AnchorFrom, AnchorTo;
	for (int32 Column = 0; Column < CapeColumns; ++Column) { AnchorFrom.Add(Cape[Column].Now); AnchorTo.Add(CapeAnchor(Column)); }
	const FVector TailFrom = Tail[0].Now;
	const FVector TailTo = TailAnchor();
	const FVector HeadCenter = Body->GetSocketTransform(TEXT("head")).TransformPosition(HeadRest.InverseTransformPosition(HeadRest.GetLocation() + FVector(0.0, 0.0, 9.0)));

	StepRest += FMath::Min(DeltaSeconds, 0.1f);
	const int32 Steps = FMath::FloorToInt(StepRest / StepTime);
	StepRest -= Steps * StepTime;
	if (Steps == 0) { return; }

	const double Keep = FMath::Exp(-AirDrag * StepTime);
	auto Move = [&](FPoint& Point, double Phase, double Wind)
	{
		const FVector Old = Point.Now;
		const double Wave = FMath::Sin(Clock * 6.0 + Phase) + 0.6 * FMath::Sin(Clock * 9.7 + Phase * 1.7);
		const FVector Push = (Left * 0.6 - Forward) * (Wave * Wind * (0.35 + Velocity.Size2D() / 500.0)) - FVector::UpVector * Gravity;
		Point.Now += (Point.Now - Point.Before) * Keep + Push * (StepTime * StepTime);
		Point.Before = Old;
	};
	auto Hold = [](FPoint& A, FPoint& B, double Length, bool bFixedA)
	{
		const FVector Delta = B.Now - A.Now;
		const double Distance = Delta.Size();
		if (Distance < UE_KINDA_SMALL_NUMBER) { return; }
		const FVector Fix = Delta * ((Distance - Length) / Distance);
		if (bFixedA) { B.Now -= Fix; }
		else { A.Now += Fix * 0.5; B.Now -= Fix * 0.5; }
	};
	auto KeepOut = [&](FPoint& Point, double Radius)
	{
		if (bAlive)
		{
			FVector Out = Point.Now - Origin;
			Out.Z = 0.0;
			const double Behind = FVector::DotProduct(Out, Forward);
			// Stoffet holder seg bak ryggen og utenfor kroppen.
			if (Behind > -Radius) { Point.Now -= Forward * (Behind + Radius); }
		}
		Point.Now.Z = FMath::Max(Point.Now.Z, Origin.Z + 3.0);
	};

	for (int32 Step = 1; Step <= Steps; ++Step)
	{
		const double Part = static_cast<double>(Step) / Steps;
		for (int32 Index = CapeColumns; Index < Cape.Num(); ++Index) { Move(Cape[Index], Index / CapeColumns * 0.7 + Index % CapeColumns * 0.5, 260.0); }
		for (int32 Index = 1; Index < TailPoints; ++Index) { Move(Tail[Index], Index * 0.8 + 2.0, 200.0); }
		for (int32 Column = 0; Column < CapeColumns; ++Column) { Cape[Column].Now = Cape[Column].Before = FMath::Lerp(AnchorFrom[Column], AnchorTo[Column], Part); }
		Tail[0].Now = Tail[0].Before = FMath::Lerp(TailFrom, TailTo, Part);

		for (int32 Pass = 0; Pass < 4; ++Pass)
		{
			for (int32 Row = 1; Row < CapeRows; ++Row)
			{
				const double Spacing = CapeHalfWidth(Row) * 2.0 / (CapeColumns - 1);
				for (int32 Column = 0; Column < CapeColumns; ++Column)
				{
					FPoint& Point = Cape[Row * CapeColumns + Column];
					Hold(Cape[(Row - 1) * CapeColumns + Column], Point, CapeRowLength, Row == 1);
					if (Column > 0) { Hold(Cape[Row * CapeColumns + Column - 1], Point, Spacing, false); }
				}
			}
			for (int32 Index = 1; Index < TailPoints; ++Index) { Hold(Tail[Index - 1], Tail[Index], TailSegment, Index == 1); }
		}
		for (int32 Index = CapeColumns; Index < Cape.Num(); ++Index)
		{
			// Hoftene stikker lenger bak enn ryggen.
			KeepOut(Cape[Index], FMath::Min(12.0 + 2.0 * (Index / CapeColumns), 20.0));
		}
		for (int32 Index = 1; Index < TailPoints; ++Index)
		{
			FPoint& Point = Tail[Index];
			const FVector FromHead = Point.Now - HeadCenter;
			const double Distance = FromHead.Size();
			if (Distance < 17.0 && Distance > UE_KINDA_SMALL_NUMBER) { Point.Now = HeadCenter + FromHead * (17.0 / Distance); }
			KeepOut(Point, 8.0);
		}
	}
}

void UIldriFigure::DrawCloth()
{
	const FVector Origin = GetComponentLocation();
	Cloth->SetWorldLocation(Origin);
	const bool bFirst = CapeSurface.Triangles.Num() == 0;

	// Kappe: roed med flammekant i oransje nederst.
	constexpr int32 Fine = 3;
	constexpr int32 FineColumns = (CapeColumns - 1) * Fine + 1;
	constexpr int32 FineRows = (CapeRows - 1) * Fine + 1;
	auto At = [this](int32 Row, int32 Column) { return Cape[FMath::Clamp(Row, 0, CapeRows - 1) * CapeColumns + FMath::Clamp(Column, 0, CapeColumns - 1)].Now; };
	auto Curve = [](const FVector& A, const FVector& B, const FVector& C, const FVector& D, double T)
	{
		return B + (C - A) * (0.5 * T) + (A * 2.0 - B * 5.0 + C * 4.0 - D) * (0.5 * T * T) + (B * 3.0 - A - C * 3.0 + D) * (0.5 * T * T * T);
	};
	CapeSurface.Vertices.SetNum(FineColumns * FineRows);
	CapeSurface.Normals.SetNum(FineColumns * FineRows);
	for (int32 Row = 0; Row < FineRows; ++Row)
	{
		const int32 R = FMath::Min(Row / Fine, CapeRows - 2);
		const double V = static_cast<double>(Row) / Fine - R;
		for (int32 Column = 0; Column < FineColumns; ++Column)
		{
			const int32 C = FMath::Min(Column / Fine, CapeColumns - 2);
			const double U = static_cast<double>(Column) / Fine - C;
			FVector Lines[4];
			for (int32 Index = 0; Index < 4; ++Index) { Lines[Index] = Curve(At(R + Index - 1, C - 1), At(R + Index - 1, C), At(R + Index - 1, C + 1), At(R + Index - 1, C + 2), U); }
			FVector Position = Curve(Lines[0], Lines[1], Lines[2], Lines[3], V);
			// To spisser nederst, som paa karakterarket.
			const double Across = static_cast<double>(Column) / (FineColumns - 1);
			const double Notch = 0.5 + 0.5 * FMath::Cos(Across * UE_DOUBLE_TWO_PI * 2.0);
			const double Low = FMath::Clamp((static_cast<double>(Row) / (FineRows - 1) - 0.75) / 0.25, 0.0, 1.0);
			if (Row > 0) { Position += (Lines[1] - Lines[2]).GetSafeNormal() * (Notch * Low * 11.0); }
			CapeSurface.Vertices[Row * FineColumns + Column] = Position - Origin;
		}
	}
	for (int32 Row = 0; Row < FineRows; ++Row)
	{
		for (int32 Column = 0; Column < FineColumns; ++Column)
		{
			const FVector Down = CapeSurface.Vertices[FMath::Min(Row + 1, FineRows - 1) * FineColumns + Column] - CapeSurface.Vertices[FMath::Max(Row - 1, 0) * FineColumns + Column];
			const FVector Over = CapeSurface.Vertices[Row * FineColumns + FMath::Min(Column + 1, FineColumns - 1)] - CapeSurface.Vertices[Row * FineColumns + FMath::Max(Column - 1, 0)];
			CapeSurface.Normals[Row * FineColumns + Column] = FVector::CrossProduct(Over, Down).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		}
	}
	if (bFirst)
	{
		for (int32 Row = 0; Row < FineRows; ++Row)
		{
			for (int32 Column = 0; Column < FineColumns; ++Column)
			{
				const double Across = static_cast<double>(Column) / (FineColumns - 1);
				const double Edge = 0.80 + 0.07 * FMath::Cos(Across * UE_DOUBLE_TWO_PI * 3.0);
				const bool bOrange = static_cast<double>(Row) / (FineRows - 1) > Edge;
				CapeSurface.Colors.Add(Pack(FLinearColor(bOrange ? Hordespill::Orange : Hordespill::Red), 0.f));
				if (Row + 1 < FineRows && Column + 1 < FineColumns)
				{
					const int32 A = Row * FineColumns + Column;
					CapeSurface.Triangles.Append({ A, A + 1, A + FineColumns, A + 1, A + FineColumns + 1, A + FineColumns });
				}
			}
		}
		OrientTriangles(CapeSurface, 0);
	}

	// Hestehale: myk form langs kjeden, smal ved strikken og spiss nederst.
	constexpr int32 TailRows = (TailPoints - 1) * 3 + 1;
	TArray<FVector, TInlineAllocator<TailRows>> Centers;
	TArray<FVector2D, TInlineAllocator<TailRows>> Sizes;
	for (int32 Row = 0; Row < TailRows; ++Row)
	{
		const int32 I = FMath::Min(Row / 3, TailPoints - 2);
		auto Node = [this](int32 Index) { return Tail[FMath::Clamp(Index, 0, TailPoints - 1)].Now; };
		Centers.Add(Curve(Node(I - 1), Node(I), Node(I + 1), Node(I + 2), Row / 3.0 - I) - Origin);
		const double T = static_cast<double>(Row) / (TailRows - 1);
		const double Half = 9.5 * FMath::Pow(FMath::Sin(UE_DOUBLE_PI * FMath::Pow(T, 0.62)), 0.8);
		Sizes.Add(FVector2D(Half, Half * 0.75));
	}
	TailSurface = FSurface();
	AddStrand(TailSurface, Centers, Sizes, FVector(FRotator(0.f, Yaw + 90.f, 0.f).Vector()), FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.f);

	if (bFirst)
	{
		Cloth->CreateMeshSection(0, CapeSurface.Vertices, CapeSurface.Triangles, CapeSurface.Normals, {}, CapeSurface.Colors, {}, false);
		Cloth->CreateMeshSection(1, TailSurface.Vertices, TailSurface.Triangles, TailSurface.Normals, {}, TailSurface.Colors, {}, false);
		Cloth->SetMaterial(0, Paints[1]);
		Cloth->SetMaterial(1, Paints[1]);
	}
	else
	{
		Cloth->UpdateMeshSection(0, CapeSurface.Vertices, CapeSurface.Normals, {}, CapeSurface.Colors, {});
		Cloth->UpdateMeshSection(1, TailSurface.Vertices, TailSurface.Normals, {}, TailSurface.Colors, {});
	}
}

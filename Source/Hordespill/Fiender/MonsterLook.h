#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"

/** Utseendet til en fiende denne ruten. */
struct FMonsterPose
{
	FVector2f Position = FVector2f(0.f, 0.f);
	FVector2f Facing = FVector2f(1.f, 0.f);
	float Radius = 0.f;
	float Phase = 0.f;
	/** 0..1 naar den dukker opp, over 1 naar den popper. */
	float Grow = 1.f;
	float Squash = 0.f;
	float Lift = 0.f;
	/** Radianer framover, og over mot siden. */
	float Lean = 0.f;
	float Roll = 0.f;
	/** Se FMonsterSim::GetCharge. */
	float Charge = 0.f;
};

/** Formene og bevegelsene til de vanlige fiendene. Bare grunnformer, til modellene fra Meshy er paa plass. Bossene tegnes et annet sted. */
namespace MonsterLook
{
	inline constexpr int32 NumKinds = static_cast<int32>(EHordeKind::Lampwisp) + 1;
	inline constexpr int32 MaxParts = 4;

	struct FPartLook
	{
		const TCHAR* Name;
		bool bCone;
		/** Kopier per fiende. */
		int32 PerSlot;
		FColor ColorA, ColorB;
		float Glow;
		/** Legges til Glow naar fienden sikter eller lader. */
		float ChargeGlow;
		bool bFlash;
	};
	/** Del 0 er kroppen. Den kaster skygge og farges av effektene. */
	const FPartLook* GetParts(EHordeKind Kind, int32& OutCount);

	/** En modell som erstatter grunnformene naar den finnes. Den ser mot +X, med origo paa bakken, og leser de samme fem tallene som M_ToonInstanced. */
	struct FModelLook
	{
		const TCHAR* Path;
		/** Justering naar modellen ikke passer. 1 er stoerrelsen den er importert i. */
		float Scale;
		float Lift;
		/** Grader. */
		float Yaw;
		/** Farger den moerke kroppen. Hvit lar teksturen vaere som den er. */
		FLinearColor Tint = FLinearColor::White;
	};
	const FModelLook& GetModel(EHordeKind Kind);

	FMonsterPose MakePose(const FHordeSim& Sim, int32 Index);
	FMonsterPose MakePose(const FHordeDying& Dead);
	/** Skriver alle kopiene av hver del. Out[Part] har plass til PerSlot. */
	void WriteShapes(EHordeKind Kind, const FMonsterPose& Pose, FTransform* const* Out);
	FTransform WriteModel(EHordeKind Kind, const FMonsterPose& Pose);
}

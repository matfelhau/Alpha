#pragma once

#include "CoreMinimal.h"

/** Tiden paa doegnet bak hovedmenyen. Runden er alltid om dagen. */
enum class EMenuScene : uint8 { Day, Evening, Night, Count };

/** Lyset i landskapet. Dag er slik ALandskapActor er bygget. */
struct FSceneLight
{
	/** Hoeyden og retningen paa sola, i grader. */
	float Pitch = -46.f;
	float Yaw = -40.f;
	/** Ganges med styrken om dagen. */
	float Strength = 1.f;
	FLinearColor Color = FLinearColor(1.f, 0.93f, 0.80f);
	/** Ganges med himmelen og himmellyset. */
	FLinearColor Sky = FLinearColor(1.f, 1.f, 1.f);
	float Ambient = 1.f;
};

namespace MenuScene
{
	inline constexpr int32 Num = static_cast<int32>(EMenuScene::Count);

	/** Navnet scenen er lagret under. Kan ikke byttes. */
	HORDESPILL_API FName GetKey(EMenuScene Scene);
	/** Ukjent navn gir dag. */
	HORDESPILL_API EMenuScene Find(FName Key);
	/** Gaar rundt i endene. */
	HORDESPILL_API EMenuScene Move(EMenuScene Scene, int32 Step);
	HORDESPILL_API FSceneLight GetLight(EMenuScene Scene);
	/** Amount 0 er A, og 1 er B. Dreier sola korteste vei. */
	HORDESPILL_API FSceneLight Blend(const FSceneLight& A, const FSceneLight& B, float Amount);
}

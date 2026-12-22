#include "MenuScene.h"

FName MenuScene::GetKey(EMenuScene Scene)
{
	switch (Scene)
	{
	case EMenuScene::Evening: return TEXT("Evening");
	case EMenuScene::Night: return TEXT("Night");
	default: return TEXT("Day");
	}
}

EMenuScene MenuScene::Find(FName Key)
{
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const EMenuScene Scene = static_cast<EMenuScene>(Index);
		if (GetKey(Scene) == Key) { return Scene; }
	}
	return EMenuScene::Day;
}

EMenuScene MenuScene::Move(EMenuScene Scene, int32 Step)
{
	return static_cast<EMenuScene>(((static_cast<int32>(Scene) + Step) % Num + Num) % Num);
}

FSceneLight MenuScene::GetLight(EMenuScene Scene)
{
	FSceneLight Light;
	if (Scene == EMenuScene::Evening)
	{
		// Lav og varm sol fra siden.
		Light.Pitch = -14.f;
		Light.Yaw = -62.f;
		Light.Strength = 0.95f;
		Light.Color = FLinearColor(1.f, 0.58f, 0.28f);
		Light.Sky = FLinearColor(1.f, 0.72f, 0.55f);
		Light.Ambient = 0.7f;
	}
	else if (Scene == EMenuScene::Night)
	{
		// Maanen, saa figuren fortsatt synes godt.
		Light.Pitch = -38.f;
		Light.Yaw = -25.f;
		Light.Strength = 0.32f;
		Light.Color = FLinearColor(0.55f, 0.70f, 1.f);
		Light.Sky = FLinearColor(0.10f, 0.15f, 0.34f);
		Light.Ambient = 0.35f;
	}
	return Light;
}

FSceneLight MenuScene::Blend(const FSceneLight& A, const FSceneLight& B, float Amount)
{
	const float Part = FMath::Clamp(Amount, 0.f, 1.f);
	float Turn = FMath::Fmod(B.Yaw - A.Yaw, 360.f);
	if (Turn > 180.f) { Turn -= 360.f; }
	if (Turn < -180.f) { Turn += 360.f; }
	FSceneLight Light;
	Light.Pitch = FMath::Lerp(A.Pitch, B.Pitch, Part);
	Light.Yaw = A.Yaw + Turn * Part;
	Light.Strength = FMath::Lerp(A.Strength, B.Strength, Part);
	Light.Color = FMath::Lerp(A.Color, B.Color, Part);
	Light.Sky = FMath::Lerp(A.Sky, B.Sky, Part);
	Light.Ambient = FMath::Lerp(A.Ambient, B.Ambient, Part);
	return Light;
}

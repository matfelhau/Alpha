#pragma once

#include "CoreMinimal.h"

/** Rekkefoelgen naar kvalitetene sammenlignes: bytt, la bildet falle til ro, tell bilder i sekundet, og ta et bilde. Uten motoren, saa den kan testes. */
class HORDESPILL_API FGrafikkplan
{
public:
	static constexpr int32 NumLevels = 4;
	/** De foerste rutene etter et bytte er trege, og bildet er ikke skarpt ennaa. */
	static constexpr float SettleSeconds = 0.9f;
	static constexpr float MeasureSeconds = 0.7f;
	/** Kommer ikke bildet, gaar den videre uten. */
	static constexpr float ImageSeconds = 3.f;

	enum class EStep : uint8 { Wait, SetLevel, TakeImage, Finish };

	/** Kalles en gang per rute. Det den svarer, skal gjoeres med en gang. */
	EStep Update(float DeltaSeconds);
	/** Bildet er tatt. */
	void AddImage();
	bool IsDone() const { return Level >= NumLevels; }
	/** Den som proeves naa. */
	int32 GetLevel() const { return FMath::Clamp(Level, 0, NumLevels - 1); }
	int32 GetFps(int32 Of) const { return Fps[Of]; }

private:
	int32 Level = INDEX_NONE;
	int32 Frames = 0;
	float Time = 0.f;
	bool bImage = false;
	bool bAsked = false;
	int32 Fps[NumLevels] = {};
};

/** Hva som staar paa hver side av linjen. */
struct HORDESPILL_API FGrafikkvalg
{
	/** Kvaliteten til venstre og hoeyre. Aldri den samme. */
	int32 Sides[2] = { 0, FGrafikkplan::NumLevels - 1 };
	/** Andel av bredden. */
	float Line = 0.5f;

	/** Hopper over den som staar paa den andre siden. */
	void Change(int32 Side, int32 Step);
	/** Holder begge sidene synlige. */
	void SetLine(float Wanted) { Line = FMath::Clamp(Wanted, 0.04f, 0.96f); }
};

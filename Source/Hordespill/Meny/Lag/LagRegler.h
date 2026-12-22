#pragma once

#include "CoreMinimal.h"

/** Drap uten pause. Leser bare hvor mange som er drept til naa. */
class HORDESPILL_API FDrapsrekke
{
public:
	/** Saa lenge rekken lever etter et drap. */
	static constexpr float Window = 2.5f;
	/** Kortere rekker vises ikke. */
	static constexpr int32 MinShown = 10;
	static constexpr float FadeSeconds = 0.6f;

	/** Hver rute. En ny runde merkes paa at tiden eller drapene gaar tilbake. */
	void Update(float RunTime, int32 Kills);
	int32 GetCount() const { return Count; }
	/** Den lengste i runden, ogsaa om den var for kort til aa vises. */
	int32 GetBest() const { return Best; }
	/** Tallet paa skjermen. Blir staaende mens en ferdig rekke toner ut. */
	int32 GetShownCount() const { return Count > 0 ? Count : Ended; }
	/** Tiden som er igjen til neste drap, 0..1. */
	float GetLeft() const { return Count > 0 ? FMath::Clamp(1.f - (Now - LastKill) / Window, 0.f, 1.f) : 0.f; }
	float GetShown() const;
	/** 1 rett etter et drap. */
	float GetPop() const { return Count > 0 ? FMath::Exp(-12.f * (Now - LastKill)) : 0.f; }

private:
	float Now = 0.f;
	float LastKill = 0.f;
	float EndTime = 0.f;
	int32 LastKills = 0;
	int32 Count = 0;
	int32 Ended = 0;
	int32 Best = 0;
};

/** Nedtellingen naar pausen lukkes. Runden staar stille til den er ferdig. Etter kortene og kisten gaar runden videre med en gang. */
class HORDESPILL_API FNedtelling
{
public:
	static constexpr int32 Steps = 3;
	static constexpr float StepSeconds = 0.5f;

	/** bHeld: menyen holder runden. bPaused: det er pausen som gjoer det, og ikke kortene. bInRun: runden er i gang. DeltaSeconds er ekte tid. En runde som er startet paa nytt, telles ikke ned. */
	void Update(float DeltaSeconds, bool bWanted, bool bHeld, bool bPaused, bool bInRun, float RunTime);
	bool IsRunning() const { return Left > 0.f; }
	/** 3, 2, 1. 0 naar den ikke gaar. */
	int32 GetNumber() const { return IsRunning() ? FMath::Clamp(FMath::CeilToInt(Left / StepSeconds), 1, Steps) : 0; }
	/** Hvor mye som er igjen av dette tallet, 0..1. */
	float GetFraction() const { return IsRunning() ? FMath::Clamp(Left / StepSeconds - (GetNumber() - 1), 0.f, 1.f) : 0.f; }

private:
	float Left = 0.f;
	float HeldAt = 0.f;
	bool bHolding = false;
	/** Pausen var det siste som holdt runden. */
	bool bWasHeld = false;
};

enum class EPlukk : uint8 { Exp, Health, Chest, Lodestone };

struct FPlukkrad
{
	EPlukk Kind = EPlukk::Exp;
	/** 0 viser bare navnet. */
	int32 Amount = 0;
	/** Sekunder siden raden kom, og siden det sist kom noe i den. */
	float Age = 0.f;
	float Idle = 0.f;
	/** Toner ut. Nye ting faar en ny rad. */
	float Leaving = 0.f;

	float GetShown() const;
};

/** Det spilleren nettopp har plukket opp. Like ting slaas sammen. */
class HORDESPILL_API FPlukkliste
{
public:
	static constexpr int32 MaxRows = 4;
	static constexpr float IdleSeconds = 2.5f;
	/** EXP kommer hele tiden, saa raden begynner forfra etter dette. */
	static constexpr float MaxSeconds = 6.f;
	static constexpr float FadeSeconds = 0.4f;

	void Reset() { Rows.Reset(); }
	void Add(EPlukk Kind, int32 Amount);
	void Step(float DeltaSeconds);
	const TArray<FPlukkrad>& GetRows() const { return Rows; }

private:
	TArray<FPlukkrad> Rows;
};

/** Et lite kart med spilleren i midten. Fiendene telles i et grovt nett som ligger langs kantene av ruteren. */
class HORDESPILL_API FHordeKart
{
public:
	static constexpr int32 Side = 21;
	/** Fra midten til spissen, i cm. */
	static constexpr float Range = 2600.f;

	/** Toemmer kartet. Yaw er kameraets, i radianer, saa opp paa kartet er opp paa skjermen. */
	void Begin(const FVector2f& InCenter, float Yaw);
	void Add(const FVector2f& Where, int32 Count);
	/** Hvor tett det er i et punkt i nettet, 0..1. */
	float GetShade(int32 X, int32 Y) const;
	/** Punktet i nettet paa kartet: hoeyre og ned, 1 er spissen. */
	static FVector2f GetPoint(int32 X, int32 Y);
	/** Et sted i verden paa kartet. Det som er utenfor, legges paa kanten. */
	FVector2f GetPlace(const FVector2f& Where) const;

private:
	FVector2f ToMap(const FVector2f& Where) const;

	float Counts[Side * Side] = {};
	FVector2f Center = FVector2f(0.f, 0.f);
	FVector2f Right = FVector2f(0.f, 1.f);
	FVector2f Forward = FVector2f(1.f, 0.f);
};

enum class EReplikk : uint8 { BossComes, LowHealth, BossFalls, Count };

/** Bestemmer naar figuren faar si noe, saa hun ikke snakker hele tiden. */
class HORDESPILL_API FReplikkstyring
{
public:
	static constexpr float ShownSeconds = 4.f;
	/** Fra en replikk starter til den neste kan. Bossen venter ikke. */
	static constexpr float Gap = 12.f;
	/** Lite liv kan komme og gaa mange ganger. */
	static constexpr float LowHealthGap = 45.f;

	void Reset();
	/** false naar det er for tett paa forrige. */
	bool Ask(EReplikk NewEvent, float RunTime);
	EReplikk GetEvent() const { return Event; }
	/** Hvor mange ganger denne hendelsen har faatt en replikk foer. Brukes til aa bytte setning. */
	int32 GetTurn() const { return Turn; }
	float GetShown(float RunTime) const;

private:
	EReplikk Event = EReplikk::Count;
	int32 Turn = 0;
	int32 Times[static_cast<int32>(EReplikk::Count)] = {};
	float Started = -1000.f;
	float LastLow = -1000.f;
};

namespace RundeReplikker
{
	/** Setningen paa engelsk, hoeyst to linjer. Figurer uten egne setninger faar de vanlige. */
	HORDESPILL_API const TCHAR* Get(const TCHAR* Figure, EReplikk Event, int32 Turn);
}

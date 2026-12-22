#pragma once

#include "CoreMinimal.h"
#include "StoryData.h"

enum class EStoryState : uint8
{
	/** Vanlig runde. */
	None,
	Running,
	/** Maalet er naadd. Runden er over litt senere. */
	Cleared,
	Failed
};

/** Et sted med en ring paa bakken. */
struct FStoryPlace
{
	FVector2f Position = FVector2f(0.f, 0.f);
	/** Hvor mye av ringen som er fylt, 0..1. */
	float Held = 0.f;
	/** false til det er dette stedets tur. */
	bool bShown = false;
	bool bDone = false;
};

/** Det maalene leser av runden hver rute. */
struct FStoryMoment
{
	float RunTime = 0.f;
	FVector2f Player = FVector2f(0.f, 0.f);
	int32 Kills = 0;
	/** Bossen i runden er slaatt. */
	bool bBossDown = false;
};

/** Maalet i en historierunde. Ren C++. XY i cm. */
class HORDESPILL_API FStorySim
{
public:
	/** Runden maa leve like lenge, som de i StoryData gjoer. */
	void Start(int32 InChapter, int32 InRun, const FStoryRun& InData);
	void Stop() { *this = FStorySim(); }
	/** En gang per rute mens runden er i gang. true den ene gangen runden skal avsluttes. */
	bool Step(float DeltaSeconds, const FStoryMoment& Moment);
	/** Spilleren falt. true hvis hun reiser seg, bare en gang i hver runde. */
	bool GetUp();
	/** Spilleren falt for godt, eller gikk ut. Gjoer ingenting naar maalet er naadd. */
	void Fail();

	bool IsActive() const { return State != EStoryState::None; }
	EStoryState GetState() const { return State; }
	bool IsCleared() const { return State == EStoryState::Cleared; }
	/** null i en vanlig runde. */
	const FStoryRun* GetRun() const { return Data; }
	int32 GetChapterIndex() const { return Chapter; }
	int32 GetRunIndex() const { return Run; }

	/** Klart av alle: steder, traader eller bossen. Survive teller hele minutter. */
	int32 GetDone() const;
	int32 GetNeeded() const;
	/** Tid igjen. false naar runden ikke har noen grense. */
	bool GetTimeLeft(float& OutSeconds) const;
	const TArray<FStoryPlace>& GetPlaces() const { return Places; }
	/** Stedet spilleren staar i, ellers det naermeste som er framme og ikke klart. INDEX_NONE naar det ikke er noe, f.eks. foer klokken ringer igjen. */
	int32 GetNextPlace() const { return Next; }
	/** Spilleren staar i ringen til GetNextPlace. */
	bool IsInRing() const { return bInRing; }
	/** Alderen paa horden: rundetiden, og litt til for hvert sekund i en ring med Rush. */
	float GetHordeTime(float RunTime) const { return RunTime + Extra; }

	bool HasFallen() const { return bFallen; }
	/** Stjernene denne runden har gitt, se StoryStars. 0 til den er klart. */
	int32 GetStars() const;
	/** Tiden da maalet ble naadd, eller saa langt runden er kommet. */
	float GetTime() const { return Time; }

private:
	void StepPlaces(float DeltaSeconds, const FStoryMoment& Moment);
	bool IsGoalMet(const FStoryMoment& Moment) const;

	const FStoryRun* Data = nullptr;
	int32 Chapter = INDEX_NONE;
	int32 Run = INDEX_NONE;
	EStoryState State = EStoryState::None;
	TArray<FStoryPlace> Places;
	int32 Next = INDEX_NONE;
	bool bInRing = false;
	bool bFallen = false;
	bool bBossDown = false;
	bool bEnded = false;
	int32 Kills = 0;
	float Time = 0.f;
	float Extra = 0.f;
	/** Reach: sekunder til neste sted viser seg. */
	float Wait = 0.f;
	/** Sekunder siden maalet ble naadd. */
	float Since = 0.f;
};

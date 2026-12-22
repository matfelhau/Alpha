#pragma once

#include "CoreMinimal.h"

/** Hvor mye sterkere horden er. 1 er vanlig. Bossene har sin egen styrke. */
struct FHordeStrength
{
	float Health = 1.f;
	float Damage = 1.f;
};

/** Tallene til Danger Level. De er forslag. */
namespace DangerRules
{
	inline constexpr int32 NumLevels = 5;

	struct FLevel
	{
		/** Sekunder ut i runden. Aldri samtidig med at en boss kommer. */
		float Start;
		FHordeStrength Strength;
		/** Ganges med det runden gir av Starlight mens nivaaet varer. */
		float Reward;
	};

	inline constexpr FLevel Levels[NumLevels] = {
		{ 0.f, { 1.f, 1.f }, 1.f },
		{ 120.f, { 1.15f, 1.1f }, 1.2f },
		{ 240.f, { 1.3f, 1.2f }, 1.4f },
		{ 420.f, { 1.5f, 1.3f }, 1.6f },
		// Ikke ti minutter: da sier trinnene i Endless fra.
		{ 660.f, { 1.75f, 1.4f }, 1.8f },
	};

	/** Saa lenge vises et nytt nivaa. */
	inline constexpr float NoticeTime = 3.2f;

	/** Sekundene en vanlig runde faar betalt for, naar hvert nivaa loenner sin egen tid. */
	float GetPaidSeconds(float Seconds);
}

/** Farenivaaet i runden, fra 1 til 5. Ren C++. */
class FDangerSim
{
public:
	/** Nivaaet neste runde starter paa, for vanskeligere runder. bInClimbs = false holder det der hele runden. Gjelder fra neste Reset. */
	void SetStart(int32 Level, bool bInClimbs = true);
	void Reset();
	/** RunTime er sekunder ut i runden. */
	void Step(float RunTime);

	int32 GetLevel() const { return Level; }
	const FHordeStrength& GetStrength() const { return DangerRules::Levels[Level - 1].Strength; }
	/** Det Starlight ganges med akkurat naa. */
	float GetReward() const { return DangerRules::Levels[Level - 1].Reward; }
	/** Snittet for hele runden saa langt, saa hvert nivaa bare loenner tiden man overlevde der. */
	float GetAverageReward() const { return Clock > 0.f ? static_cast<float>(Earned / Clock) : 1.f; }
	/** Hvor synlig beskjeden om et nytt nivaa er, 0..1. */
	float GetNotice() const;

private:
	/** Betaler tiden fram til Until med satsen til nivaaet. */
	void Pay(float Until);

	int32 Start = 1;
	bool bClimbs = true;
	int32 Level = 1;
	float Clock = 0.f;
	/** Naar nivaaet sist oekte. Negativ foer det har skjedd. */
	float RaisedAt = -1.f;
	double Earned = 0.0;
};

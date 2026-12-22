#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"
#include "TeamShare.h"

/** Det som legges sammen gjennom alle rundene. Nye tall: legg til her og i RunStats::GetKey. */
enum class ERunSum : uint8
{
	Damage,
	/** Meter. */
	Distance,
	StillSeconds,
	KillsStanding,
	/** Under en firedel av livet. */
	LowSeconds,
	KillsLow,
	/** Under en firedel, og siden over halvparten igjen. */
	CloseCalls,
	Hits,
	Shots,
	DamageTaken,
	BossSeconds,
	KillsWithBoss,
	KillsFirstMinute,
	Choices,
	/** Ekte tid, for runden staar stille imens. */
	ChoiceSeconds,
	PickedLeft,
	PickedMiddle,
	PickedRight,
	Stars,
	FiveStars,
	/** Kort fra kister. */
	Granted,
	/** Meter hver vei, slik spilleren ser det. */
	Up,
	Right,
	Down,
	Left,
	/** Fiender som ble til blomster. */
	Flowers,
	Count
};

/** Det beste, eller det mest spesielle, i en enkelt runde. */
enum class ERunPeak : uint8
{
	Damage,
	Distance,
	MinuteKills,
	SecondDamage,
	MostAlive,
	UnhurtSeconds,
	StillSeconds,
	/** Meter fra der runden startet. */
	Farthest,
	Hits,
	Stars,
	Cards,
	/** Minst liv spilleren kom seg tilbake fra, i prosent. Lavest er best. */
	LowestHealth,
	/** Korteste runde som endte med at spilleren falt. Lavest er best. */
	ShortestRun,
	/** Ulike bosser slaatt. */
	Bosses,
	Count
};

namespace RunStats
{
	inline constexpr int32 NumSums = static_cast<int32>(ERunSum::Count);
	inline constexpr int32 NumPeaks = static_cast<int32>(ERunPeak::Count);
	inline constexpr float LowHealth = 0.25f;
	inline constexpr float SafeHealth = 0.5f;
	/** Langsommere enn dette er aa staa stille, m/s. */
	inline constexpr float StillSpeed = 0.5f;
	/** Et valg som tar lenger tid enn dette, er en pause i spillingen. */
	inline constexpr double MaxChoice = 60.0;

	/** Navnene tallene er lagret under. Kan ikke byttes. */
	HORDESPILL_API FName GetKey(ERunSum Sum);
	HORDESPILL_API FName GetKey(ERunPeak Peak);
	inline constexpr bool IsLowestBest(ERunPeak Peak) { return Peak == ERunPeak::LowestHealth || Peak == ERunPeak::ShortestRun; }
}

/** Et oeyeblikk i runden. 0 = har ikke skjedd. */
struct FRunMark
{
	double Value = 0.0;
	/** Sekunder ut i runden. */
	float Time = 0.f;
};

/** Veien gjennom runden, med like lang tid mellom punktene. Blir den lang, tynnes den ut, saa den aldri tar mer plass. */
struct HORDESPILL_API FRunPath
{
	static constexpr int32 MaxPoints = 128;

	float Step = 2.f;
	/** cm fra midten av verdenen, som FRunMoment::Place. */
	TArray<FVector2f> Points;
	/** Drapene fra punktet foer og hit. Like lang som Points. */
	TArray<int32> Kills;

	void Update(float Time, const FVector2f& Place, int32 TotalKills);

private:
	int32 Counted = 0;
};

/** Et kort i en runde. */
struct FRunCard
{
	int32 Offered = 0;
	/** Valgt blant tre. */
	int32 Picked = 0;
	/** Faatt uten aa velge, f.eks. fra en kiste. */
	int32 Granted = 0;
	int32 BestStars = 0;
	/** Nivaaet da runden var over. */
	int32 Level = 0;
};

/** Tallene fra en runde, slik FStatBook tar imot dem. */
struct FRunTally
{
	double Sums[RunStats::NumSums] = {};
	/** 0 = ikke skjedd. */
	double Peaks[RunStats::NumPeaks] = {};
	/** Etter hvem som traff. Den siste plassen er ukjent. */
	int32 HitsByKind[EnemyKinds::Num + 1] = {};
	EHordeKind LastHit = EHordeKind::Count;
	TMap<FName, FRunCard> Cards;
	/** Skade etter det som gjorde den. */
	TMap<FName, double> Damage;
	/** Oeyeblikkene. Closest er livet spilleren kom seg tilbake fra, i hele liv. */
	FRunMark BiggestHit;
	FRunMark Streak;
	FRunMark Closest;
	FRunPath Path;
	/** Tidspunktene kistene ble aapnet. */
	TArray<float> Chests;
	/** Skaden hvert kort sto for, se FCardWorth. */
	TMap<FName, double> CardDamage;
	/** Spilleren foerst, og saa hjelperne. */
	TArray<FRunMate> Team;

	double Get(ERunSum Sum) const { return Sums[static_cast<int32>(Sum)]; }
	double Get(ERunPeak Peak) const { return Peaks[static_cast<int32>(Peak)]; }
	void Add(ERunSum Sum, double Amount) { Sums[static_cast<int32>(Sum)] += Amount; }
	/** Beholder den beste av verdiene. */
	HORDESPILL_API void Reach(ERunPeak Peak, double Value);
};

/** Runden akkurat naa. Leses en gang per bilde, uansett hvor stor horden er. */
struct FRunMoment
{
	/** Sekunder ut i runden. */
	float Time = 0.f;
	int32 Kills = 0;
	int32 Alive = 0;
	/** All skaden spilleren har gjort i runden. */
	double Damage = 0.0;
	/** cm. X er oppover paa skjermen, og Y mot hoeyre. */
	FVector2f Place = FVector2f(0.f, 0.f);
	float Health = 1.f;
	float MaxHealth = 1.f;
	bool bBoss = false;
	/** Det beste til naa i runden. */
	float BiggestHit = 0.f;
	int32 BestStreak = 0;
};

/** Teller det som skjer i en runde. Ren C++, saa den kan testes alene. */
class HORDESPILL_API FRunCounter
{
public:
	void Reset() { *this = FRunCounter(); }
	void Update(const FRunMoment& Now);
	void AddHit(EHordeKind Kind, float Damage, bool bShot);
	/** Kan kalles igjen i det samme valget, for eksempel etter Reroll. Da telles bare de nye kortene. */
	void AddOffer(TConstArrayView<FName> Keys);
	/** Slot er plassen i tilbudet fra venstre, og Seconds hvor lenge spilleren tenkte. Slot er INDEX_NONE naar Auto Pick valgte. */
	void AddPick(FName Key, int32 Slot, int32 Stars, double Seconds);
	void AddGranted(FName Key, int32 Stars);
	void AddChest() { Tally.Chests.Add(Last.Time); }
	/** Liv spilleren fikk av en paa laget. 0 er spilleren selv, og 1 og 2 er hjelperne. */
	void AddHealing(int32 Mate, float Amount) { Healed[FMath::Clamp(Mate, 0, 2)] += FMath::Max(0.f, Amount); }
	double GetHealing(int32 Mate) const { return Healed[FMath::Clamp(Mate, 0, 2)]; }

	/** Tallene til naa. Levels er nivaaet paa hvert kort. */
	FRunTally Finish(const TMap<FName, int32>& Levels, bool bDied) const;

private:
	FRunTally Tally;
	FRunMoment Last;
	FVector2f Start = FVector2f(0.f, 0.f);
	bool bStarted = false;
	/** Lavest siden livet sist var trygt. 0 = har ikke vaert lavt. */
	float Lowest = 0.f;
	/** Livet og tiden da det var lavest. */
	FRunMark Low;
	float StillSince = 0.f;
	float UnhurtSince = 0.f;
	/** Drap ved hvert hele sekund, saa det beste minuttet kan finnes. */
	TArray<int32> KillsAt;
	double DamageAt = 0.0;
	double Healed[3] = {};
	/** Kortene som er vist i valget som er aapent. */
	TArray<FName> Open;
};

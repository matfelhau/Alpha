#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"
#include "Math/RandomStream.h"
#include "Templates/Function.h"

/** Alle lydene. Filene lages av Verktoy/lag_lyder.py og heter det samme som i GetRule (LydRegler.cpp). */
enum class ELyd : uint8
{
	AttackFire,
	AttackSound,
	AttackBloom,
	Hit,
	EnemyDie,
	Shockwave,
	PlayerHurt,
	PlayerDeath,
	Exp,
	LevelUp,
	CardPick,
	TrailFire,
	TrailSound,
	TrailBloom,
	BurstFire,
	BurstSound,
	BurstBloom,
	BossWarning,
	BossDown,
	MenuMove,
	MenuConfirm,
	MenuBack,
	Count
};

/** Volumet i Settings. Master gjelder for begge. */
enum class ELydgruppe : uint8 { Effects, Music };

struct FLydRegel
{
	const TCHAR* Name;
	/** Filer aa velge mellom: Navn_1, Navn_2 … Med 1 heter filen bare Navn. */
	int32 Variants;
	float Volume;
	/** Tilfeldig endring av tonehoeyden, begge veier. 0 for lyder med melodi. */
	float PitchSpread;
	/** Sekunder foer den samme lyden kan starte igjen. */
	float MinInterval;
	/** Flest samtidig av denne lyden. */
	int32 MaxVoices;
	/** Spilles ogsaa naar det er fullt. Bare for sjeldne lyder. */
	bool bImportant = false;
	ELydgruppe Group = ELydgruppe::Effects;
};

struct FLydAvspilling
{
	int32 Variant = 0;
	float Volume = 1.f;
	float Pitch = 1.f;
};

/** Bestemmer hva som faar spilles, saa store horder ikke blir til stoey. Ren C++, uten allokering etter start. */
class HORDESPILL_API FLydRegler
{
public:
	static constexpr int32 MaxVoices = 20;
	/** Saa lenge etter forrige krystall stiger tonen videre. */
	static constexpr double ExpMemory = 0.7;

	explicit FLydRegler(int32 Seed = 1);

	static const FLydRegel& GetRule(ELyd Sound);
	/** Filnavnet til en variant, talt fra 0. */
	static FString GetFileName(ELyd Sound, int32 Variant);

	/** Now er sekunder som ogsaa gaar i pause. Events er hvor mange ting som skjedde i dette bildet: de blir en lyd, litt kraftigere. false naar lyden skal droppes. */
	bool Request(ELyd Sound, double Now, int32 Events, float Length, FLydAvspilling& Out);
	int32 GetVoices(double Now) const;
	int32 GetVoices(ELyd Sound, double Now) const;

private:
	struct FVoice
	{
		ELyd Sound = ELyd::Count;
		double End = 0.0;
	};

	int32 PickVariant(ELyd Sound, int32 Variants);

	static constexpr int32 NumSounds = static_cast<int32>(ELyd::Count);
	TArray<FVoice> Voices;
	double LastStart[NumSounds];
	int32 LastVariant[NumSounds];
	int32 ExpStep = 0;
	FRandomStream Random;
};

/** Det lydene trenger aa vite om spillet i ett bilde. */
struct FLydBilde
{
	bool bRun = false;
	float RunTime = 0.f;
	EHordeElement Element = EHordeElement::Fire;
	uint32 Casts = 0;
	int32 Kills = 0;
	double BasicDamage = 0.0;
	double EffectDamage = 0.0;
	float Health = 0.f;
	int32 Level = 1;
	int32 Exp = 0;
	/** Nedkjoelingen som er igjen paa Q og E. */
	float CooldownLeft[2] = {};
	bool bBossWarning = false;
	int32 Bosses = 0;

	/** EMenyside. -1 uten menyer. */
	int32 Side = -1;
	int32 Marked = 0;
	int32 Tab = 0;
	int32 Figure = 0;
	int32 OfferNumber = 0;
	/** En powerup naadde toppen, og det neste tilbudet venter. */
	bool bMaxed = false;
	/** Kortet med 5 stjerner snus naa. */
	bool bRevealed = false;
	/** Endrer seg naar spilleren stiller paa noe: volum, element, vaapen eller figur. */
	uint32 Setting = 0;
};

/** Finner ut hva som skjedde mellom to bilder. Da slipper resten av spillet aa vite om lyd. */
namespace LydVakt
{
	using FEmit = TFunctionRef<void(ELyd Sound, int32 Events)>;
	HORDESPILL_API void Compare(const FLydBilde& Before, const FLydBilde& Now, FEmit Emit);
}

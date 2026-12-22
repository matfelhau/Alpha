#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"
#include "HudPlass.h"
#include "RundePil.h"
#include "Skadetall.h"

/** En evne med egen tast. Den som eier evnen, setter tallene hver rute. */
struct FRundeEvne
{
	/** Navnet paa evnen, se RundeTegning::DrawIcon. Ukjente faar en ruter. */
	FName Icon;
	FString Key;
	/** Ventetiden i sekunder, og hvor mye som er igjen av den. */
	float Cooldown = 0.f;
	float Left = 0.f;
	/** Kort tekst i hjoernet: kjeden til Drop, eller hvor mange blomster Harvest har. Tom vises ikke. */
	FString Badge;
	/** Paa vei mot slaget, 0..1, der 1 er naa. Under null for evner uten takt. */
	float Pulse = -1.f;

	bool IsReady() const { return Left <= 0.f; }
	/** Hvor mye av ventetiden som er gaatt, 0..1. */
	float GetProgress() const { return Cooldown > 0.f ? FMath::Clamp(1.f - Left / Cooldown, 0.f, 1.f) : 1.f; }
	/** Hele sekunder som gjenstaar. Viser aldri 0 mens den venter. */
	int32 GetSeconds() const { return IsReady() ? 0 : FMath::Max(1, FMath::CeilToInt32(Left)); }
};

/** En hjelper paa laget, vist med bilde. */
struct FRundeHjelper
{
	/** Id i figurlisten, til bildet. */
	FName Id;
	EHordeElement Element = EHordeElement::Fire;
	/** Evnen hun hjelper med, slik den staar paa skjermen. */
	FString AbilityName;
	FRundeEvne Ability;
	/** 1 idet hun kommer, og ned til 0 naar hun er borte igjen. */
	float Helping = 0.f;

	FString GetStatus() const;
};

struct FRundePowerup
{
	FName Icon;
	FString Name;
	int32 Level = 0;
	/** Foelger elementet, og faar fargen til det. */
	bool bElement = false;
	/** Paa topp. Ikonet blir gull resten av runden. */
	bool bMaxed = false;
};

/** Et treff spilleren nettopp tok, som en bue mot den som traff. */
struct FRundeMerke
{
	float Angle = 0.f;
	/** Hvor synlig, og hvor haardt treffet var, begge 0..1. */
	float Shown = 0.f;
	float Weight = 0.f;
};

/** Et skadetall paa skjermen, 0..1 i begge retninger. */
struct FRundeTall
{
	FVector2f Place = FVector2f(0.f, 0.f);
	int32 Amount = 0;
	ESkadetall Sort = ESkadetall::Small;
	float Shown = 0.f;
	float Side = 0.f;
	/** Hvor langt det har steget, 0..1. */
	float Rise = 0.f;
};

struct FRundeBoss
{
	FString Name;
	/** Sekunder ut i runden. */
	float Time = 0.f;
};

/** Linjen under tiden: fra forrige boss falt, til den siste som er meldt. */
class HORDESPILL_API FRundeTidslinje
{
public:
	/** Kalles hver rute med bossene som kommer, i rekkefoelge. Tom liste naar ingen er meldt, f.eks. mens en boss lever. */
	void Update(float InRunTime, TConstArrayView<FRundeBoss> Upcoming);

	const TArray<FRundeBoss>& GetBosses() const { return Bosses; }
	/** null naar det ikke er noen aa vente paa. */
	const FRundeBoss* GetNext() const;
	/** Hele sekunder til neste boss. */
	int32 GetSecondsToNext() const;
	/** Plassen til et tidspunkt paa linjen, 0..1. */
	float GetPlace(float Time) const;
	float GetProgress() const { return GetPlace(RunTime); }

private:
	TArray<FRundeBoss> Bosses;
	float RunTime = 0.f;
	float Start = 0.f;
};

/** Livlinja til bossen, og navnet paa angrepet den varsler. */
struct HORDESPILL_API FRundeBosslinje
{
	FString Name;
	/** Det linja viser, 0..1. Fylles opp naar bossen kommer. */
	float Health = 0.f;
	float Trail = 0.f;
	/** 0 naar ingen boss lever. */
	float Shown = 0.f;
	/** Fasene skifter ved disse andelene av livet, fra hoeyest til lavest. */
	TArray<float> Marks;
	int32 Phase = 1;

	FString Attack;
	FName AttackIcon;
	float AttackShown = 0.f;
	/** Andel av skjermen, 0..1. */
	FVector2f AttackPlace = FVector2f(0.5f, 0.5f);

	/** Hver rute mens en boss lever. InHealth er andelen den har igjen. */
	void Update(float InHealth, TConstArrayView<float> InMarks, float DeltaSeconds);
	void Hide();
	int32 GetPhases() const { return Marks.Num() + 1; }
	/** Aldri 0 mens bossen lever. */
	int32 GetPercent() const { return Percent; }

private:
	int32 Percent = 0;
};

/** Alt skjermen under runden viser. Fylles av AHordeHUD og tegnes av SRundeHud. */
struct FRundeVisning
{
	/** Hvor synlig alt er, 0..1. */
	float Shown = 0.f;
	/** Hvor synlige tallene og linjene er. 0 naar det er rolig, se FRundeRo. */
	float Awake = 1.f;
	/** 1 mens en boss presenteres. Da viker maalerne, men ikke lagene i HudLag.h. */
	float Quiet = 0.f;
	/** Bare i forhaandsvisningen i Settings: hvor mye bildet er forstoerret rundt midten. */
	float Zoom = 1.f;
	/** Hvor spilleren vil ha delene. */
	FHudPlass Places;

	float Health = 0.f;
	/** Livet foer den groenne delen, se FRundeHeling. */
	float SettledHealth = 0.f;
	/** Det hun nettopp fikk tilbake, hvor synlig tallet er og hvor langt det har steget. */
	int32 Healed = 0;
	float HealedShown = 0.f;
	float HealedRise = 0.f;
	float MaxHealth = 1.f;
	/** Etterslepet i livslinja, og blinket etter et treff. */
	float TrailHealth = 0.f;
	float Flash = 0.f;
	/** 0 naar livet er greit, ellers styrken paa varselet, 0..1. */
	float Low = 0.f;
	/** Spilleren paa skjermen, 0..1 i begge retninger. */
	FVector2f Player = FVector2f(0.5f, 0.5f);
	TArray<FRundeMerke> Marks;
	TArray<FRundeTall> Numbers;
	TArray<FRundePil> Arrows;
	/** Tapet i det siste treffet, og hvor synlig tallet er. */
	int32 Lost = 0;
	float LostShown = 0.f;
	int32 Level = 1;
	float Exp = 0.f;
	/** EXP som mangler til neste nivaa. */
	int32 ExpLeft = 0;
	/** 1 rett etter et nytt nivaa. */
	float LevelFlash = 0.f;
	EHordeElement Element = EHordeElement::Fire;
	TArray<FRundeEvne> Abilities;
	TArray<FRundePowerup> Powerups;

	int32 Kills = 0;
	float RunTime = 0.f;
	FRundeTidslinje Timeline;

	FRundeBosslinje Boss;

	int32 Fps = 0;
};

namespace RundeTekst
{
	/** 06:42 */
	HORDESPILL_API FString Clock(float Seconds);
	/** 1:18 */
	HORDESPILL_API FString Countdown(int32 Seconds);
	/** Livet i hele tall: aldri 0 mens hun lever, og aldri over det hoeyeste. */
	HORDESPILL_API int32 Health(float Now, float Max);
	/** 3,906 */
	HORDESPILL_API FString Grouped(int32 Number);
}

namespace RundeForm
{
	/** Kanten av en ruter fra toppen og med klokka. Fraction av omkretsen, saa ventetiden kan leses paa kanten. */
	HORDESPILL_API TArray<FVector2f> GetBorder(const FVector2f& Center, float Radius, float Fraction);
}

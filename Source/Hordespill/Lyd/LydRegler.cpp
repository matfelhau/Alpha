#include "LydRegler.h"

#include "../Meny/MenyFlyt.h"

namespace
{
	// Navn, varianter, volum, tonespredning, pause, samtidige, viktig. Alt som kommer ofte, er lavt og har faa stemmer.
	constexpr FLydRegel Rules[] =
	{
		{ TEXT("attack_fire"), 3, 0.50f, 0.06f, 0.08f, 3 },
		{ TEXT("attack_sound"), 4, 0.50f, 0.f, 0.08f, 3 },
		{ TEXT("attack_bloom"), 3, 0.50f, 0.03f, 0.08f, 3 },
		{ TEXT("attack_water"), 3, 0.50f, 0.05f, 0.08f, 3 },
		{ TEXT("attack_time"), 3, 0.50f, 0.f, 0.08f, 3 },
		{ TEXT("attack_gravity"), 3, 0.55f, 0.04f, 0.08f, 3 },
		{ TEXT("attack_magnetism"), 3, 0.50f, 0.05f, 0.08f, 3 },
		{ TEXT("hit"), 4, 0.42f, 0.10f, 0.045f, 3 },
		{ TEXT("hit_water"), 3, 0.42f, 0.08f, 0.045f, 3 },
		{ TEXT("hit_time"), 3, 0.42f, 0.05f, 0.045f, 3 },
		{ TEXT("hit_gravity"), 3, 0.46f, 0.08f, 0.045f, 3 },
		{ TEXT("hit_magnetism"), 3, 0.42f, 0.10f, 0.045f, 3 },
		{ TEXT("hit_ink"), 3, 0.42f, 0.08f, 0.045f, 3 },
		{ TEXT("enemy_die"), 5, 0.42f, 0.07f, 0.05f, 5 },
		{ TEXT("shockwave"), 1, 0.55f, 0.05f, 0.12f, 2 },
		{ TEXT("echo"), 2, 0.42f, 0.f, 0.10f, 3 },
		{ TEXT("scrap"), 3, 0.36f, 0.12f, 0.06f, 3 },
		{ TEXT("wildfire"), 2, 0.50f, 0.05f, 1.5f, 2 },
		{ TEXT("meadow_fire"), 3, 0.40f, 0.04f, 1.0f, 3 },
		{ TEXT("player_hurt"), 3, 0.80f, 0.04f, 0.10f, 2, true },
		{ TEXT("player_death"), 1, 0.90f, 0.f, 1.0f, 1, true },
		{ TEXT("exp"), 1, 0.38f, 0.f, 0.045f, 4 },
		{ TEXT("level_up"), 1, 0.80f, 0.f, 0.3f, 2, true },
		{ TEXT("card_pick"), 1, 0.70f, 0.f, 0.1f, 2, true },
		{ TEXT("fusion_offer"), 1, 0.75f, 0.f, 0.5f, 1, true },
		{ TEXT("fusion_pick"), 1, 0.85f, 0.f, 0.5f, 1, true },
		{ TEXT("trail_fire"), 1, 0.75f, 0.03f, 0.2f, 2, true },
		{ TEXT("trail_sound"), 1, 0.75f, 0.f, 0.2f, 2, true },
		{ TEXT("trail_bloom"), 1, 0.75f, 0.f, 0.2f, 2, true },
		{ TEXT("trail_water"), 1, 0.75f, 0.03f, 0.2f, 2, true },
		{ TEXT("trail_time"), 1, 0.75f, 0.f, 0.2f, 2, true },
		{ TEXT("trail_gravity"), 1, 0.75f, 0.03f, 0.2f, 2, true },
		{ TEXT("trail_magnetism"), 1, 0.75f, 0.03f, 0.2f, 2, true },
		{ TEXT("burst_fire"), 1, 0.85f, 0.03f, 0.2f, 2, true },
		{ TEXT("burst_sound"), 1, 0.85f, 0.f, 0.2f, 2, true },
		{ TEXT("burst_bloom"), 1, 0.85f, 0.f, 0.2f, 2, true },
		{ TEXT("burst_water"), 1, 0.85f, 0.03f, 0.2f, 2, true },
		{ TEXT("burst_time"), 1, 0.85f, 0.f, 0.2f, 2, true },
		{ TEXT("burst_gravity"), 1, 0.85f, 0.03f, 0.2f, 2, true },
		{ TEXT("burst_magnetism"), 1, 0.85f, 0.03f, 0.2f, 2, true },
		{ TEXT("flare_kick"), 3, 0.52f, 0.05f, 0.08f, 3 },
		{ TEXT("wildfire_dash"), 1, 0.75f, 0.03f, 0.2f, 2, true },
		{ TEXT("flashpoint"), 1, 0.90f, 0.f, 0.2f, 2, true },
		{ TEXT("petal_ring"), 3, 0.48f, 0.f, 0.08f, 3 },
		{ TEXT("safe_garden"), 1, 0.75f, 0.f, 0.2f, 2, true },
		{ TEXT("golden_hour"), 1, 0.85f, 0.f, 0.2f, 2, true },
		{ TEXT("drizzle"), 3, 0.48f, 0.05f, 0.10f, 3 },
		{ TEXT("stillwater"), 1, 0.80f, 0.f, 0.2f, 2, true },
		{ TEXT("first_frost"), 1, 0.85f, 0.f, 0.2f, 2, true },
		{ TEXT("nightfall"), 3, 0.50f, 0.f, 0.08f, 3 },
		{ TEXT("borrowed_time"), 1, 0.80f, 0.f, 0.2f, 2, true },
		{ TEXT("midnight"), 1, 0.90f, 0.f, 0.2f, 2, true },
		{ TEXT("long_stroke"), 3, 0.50f, 0.f, 0.08f, 3 },
		{ TEXT("second_draft"), 1, 0.80f, 0.f, 0.2f, 2, true },
		{ TEXT("final_page"), 1, 0.90f, 0.f, 0.2f, 2, true },
		{ TEXT("boss_warning"), 1, 0.90f, 0.f, 2.0f, 1, true },
		{ TEXT("boss_down"), 1, 0.95f, 0.f, 1.0f, 1, true },
		{ TEXT("menu_move"), 1, 0.60f, 0.f, 0.03f, 3, true },
		{ TEXT("menu_confirm"), 1, 0.70f, 0.f, 0.05f, 2, true },
		{ TEXT("menu_back"), 1, 0.70f, 0.f, 0.05f, 2, true },
		{ TEXT("shop_buy"), 1, 0.70f, 0.f, 0.1f, 2, true },
		{ TEXT("summon_pull"), 1, 0.80f, 0.f, 0.5f, 1, true },
		{ TEXT("summon_four"), 1, 0.75f, 0.f, 0.1f, 3, true },
		{ TEXT("summon_five"), 1, 0.90f, 0.f, 0.5f, 1, true },
		{ TEXT("near_miss"), 1, 0.34f, 0.f, 0.07f, 2 },
	};
	static_assert(UE_ARRAY_COUNT(Rules) == static_cast<int32>(ELyd::Count), "En regel per lyd, i samme rekkefoelge");

	/** Femtonerekka i D-dur, saa stigende EXP alltid passer til resten. */
	constexpr int32 ExpScale[] = { 0, 2, 4, 7, 9, 12 };
	constexpr double LongAgo = -1000.0;

	/** Slik evnene heter i Abilities i Config/DefaultGame.ini. Samme rekkefoelge som i ELyd, fra FlareKick. */
	const TCHAR* const AbilityNames[] =
	{
		TEXT("FlareKick"), TEXT("WildfireDash"), TEXT("Flashpoint"),
		TEXT("PetalRing"), TEXT("SafeGarden"), TEXT("GoldenHour"),
		TEXT("Drizzle"), TEXT("Stillwater"), TEXT("FirstFrost"),
		TEXT("Nightfall"), TEXT("BorrowedTime"), TEXT("Midnight"),
		TEXT("LongStroke"), TEXT("SecondDraft"), TEXT("FinalPage"),
	};
	static_assert(static_cast<int32>(ELyd::FlareKick) + UE_ARRAY_COUNT(AbilityNames) == static_cast<int32>(ELyd::FinalPage) + 1, "Et navn per evne");
}

FLydRegler::FLydRegler(int32 Seed) : Random(Seed)
{
	Voices.Reserve(MaxVoices * 2);
	for (double& Start : LastStart) { Start = LongAgo; }
	for (int32& Variant : LastVariant) { Variant = INDEX_NONE; }
}

const FLydRegel& FLydRegler::GetRule(ELyd Sound)
{
	return Rules[static_cast<int32>(Sound)];
}

FString FLydRegler::GetFileName(ELyd Sound, int32 Variant)
{
	const FLydRegel& Rule = GetRule(Sound);
	return Rule.Variants > 1 ? FString::Printf(TEXT("%s_%d"), Rule.Name, Variant + 1) : FString(Rule.Name);
}

ELyd FLydRegler::FindAbility(FName Ability)
{
	if (Ability.IsNone()) { return ELyd::Count; }
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(AbilityNames)); ++Index)
	{
		if (Ability == AbilityNames[Index]) { return static_cast<ELyd>(static_cast<int32>(ELyd::FlareKick) + Index); }
	}
	return ELyd::Count;
}

int32 FLydRegler::GetVoices(double Now) const
{
	int32 Count = 0;
	for (const FVoice& Voice : Voices) { Count += Voice.End > Now ? 1 : 0; }
	return Count;
}

int32 FLydRegler::GetVoices(ELyd Sound, double Now) const
{
	int32 Count = 0;
	for (const FVoice& Voice : Voices) { Count += Voice.Sound == Sound && Voice.End > Now ? 1 : 0; }
	return Count;
}

int32 FLydRegler::PickVariant(ELyd Sound, int32 Variants)
{
	int32& Last = LastVariant[static_cast<int32>(Sound)];
	// Power Chord er en akkordrekke. Ellers tilfeldig, men aldri den samme to ganger paa rad.
	if (Variants < 2) { Last = 0; }
	else if (Sound == ELyd::AttackSound || Last == INDEX_NONE) { Last = (Last + 1) % Variants; }
	else { Last = (Last + 1 + Random.RandHelper(Variants - 1)) % Variants; }
	return Last;
}

bool FLydRegler::Request(ELyd Sound, double Now, int32 Events, float Length, FLydAvspilling& Out)
{
	if (Events <= 0 || Sound == ELyd::Count) { return false; }
	const FLydRegel& Rule = GetRule(Sound);
	double& Last = LastStart[static_cast<int32>(Sound)];
	if (Now - Last < Rule.MinInterval) { return false; }
	Voices.RemoveAllSwap([Now](const FVoice& Voice) { return Voice.End <= Now; }, EAllowShrinking::No);
	if (GetVoices(Sound, Now) >= Rule.MaxVoices || (Voices.Num() >= MaxVoices && !Rule.bImportant)) { return false; }

	Out.Variant = PickVariant(Sound, Rule.Variants);
	// Ti drap paa en gang er litt kraftigere enn ett, aldri ti ganger.
	Out.Volume = Rule.Volume * FMath::Min(1.f + 0.12f * FMath::Log2(static_cast<float>(Events)), 1.5f);
	Out.Pitch = 1.f + Rule.PitchSpread * Random.FRandRange(-1.f, 1.f);
	if (Sound == ELyd::Exp)
	{
		ExpStep = Now - Last < ExpMemory ? FMath::Min<int32>(ExpStep + 1, UE_ARRAY_COUNT(ExpScale) - 1) : 0;
		Out.Pitch = FMath::Pow(2.f, ExpScale[ExpStep] / 12.f);
	}
	else if (Sound == ELyd::NearMiss)
	{
		Out.Volume = Rule.Volume;
		Out.Pitch = FMath::Pow(2.f, ExpScale[FMath::Min<int32>(Events, UE_ARRAY_COUNT(ExpScale)) - 1] / 12.f);
	}
	Last = Now;
	Voices.Add({ Sound, Now + Length / Out.Pitch });
	return true;
}

namespace
{
	constexpr int32 LastElement = static_cast<int32>(EHordeElement::Magnetism);
	static_assert(static_cast<int32>(ELyd::AttackMagnetism) - static_cast<int32>(ELyd::AttackFire) == LastElement
		&& static_cast<int32>(ELyd::TrailMagnetism) - static_cast<int32>(ELyd::TrailFire) == LastElement
		&& static_cast<int32>(ELyd::BurstMagnetism) - static_cast<int32>(ELyd::BurstFire) == LastElement, "En lyd per element, i samme rekkefoelge");

	/** Ink har bare treff og lydene til evnene sine. Resten laaner det fra Water, som ogsaa er vaatt. */
	EHordeElement WithSound(EHordeElement Element)
	{
		return static_cast<int32>(Element) > LastElement ? EHordeElement::Water : Element;
	}

	ELyd ForElement(ELyd Fire, EHordeElement Element)
	{
		return static_cast<ELyd>(static_cast<int32>(Fire) + static_cast<int32>(WithSound(Element)));
	}

	/** Evnens egen lyd, ellers den til elementet. */
	ELyd ForAbility(FName Ability, ELyd Fire, EHordeElement Element)
	{
		const ELyd Own = FLydRegler::FindAbility(Ability);
		return Own != ELyd::Count ? Own : ForElement(Fire, Element);
	}

	static_assert(static_cast<int32>(ELyd::HitInk) - static_cast<int32>(ELyd::HitWater) == static_cast<int32>(EHordeElement::Ink) - static_cast<int32>(EHordeElement::Water), "Et treff per element fra Water og utover, i samme rekkefoelge");

	ELyd HitFor(EHordeElement Element)
	{
		const int32 New = static_cast<int32>(Element) - static_cast<int32>(EHordeElement::Water);
		return New < 0 ? ELyd::Hit : static_cast<ELyd>(static_cast<int32>(ELyd::HitWater) + New);
	}

	void CompareRun(const FLydBilde& Before, const FLydBilde& Now, LydVakt::FEmit Emit)
	{
		if (Now.Casts != Before.Casts) { Emit(ForAbility(Now.Abilities[0], ELyd::AttackFire, Now.Element), 1); }
		if (Now.BasicDamage > Before.BasicDamage) { Emit(HitFor(Now.Element), 1); }
		if (Now.Kills > Before.Kills) { Emit(ELyd::EnemyDie, Now.Kills - Before.Kills); }
		if (Now.Waves > Before.Waves) { Emit(ELyd::Shockwave, Now.Waves - Before.Waves); }
		if (Now.Echoes > Before.Echoes) { Emit(ELyd::Echo, Now.Echoes - Before.Echoes); }
		if (Now.ScrapHits > Before.ScrapHits) { Emit(ELyd::Scrap, Now.ScrapHits - Before.ScrapHits); }
		if (Now.Burning > 0)
		{
			if (Before.Burning == 0) { Emit(ELyd::Wildfire, 1); }
			// Pausen i regelen starter teppet paa nytt foer det forrige er ferdig. Klokka staar naar runden er stoppet.
			if (Now.RunTime > Before.RunTime) { Emit(ELyd::MeadowFire, Now.Burning); }
		}
		if (Now.Health < Before.Health) { Emit(Now.Health > 0.f ? ELyd::PlayerHurt : ELyd::PlayerDeath, 1); }
		if (Now.Level > Before.Level) { Emit(ELyd::LevelUp, 1); }
		else if (Now.Exp > Before.Exp) { Emit(ELyd::Exp, 1); }
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			// Evner uten egen lyd: Q lyder som et spor og E som en puls, i elementet.
			if (Now.CooldownLeft[Slot] > Before.CooldownLeft[Slot]) { Emit(ForAbility(Now.Abilities[Slot + 1], Slot == 0 ? ELyd::TrailFire : ELyd::BurstFire, Now.Element), 1); }
		}
		if (Now.bBossWarning && !Before.bBossWarning) { Emit(ELyd::BossWarning, 1); }
		if (Now.Bosses < Before.Bosses) { Emit(ELyd::BossDown, 1); }
	}

	void CompareMenu(const FLydBilde& Before, const FLydBilde& Now, LydVakt::FEmit Emit)
	{
		if (Before.Side < 0 || Now.Side < 0) { return; }
		const EMenyside From = static_cast<EMenyside>(Before.Side);
		const EMenyside To = static_cast<EMenyside>(Now.Side);
		const bool bNewOffer = Now.OfferNumber != Before.OfferNumber;
		const ELyd Pick = Before.FusionCard != INDEX_NONE && Now.Picked == Before.FusionCard ? ELyd::FusionPick : ELyd::CardPick;
		if (To == EMenyside::Upgrade && Now.FusionCard != INDEX_NONE && (bNewOffer || From != To)) { Emit(ELyd::FusionOffer, 1); }
		if ((Now.bMaxed && !Before.bMaxed) || (Now.bRevealed && !Before.bRevealed))
		{
			Emit(ELyd::LevelUp, 1);
			if (Now.bMaxed) { Emit(Pick, 1); }
			return;
		}
		if (Now.Picks != Before.Picks)
		{
			Emit(Pick, 1);
			return;
		}
		// Nye kort uten at noe ble valgt. Etter Maxed kom lyden da kortet ble tatt.
		if (From == EMenyside::Upgrade && bNewOffer)
		{
			if (!Before.bMaxed) { Emit(ELyd::MenuMove, 1); }
			return;
		}
		if (From == To)
		{
			// Kortene har sin egen lyd naar de kommer.
			if (Now.Marked != Before.Marked || Now.Tab != Before.Tab || Now.Figure != Before.Figure || Now.Setting != Before.Setting) { Emit(ELyd::MenuMove, 1); }
			return;
		}
		if (To == EMenyside::Chest)
		{
			// Kisten er en stor beloenning, og faar samme fanfare som et nytt nivaa. Ligger Fusion i den, er den alt tatt.
			Emit(Now.bFusionInChest ? ELyd::FusionPick : ELyd::LevelUp, 1);
			return;
		}
		// Nytt nivaa, doeden og kamerareisen inn i runden er ikke noe spilleren trykket paa.
		if (To == EMenyside::Upgrade || To == EMenyside::Result || (From == EMenyside::Entering && To == EMenyside::Playing)) { return; }
		const bool bBack = (To == EMenyside::Main && From != EMenyside::Title) || To == EMenyside::Title
			|| (From == EMenyside::Paused && To == EMenyside::Playing) || (From == EMenyside::Settings && To == EMenyside::Paused);
		Emit(bBack ? ELyd::MenuBack : ELyd::MenuConfirm, 1);
	}
}

void LydVakt::Compare(const FLydBilde& Before, const FLydBilde& Now, FEmit Emit)
{
	CompareMenu(Before, Now, Emit);
	// En ny runde nullstiller alt, og det skal ikke hoeres ut som om noe skjedde.
	if (Before.bRun && Now.bRun && Now.RunTime >= Before.RunTime) { CompareRun(Before, Now, Emit); }
}

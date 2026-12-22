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
		{ TEXT("hit"), 4, 0.42f, 0.10f, 0.045f, 3 },
		{ TEXT("enemy_die"), 5, 0.42f, 0.07f, 0.05f, 5 },
		{ TEXT("shockwave"), 1, 0.55f, 0.05f, 0.12f, 2 },
		{ TEXT("player_hurt"), 3, 0.80f, 0.04f, 0.10f, 2, true },
		{ TEXT("player_death"), 1, 0.90f, 0.f, 1.0f, 1, true },
		{ TEXT("exp"), 1, 0.38f, 0.f, 0.045f, 4 },
		{ TEXT("level_up"), 1, 0.80f, 0.f, 0.3f, 2, true },
		{ TEXT("card_pick"), 1, 0.70f, 0.f, 0.1f, 2, true },
		{ TEXT("trail_fire"), 1, 0.75f, 0.03f, 0.2f, 2, true },
		{ TEXT("trail_sound"), 1, 0.75f, 0.f, 0.2f, 2, true },
		{ TEXT("trail_bloom"), 1, 0.75f, 0.f, 0.2f, 2, true },
		{ TEXT("burst_fire"), 1, 0.85f, 0.03f, 0.2f, 2, true },
		{ TEXT("burst_sound"), 1, 0.85f, 0.f, 0.2f, 2, true },
		{ TEXT("burst_bloom"), 1, 0.85f, 0.f, 0.2f, 2, true },
		{ TEXT("boss_warning"), 1, 0.90f, 0.f, 2.0f, 1, true },
		{ TEXT("boss_down"), 1, 0.95f, 0.f, 1.0f, 1, true },
		{ TEXT("menu_move"), 1, 0.60f, 0.f, 0.03f, 3, true },
		{ TEXT("menu_confirm"), 1, 0.70f, 0.f, 0.05f, 2, true },
		{ TEXT("menu_back"), 1, 0.70f, 0.f, 0.05f, 2, true },
	};
	static_assert(UE_ARRAY_COUNT(Rules) == static_cast<int32>(ELyd::Count), "En regel per lyd, i samme rekkefoelge");

	/** Femtonerekka i D-dur, saa stigende EXP alltid passer til resten. */
	constexpr int32 ExpScale[] = { 0, 2, 4, 7, 9, 12 };
	constexpr double LongAgo = -1000.0;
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
	Last = Now;
	Voices.Add({ Sound, Now + Length / Out.Pitch });
	return true;
}

namespace
{
	ELyd ForElement(ELyd Fire, EHordeElement Element)
	{
		// Lydene ligger i rekkefoelgen Fire, Sound, Bloom.
		const int32 Offset = Element == EHordeElement::Sound ? 1 : Element == EHordeElement::Bloom ? 2 : 0;
		return static_cast<ELyd>(static_cast<int32>(Fire) + Offset);
	}

	void CompareRun(const FLydBilde& Before, const FLydBilde& Now, LydVakt::FEmit Emit)
	{
		if (Now.Casts != Before.Casts) { Emit(ForElement(ELyd::AttackFire, Now.Element), 1); }
		if (Now.BasicDamage > Before.BasicDamage) { Emit(ELyd::Hit, 1); }
		if (Now.Kills > Before.Kills) { Emit(ELyd::EnemyDie, Now.Kills - Before.Kills); }
		// Sound har ingen annen effektskade enn sjokkboelgene.
		if (Now.Element == EHordeElement::Sound && Now.EffectDamage > Before.EffectDamage) { Emit(ELyd::Shockwave, 1); }
		if (Now.Health < Before.Health) { Emit(Now.Health > 0.f ? ELyd::PlayerHurt : ELyd::PlayerDeath, 1); }
		if (Now.Level > Before.Level) { Emit(ELyd::LevelUp, 1); }
		else if (Now.Exp > Before.Exp) { Emit(ELyd::Exp, 1); }
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			// Gjelder evnene til alle figurene: Q lyder som et spor og E som en puls, i elementet.
			if (Now.CooldownLeft[Slot] > Before.CooldownLeft[Slot]) { Emit(ForElement(Slot == 0 ? ELyd::TrailFire : ELyd::BurstFire, Now.Element), 1); }
		}
		if (Now.bBossWarning && !Before.bBossWarning) { Emit(ELyd::BossWarning, 1); }
		if (Now.Bosses < Before.Bosses) { Emit(ELyd::BossDown, 1); }
	}

	void CompareMenu(const FLydBilde& Before, const FLydBilde& Now, LydVakt::FEmit Emit)
	{
		if (Before.Side < 0 || Now.Side < 0) { return; }
		const EMenyside From = static_cast<EMenyside>(Before.Side);
		const EMenyside To = static_cast<EMenyside>(Now.Side);
		if ((Now.bMaxed && !Before.bMaxed) || (Now.bRevealed && !Before.bRevealed))
		{
			Emit(ELyd::LevelUp, 1);
			if (Now.bMaxed) { Emit(ELyd::CardPick, 1); }
			return;
		}
		if (From == EMenyside::Upgrade && Now.OfferNumber != Before.OfferNumber)
		{
			// Etter Maxed kom lyden da kortet ble tatt.
			if (!Before.bMaxed) { Emit(ELyd::CardPick, 1); }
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
			// Kisten er en stor beloenning, og faar samme fanfare som et nytt nivaa.
			Emit(ELyd::LevelUp, 1);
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

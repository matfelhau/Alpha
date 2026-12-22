#include "TalentSim.h"

int32 TalentRules::GetPrice(int32 Level)
{
	return Level >= 1 && Level < MaxLevel ? Prices[Level - 1] : 0;
}

float TalentRules::GetDamage(int32 Level)
{
	return 1.f + DamageStep * ((Level >= 2 ? 1 : 0) + (Level >= 4 ? 1 : 0));
}

bool TalentRules::IsReady(FName Figure, int32 Talent)
{
	// Nivaa 3 og 5 staar i TalentEffects. Legg til en figur her foerst naar alle tre virker der.
	static const FName Figures[] = { TEXT("aurora"), TEXT("lyric"), TEXT("juniper") };
	return Talent >= 0 && Talent < NumTalents && MakeArrayView(Figures).Contains(Figure);
}

int32 FTalentBook::GetLevel(FName Figure, int32 Talent) const
{
	const FTalentLevels* Found = Figures.Find(Figure);
	return Found && Found->Levels.IsValidIndex(Talent) ? FMath::Clamp(Found->Levels[Talent], 1, TalentRules::MaxLevel) : 1;
}

void FTalentBook::SetLevel(FName Figure, int32 Talent, int32 Level)
{
	if (Figure.IsNone() || Talent < 0 || Talent >= TalentRules::NumTalents) { return; }
	TArray<int32>& Levels = Figures.FindOrAdd(Figure).Levels;
	while (Levels.Num() < TalentRules::NumTalents) { Levels.Add(1); }
	Levels[Talent] = FMath::Clamp(Level, 1, TalentRules::MaxLevel);
}

ETalentAnswer FTalentBook::Check(FName Figure, int32 Talent, int32 Embers, bool bReady) const
{
	if (!bReady || Figure.IsNone() || Talent < 0 || Talent >= TalentRules::NumTalents) { return ETalentAnswer::NotMade; }
	const int32 Level = GetLevel(Figure, Talent);
	if (Level >= TalentRules::MaxLevel) { return ETalentAnswer::MaxLevel; }
	return Embers >= TalentRules::GetPrice(Level) ? ETalentAnswer::Ready : ETalentAnswer::NotEnough;
}

bool FTalentBook::Upgrade(FName Figure, int32 Talent, int32& Embers, bool bReady)
{
	if (Check(Figure, Talent, Embers, bReady) != ETalentAnswer::Ready) { return false; }
	const int32 Level = GetLevel(Figure, Talent);
	Embers -= TalentRules::GetPrice(Level);
	SetLevel(Figure, Talent, Level + 1);
	return true;
}

void FTalentBook::Limit()
{
	Figures.Remove(NAME_None);
	for (TPair<FName, FTalentLevels>& Entry : Figures)
	{
		TArray<int32>& Levels = Entry.Value.Levels;
		if (Levels.Num() > TalentRules::NumTalents) { Levels.SetNum(TalentRules::NumTalents); }
		for (int32& Level : Levels) { Level = FMath::Clamp(Level, 1, TalentRules::MaxLevel); }
	}
}

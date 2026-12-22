#include "SummonSim.h"

#include "../Fiender/DangerSim.h"
#include "../HordeRoster.h"

FSummonPool FSummonPool::FromRoster(const UHordeRoster& Roster)
{
	FSummonPool Pool;
	const TArray<FHordeCharacter>& All = Roster.GetCharacters();
	// Den foerste er startfiguren, som alle har.
	for (int32 Index = 1; Index < All.Num(); ++Index)
	{
		if (All[Index].bReady && !All[Index].bUndecided) { Pool.Characters.Add(All[Index].Id); }
	}
	for (const FHordeWeapon& Weapon : Roster.GetWeapons())
	{
		if (Weapon.Rarity == 5 && !Weapon.SignatureOf.IsNone()) { Pool.Signatures.Add(Weapon.Id); }
		if (Weapon.Rarity == 4) { Pool.FourStars.Add(Weapon.Id); }
	}
	return Pool;
}

bool FSummonBook::Welcome()
{
	if (bWelcomed) { return false; }
	bWelcomed = true;
	FreePulls += SummonRules::WelcomePulls;
	return true;
}

FName FSummonBook::GetTarget(const FSummonPool& Pool, ESummonBanner Banner) const
{
	const FName Chosen = Banner == ESummonBanner::Characters ? ChosenCharacter : ChosenWeapon;
	const TArray<FName>& Targets = Pool.GetTargets(Banner);
	return Targets.Contains(Chosen) ? Chosen : Targets.Num() > 0 ? Targets[0] : NAME_None;
}

bool FSummonBook::SetTarget(const FSummonPool& Pool, ESummonBanner Banner, FName Target)
{
	if (!Pool.GetTargets(Banner).Contains(Target)) { return false; }
	(Banner == ESummonBanner::Characters ? ChosenCharacter : ChosenWeapon) = Target;
	bSavingForWeapon = Banner == ESummonBanner::Weapons;
	return true;
}

int32 FSummonBook::GetPrice(ESummonBanner Banner, int32 Count) const
{
	const int32 Free = Banner == ESummonBanner::Characters ? FMath::Min(FreePulls, Count) : 0;
	return (Count - Free) * SummonRules::Price;
}

bool FSummonBook::CanSummon(const FWallet& Wallet, const FSummonPool& Pool, ESummonBanner Banner, int32 Count) const
{
	return (Count == 1 || Count == 10) && Pool.CanDraw(Banner, GetTarget(Pool, Banner)) && Wallet.GetEarned() >= GetPrice(Banner, Count);
}

int32 FSummonBook::GetPullsToFive(ESummonBanner Banner) const
{
	return Banner == ESummonBanner::Characters ? SummonRules::CharacterFiveBy - CharactersWithoutFive : SummonRules::WeaponFiveBy - WeaponsWithoutFive;
}

int32 FSummonBook::GetPullsToFour(ESummonBanner Banner) const
{
	return FMath::Min(GetPullsToFive(Banner), SummonRules::FourBy - (Banner == ESummonBanner::Characters ? CharactersWithoutFour : WeaponsWithoutFour));
}

int32 FSummonBook::DrawStars(ESummonBanner Banner, FRandomStream& Random)
{
	const bool bCharacters = Banner == ESummonBanner::Characters;
	const float Five = bCharacters ? SummonRules::CharacterFive : SummonRules::WeaponFive;
	const float Four = bCharacters ? SummonRules::CharacterFour : SummonRules::WeaponFour;
	int32& WithoutFive = bCharacters ? CharactersWithoutFive : WeaponsWithoutFive;
	int32& WithoutFour = bCharacters ? CharactersWithoutFour : WeaponsWithoutFour;

	const float Roll = Random.FRand();
	int32 Stars = Roll < Five ? 5 : Roll < Five + Four ? 4 : 3;
	if (GetPullsToFive(Banner) <= 1) { Stars = 5; }
	else if (Stars < 4 && WithoutFour + 1 >= SummonRules::FourBy) { Stars = 4; }
	WithoutFive = Stars == 5 ? 0 : WithoutFive + 1;
	WithoutFour = Stars >= 4 ? 0 : WithoutFour + 1;
	return Stars;
}

void FSummonBook::Collect(FSummonResult& Result, FWallet& Wallet)
{
	if (Result.Prize == ESummonPrize::Boon)
	{
		++(Result.bVitality ? Wallet.VitalityBoons : Wallet.PowerBoons);
	}
	else if (Result.Prize != ESummonPrize::Shards)
	{
		int32& Copies = (Result.Prize == ESummonPrize::Character ? Characters : Weapons).FindOrAdd(Result.Id);
		Result.bNew = Copies == 0;
		if (Copies < SummonRules::MaxCopies) { ++Copies; }
		else { Result.Shards = Result.Stars == 5 ? SummonRules::ShardsForSpareFive : SummonRules::ShardsForSpareFour; }
	}
	Wallet.Shards += Result.Shards;
}

TArray<FSummonResult> FSummonBook::Summon(FWallet& Wallet, const FSummonPool& Pool, ESummonBanner Banner, int32 Count, FRandomStream& Random)
{
	TArray<FSummonResult> Results;
	if (!CanSummon(Wallet, Pool, Banner, Count)) { return Results; }
	const bool bCharacters = Banner == ESummonBanner::Characters;
	const FName Target = GetTarget(Pool, Banner);
	const float Boon = bCharacters ? SummonRules::CharacterBoon : SummonRules::WeaponBoon;
	const float Rest = 1.f - (bCharacters ? SummonRules::CharacterFive + SummonRules::CharacterFour : SummonRules::WeaponFive + SummonRules::WeaponFour);
	const int32 Price = GetPrice(Banner, Count);
	Wallet.Starlight -= Price;
	FreePulls -= Count - Price / SummonRules::Price;

	for (int32 Number = 0; Number < Count; ++Number)
	{
		FSummonResult& Result = Results.AddDefaulted_GetRef();
		Result.Stars = DrawStars(Banner, Random);
		if (Result.Stars == 5)
		{
			Result.Prize = bCharacters ? ESummonPrize::Character : ESummonPrize::Weapon;
			Result.Id = Target;
		}
		else if (Result.Stars == 4)
		{
			Result.Prize = ESummonPrize::Weapon;
			Result.Id = Pool.FourStars[Random.RandRange(0, Pool.FourStars.Num() - 1)];
		}
		else if (Random.FRand() * Rest < Boon)
		{
			Result.Prize = ESummonPrize::Boon;
			Result.bVitality = Random.RandRange(0, 1) == 1;
		}
		else { Result.Shards = SummonRules::ShardsPerPrize; }
		Collect(Result, Wallet);
		History.Insert(Result, 0);
	}
	Pulls += Count;
	History.SetNum(FMath::Min(History.Num(), SummonRules::MaxHistory));
	Wallet.Limit();
	return Results;
}

bool FSummonBook::Give(FWallet& Wallet, FName Character, FSummonResult& OutResult)
{
	if (Character.IsNone() || Gifts.Contains(Character)) { return false; }
	Gifts.Add(Character);
	OutResult = FSummonResult();
	OutResult.Prize = ESummonPrize::Character;
	OutResult.Stars = 5;
	OutResult.Id = Character;
	Collect(OutResult, Wallet);
	Wallet.Limit();
	return true;
}

int32 FSummonBook::GetAwakening(const TArray<FSummonResult>& Results, int32 Index) const
{
	const int32* Owned = Results.IsValidIndex(Index) ? Characters.Find(Results[Index].Id) : nullptr;
	int32 Number = Owned ? *Owned - 1 : 0;
	for (int32 Later = Index + 1; Owned && Later < Results.Num(); ++Later)
	{
		if (Results[Later].Id == Results[Index].Id && Results[Later].Shards == 0) { --Number; }
	}
	return FMath::Max(Number, 0);
}

bool FSummonBook::CanBuyFourStar(const FWallet& Wallet, const FSummonPool& Pool, FName Weapon) const
{
	return Pool.FourStars.Contains(Weapon) && !Weapons.Contains(Weapon) && Wallet.Shards >= SummonRules::ChosenWeaponShards;
}

bool FSummonBook::BuyFourStar(FWallet& Wallet, const FSummonPool& Pool, FName Weapon)
{
	if (!CanBuyFourStar(Wallet, Pool, Weapon)) { return false; }
	Wallet.Shards -= SummonRules::ChosenWeaponShards;
	Weapons.Add(Weapon, 1);
	return true;
}

int32 FSummonBook::GetTemper(FName Weapon) const
{
	const int32* Owned = Weapons.Find(Weapon);
	return Owned ? *Owned - 1 : 0;
}

bool FSummonBook::CanTemper(const FWallet& Wallet, FName Weapon) const
{
	const int32* Owned = Weapons.Find(Weapon);
	return Owned && *Owned < SummonRules::MaxCopies && Wallet.Shards >= SummonRules::TemperShards;
}

bool FSummonBook::Temper(FWallet& Wallet, FName Weapon)
{
	if (!CanTemper(Wallet, Weapon)) { return false; }
	Wallet.Shards -= SummonRules::TemperShards;
	++Weapons[Weapon];
	return true;
}

FSummonSaving FSummonBook::GetSaving(const FWallet& Wallet, const FSummonPool& Pool) const
{
	const ESummonBanner Banner = bSavingForWeapon ? ESummonBanner::Weapons : ESummonBanner::Characters;
	FSummonSaving Saving;
	Saving.Target = GetTarget(Pool, Banner);
	Saving.Starlight = Wallet.GetEarned();
	Saving.Goal = GetPrice(Banner, GetPullsToFive(Banner));
	const int32 RunReward = FWallet::GetReward(DangerRules::GetPaidSeconds(SummonRules::RunMinutes * 60.f));
	Saving.Runs = FMath::DivideAndRoundUp(FMath::Max(0, Saving.Goal - Saving.Starlight), RunReward);
	return Saving;
}

void FSummonBook::Limit()
{
	for (TMap<FName, int32>* Owned : { &Characters, &Weapons })
	{
		for (auto It = Owned->CreateIterator(); It; ++It)
		{
			if (It.Key().IsNone() || It.Value() <= 0) { It.RemoveCurrent(); }
			else { It.Value() = FMath::Min(It.Value(), SummonRules::MaxCopies); }
		}
	}
	CharactersWithoutFive = FMath::Clamp(CharactersWithoutFive, 0, SummonRules::CharacterFiveBy - 1);
	WeaponsWithoutFive = FMath::Clamp(WeaponsWithoutFive, 0, SummonRules::WeaponFiveBy - 1);
	CharactersWithoutFour = FMath::Clamp(CharactersWithoutFour, 0, SummonRules::FourBy - 1);
	WeaponsWithoutFour = FMath::Clamp(WeaponsWithoutFour, 0, SummonRules::FourBy - 1);
	FreePulls = FMath::Clamp(FreePulls, 0, SummonRules::WelcomePulls);
	Pulls = FMath::Max(Pulls, 0);
	History.SetNum(FMath::Min(History.Num(), SummonRules::MaxHistory));
}

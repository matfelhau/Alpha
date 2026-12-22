#include "StatSample.h"

#include "CardList.h"
#include "CardWorth.h"
#include "Math/RandomStream.h"
#include "RecordBook.h"

namespace
{
	struct FSampleFigure
	{
		const TCHAR* Id;
		EHordeElement Element;
		const TCHAR* Ability;
	};
}

FStatBook StatSample::Make()
{
	const FSampleFigure Figures[] = {
		{ TEXT("juniper"), EHordeElement::Bloom, TEXT("Reap") },
		{ TEXT("aurora"), EHordeElement::Fire, TEXT("RadiantArc") },
		{ TEXT("lyric"), EHordeElement::Fire, TEXT("PowerChord") } };
	constexpr int32 NumRuns = 42;
	FRandomStream Random(7);
	FStatBook Book;
	FDateTime Now(2026, 12, 1, 17, 30);
	for (int32 Index = 0; Index < NumRuns; ++Index)
	{
		const int32 Pick = Random.RandRange(0, 9);
		const FSampleFigure& Figure = Figures[Pick < 5 ? 0 : Pick < 8 ? 1 : 2];
		const float Skill = 0.35f + 0.65f * Index / NumRuns;
		FRunRecord Run;
		Run.Character = Figure.Id;
		// Lyric er ikke spilt med Sound her, saa samlingen har et kort som ikke er funnet.
		Run.Element = Figure.Element;
		Run.Seconds = Index == NumRuns - 3 ? 848.f : FMath::Lerp(90.f, 760.f, Skill * Random.FRandRange(0.55f, 1.f));
		const float Minutes = Run.Seconds / 60.f;
		Run.Kills = FMath::RoundToInt32(Minutes * Minutes * Random.FRandRange(24.f, 30.f));
		Run.Level = 2 + FMath::RoundToInt32(1.6f * Minutes);
		Run.bDied = Index % 14 != 5;
		if (Minutes > 8.f) { Run.Fights.Add({ EHordeKind::Bellwether, 48.f, true, 490.f }); }

		FRunTally& Tally = Run.Tally;
		const double Dealt = Run.Kills * Random.FRandRange(24.f, 30.f);
		Tally.Add(ERunSum::Damage, Dealt);
		const bool bAurora = Pick >= 5 && Pick < 8;
		Tally.Damage.Add(Figure.Ability, Dealt * (bAurora ? 0.52 : 0.8));
		Tally.Damage.Add(RecordRules::GetKey(Run.Element), Dealt * 0.2);
		if (bAurora)
		{
			Tally.Damage.Add(TEXT("Trail"), Dealt * 0.16);
			Tally.Damage.Add(TEXT("Burst"), Dealt * 0.12);
		}
		const double Way = Run.Seconds * Random.FRandRange(4.f, 5.4f);
		Tally.Add(ERunSum::Distance, Way);
		Tally.Add(ERunSum::Up, Way * 0.34);
		Tally.Add(ERunSum::Right, Way * 0.27);
		Tally.Add(ERunSum::Down, Way * 0.22);
		Tally.Add(ERunSum::Left, Way * 0.31);
		Tally.Add(ERunSum::StillSeconds, Run.Seconds * Random.FRandRange(0.02f, 0.09f));
		Tally.Add(ERunSum::KillsStanding, FMath::RoundToInt32(Run.Kills * 0.04f));
		Tally.Add(ERunSum::LowSeconds, Run.Seconds * Random.FRandRange(0.02f, 0.08f));
		Tally.Add(ERunSum::KillsLow, FMath::RoundToInt32(Run.Kills * 0.06f));
		Tally.Add(ERunSum::CloseCalls, Random.RandRange(0, 2));
		Tally.Add(ERunSum::BossSeconds, Minutes > 8.f ? 48.0 : 0.0);
		Tally.Add(ERunSum::KillsWithBoss, Minutes > 8.f ? FMath::RoundToInt32(Run.Kills * 0.12f) : 0);
		Tally.Add(ERunSum::KillsFirstMinute, Random.RandRange(28, 52));

		const EHordeKind Kinds[] = { EHordeKind::Gloamling, EHordeKind::Gloamling, EHordeKind::Gloamling, EHordeKind::Skitter, EHordeKind::Skitter, EHordeKind::Lancer, EHordeKind::Thornback, EHordeKind::Bellwether };
		const int32 Hits = 4 + Random.RandRange(0, FMath::RoundToInt32(Minutes));
		for (int32 Hit = 0; Hit < Hits; ++Hit)
		{
			Tally.LastHit = Kinds[Random.RandRange(0, Minutes > 8.f ? 7 : 6)];
			++Tally.HitsByKind[static_cast<int32>(Tally.LastHit)];
			Tally.Add(ERunSum::DamageTaken, Random.RandRange(8, 24));
		}
		Tally.Add(ERunSum::Hits, Hits);
		Tally.Add(ERunSum::Shots, Hits / 5);

		Tally.BiggestHit = { Random.FRandRange(120.f, 260.f) + 22.f * Minutes, static_cast<float>(Run.Seconds * Random.FRandRange(0.6f, 0.9f)) };
		Tally.Streak = { FMath::RoundToDouble(Run.Kills * 0.08), static_cast<float>(Run.Seconds * Random.FRandRange(0.7f, 0.95f)) };
		if (Tally.Get(ERunSum::CloseCalls) > 0.0) { Tally.Closest = { static_cast<double>(Random.RandRange(3, 20)), static_cast<float>(Run.Seconds * Random.FRandRange(0.3f, 0.6f)) }; }
		// En vei som svinger rundt i enga, med flest drap mot slutten.
		const float Turn = Random.FRandRange(0.f, UE_TWO_PI);
		for (float Time = 0.f; Time < Run.Seconds; Time += 4.f)
		{
			const float Along = Time / 60.f;
			const FVector2f Place(2600.f * FMath::Sin(0.9f * Along + Turn) + 700.f * FMath::Sin(3.1f * Along), 1500.f * Along - 900.f * FMath::Cos(1.7f * Along + Turn));
			Tally.Path.Update(Time, Place, FMath::RoundToInt32(Run.Kills * FMath::Square(Time / Run.Seconds)));
		}
		if (Minutes > 8.f) { Tally.Chests.Add(500.f); }

		TMap<EHordeUpgrade, int32> Levels;
		for (int32 Choice = 1; Choice < Run.Level; ++Choice)
		{
			FName Offered[3];
			EHordeUpgrade Shown[3];
			for (int32 Slot = 0; Slot < 3; ++Slot)
			{
				Shown[Slot] = static_cast<EHordeUpgrade>((Random.RandRange(0, 1) + Choice + 2 * Slot) % 7);
				Offered[Slot] = CardList::GetKey(Shown[Slot], Run.Element);
				++Tally.Cards.FindOrAdd(Offered[Slot]).Offered;
			}
			// Kortene foerst i listen velges oftest.
			int32 Slot = Random.RandRange(0, 2);
			for (int32 Other = 0; Other < 3; ++Other)
			{
				if (Shown[Other] < Shown[Slot] && Random.FRand() < 0.6f) { Slot = Other; }
			}
			const int32 Stars = Random.FRand() < 0.08f ? 5 : Random.FRand() < 0.25f ? 4 : 3;
			FRunCard& Card = Tally.Cards.FindOrAdd(Offered[Slot]);
			++Card.Picked;
			Card.BestStars = FMath::Max(Card.BestStars, Stars);
			int32& Level = Levels.FindOrAdd(Shown[Slot]);
			Level = FMath::Min(UpgradeRules::MaxLevel, Level + Stars - 2);
			Card.Level = Level;
			Tally.Add(ERunSum::Choices, 1.0);
			Tally.Add(ERunSum::ChoiceSeconds, Random.FRandRange(1.2f, 5.f));
			Tally.Add(ERunSum::Stars, Stars);
			Tally.Add(ERunSum::FiveStars, Stars == 5 ? 1.0 : 0.0);
			Tally.Add(static_cast<ERunSum>(static_cast<int32>(ERunSum::PickedLeft) + Slot), 1.0);
		}
		// Kortene var paa det nivaaet bare i den siste delen av runden.
		for (const TPair<EHordeUpgrade, int32>& Entry : Levels) { Tally.CardDamage.Add(CardList::GetKey(Entry.Key, Run.Element), 0.7 * Dealt * FCardWorth::GetPart(Entry.Key, Entry.Value) * (Entry.Key == EHordeUpgrade::Potency ? 0.2 : 1.0)); }
		const double Shares[] = { 0.58, 0.31, 0.11 };
		for (int32 Mate = 0; Mate < 3; ++Mate)
		{
			const FSampleFigure& Member = Figures[(static_cast<int32>(&Figure - Figures) + Mate) % 3];
			FRunMate& Helper = Tally.Team.AddDefaulted_GetRef();
			Helper.Character = Member.Id;
			Helper.Element = RecordRules::GetKey(Mate == 0 ? Run.Element : Member.Element);
			Helper.Damage = Dealt * Shares[Mate];
		}
		TeamShare::GiveFlowers(Tally.Team, FMath::RoundToInt32(Run.Kills * 0.3f), false);
		// Ett kort per runde av de to som bare kommer en gang.
		const FName Rare = bAurora && Minutes > 5.f ? CardList::GetKey(FCardId{ EHordeUpgrade::Count, EHordeElement::Sound, ECardType::SecondElement }) : Pick < 5 && Minutes > 7.f ? CardList::GetKey(FCardId{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::WildGarden }) : FName();
		if (!Rare.IsNone())
		{
			FRunCard& Card = Tally.Cards.FindOrAdd(Rare);
			Card.Offered = Card.Picked = 1;
			Card.BestStars = 5;
		}
		Tally.Add(ERunSum::Flowers, Pick < 5 ? FMath::RoundToInt32(Run.Kills * 0.3f) : 0);
		Tally.Reach(ERunPeak::Bosses, Run.Fights.Num());
		Tally.Reach(ERunPeak::Damage, Dealt);
		Tally.Reach(ERunPeak::Distance, Way);
		Tally.Reach(ERunPeak::MinuteKills, FMath::RoundToInt32(Run.Kills / FMath::Max(1.f, Minutes) * 1.8f));
		Tally.Reach(ERunPeak::SecondDamage, Dealt / Run.Seconds * 4.5);
		Tally.Reach(ERunPeak::MostAlive, FMath::Min(1200, FMath::RoundToInt32(Minutes * 95.f)));
		Tally.Reach(ERunPeak::UnhurtSeconds, Run.Seconds * Random.FRandRange(0.15f, 0.35f));
		Tally.Reach(ERunPeak::StillSeconds, Random.FRandRange(1.f, 9.f));
		Tally.Reach(ERunPeak::Farthest, Way * 0.11);
		Tally.Reach(ERunPeak::Hits, Hits);
		Tally.Reach(ERunPeak::Stars, Tally.Get(ERunSum::Stars));
		Tally.Reach(ERunPeak::Cards, Tally.Get(ERunSum::Choices));
		if (Tally.Get(ERunSum::CloseCalls) > 0.0) { Tally.Reach(ERunPeak::LowestHealth, Random.RandRange(3, 24)); }
		if (Run.bDied) { Tally.Reach(ERunPeak::ShortestRun, Run.Seconds); }
		Book.Add(Run, Now);
		// Fra en til tre runder hver kveld, og litt lenger ut paa kvelden for hver av dem.
		Now = Index % 2 == 1 ? FDateTime(Now.GetYear(), Now.GetMonth(), Now.GetDay(), 17 + Random.RandRange(0, 4), Random.RandRange(0, 59)) + FTimespan::FromDays(1.0) : Now + FTimespan::FromMinutes(35.0);
	}
	return Book;
}

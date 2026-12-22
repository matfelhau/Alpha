#include "StatVisning.h"

#include "../GameText.h"
#include "../Records/CardList.h"
#include "../Records/RecordBook.h"
#include "../Records/StatBook.h"
#include "../Upgrades/HordeUpgrades.h"
#include "KortVisning.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RekordVisning.h"
#include "RundeVisning.h"

namespace Txt = GameText::Stat;
using Statistikktekst::Length;
using Statistikktekst::Number;
using Statistikktekst::Way;

namespace
{
	constexpr const TCHAR* Days[] = { TEXT("Monday"), TEXT("Tuesday"), TEXT("Wednesday"), TEXT("Thursday"), TEXT("Friday"), TEXT("Saturday"), TEXT("Sunday") };

	double Per(double Amount, double Count) { return Count > 0.0 ? Amount / Count : 0.0; }

	/** En desimal under 10. */
	FString Average(double Value) { return Value < 9.95 ? FString::Printf(TEXT("%.1f"), Value) : Number(Value); }

	/** En strek foer den er sammenliknet med de andre. */
	struct FBar
	{
		FString Name;
		double Value = 0.0;
		FLinearColor Tint = MenyStil::Gold();
	};

	/** Bare tall som har skjedd, faar en rad. */
	void AddFact(FStatDel& Part, const TCHAR* Name, double Value, const FString& Shown)
	{
		if (Value <= 0.0) { return; }
		FStatRad& Row = Part.Rows.AddDefaulted_GetRef();
		Row.Name = Name;
		Row.Value = Shown;
	}

	FStatDel MakeFacts(const TCHAR* Title)
	{
		FStatDel Part;
		Part.Title = Title;
		return Part;
	}

	/** De stoerste, mot den aller stoerste. bSort = false beholder rekkefoelgen. */
	FStatDel MakeBars(const TCHAR* Title, TArray<FBar> Bars, TFunctionRef<FString(double)> Show, bool bSort = true)
	{
		FStatDel Part;
		Part.Kind = EStatDel::Bars;
		Part.Title = Title;
		Bars.RemoveAll([](const FBar& Bar) { return Bar.Value <= 0.0 || Bar.Name.IsEmpty(); });
		if (bSort) { Bars.StableSort([](const FBar& A, const FBar& B) { return A.Value > B.Value; }); }
		double Most = 0.0;
		for (const FBar& Bar : Bars) { Most = FMath::Max(Most, Bar.Value); }
		for (int32 Index = 0; Index < FMath::Min(Bars.Num(), FStatVisning::MaxBars); ++Index)
		{
			FStatRad& Row = Part.Rows.AddDefaulted_GetRef();
			Row.Name = Bars[Index].Name;
			Row.Value = Show(Bars[Index].Value);
			Row.Share = static_cast<float>(Bars[Index].Value / Most);
			Row.Tint = Bars[Index].Tint;
		}
		return Part;
	}

	/** Andelen av summen, i prosent. */
	FStatDel MakeShares(const TCHAR* Title, const TArray<FBar>& Bars, bool bSort = true)
	{
		double Sum = 0.0;
		for (const FBar& Bar : Bars) { Sum += FMath::Max(0.0, Bar.Value); }
		return MakeBars(Title, Bars, [Sum](double Value) { return GameText::Percent(FMath::RoundToInt32(100.0 * Per(Value, Sum))); }, bSort);
	}

	/** De siste rundene, med den beste verdien skrevet over. */
	FStatDel MakeColumns(const TCHAR* Title, const TArray<FPastRun>& Past, TFunctionRef<float(const FPastRun&)> Read, TFunctionRef<FString(double)> Show)
	{
		FStatDel Part;
		Part.Kind = EStatDel::Columns;
		Part.Title = Title;
		float Most = 0.f;
		for (int32 Index = FMath::Max(0, Past.Num() - FStatVisning::MaxColumns); Index < Past.Num(); ++Index)
		{
			Part.Values.Add(Read(Past[Index]));
			Most = FMath::Max(Most, Part.Values.Last());
		}
		Part.Top = Show(Most);
		return Part;
	}

	FLinearColor TintOf(FName Id)
	{
		const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
		return MenyFigurer::GetTint(Character ? Character->Element : EHordeElement::Fire);
	}

	/** Et angrep eller et element. */
	FBar MakeDamage(FName Key, double Amount)
	{
		FBar Bar;
		Bar.Value = Amount;
		for (int32 Index = 0; Index <= static_cast<int32>(EHordeElement::Ink); ++Index)
		{
			const EHordeElement Element = static_cast<EHordeElement>(Index);
			if (Key != RecordRules::GetKey(Element)) { continue; }
			Bar.Name = MenyFigurer::GetEffectName(Element);
			Bar.Tint = MenyFigurer::GetTint(Element);
			return Bar;
		}
		Bar.Name = Key == RecordRules::CombinedKey ? FString(Txt::CombinedElements) : Key == RecordRules::TeamKey ? FString(Txt::TeamHelpers) : MenyFigurer::GetAbilityName(Key);
		return Bar;
	}

	/** Fiendene i et sett med tall. En ukjent fiende heter Unknown. */
	TArray<FBar> MakeEnemies(const TMap<FName, int32>& Counts)
	{
		TArray<FBar> Bars;
		for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
		{
			const EHordeKind Kind = static_cast<EHordeKind>(Index);
			const int32* Count = Counts.Find(RecordRules::GetKey(Kind));
			if (Count) { Bars.Add({ Rekordtekst::GetName(Kind), static_cast<double>(*Count) }); }
		}
		const int32* Unknown = Counts.Find(TEXT("Unknown"));
		if (Unknown) { Bars.Add({ Txt::NoOne, static_cast<double>(*Unknown), MenyStil::Cream(0.6f) }); }
		return Bars;
	}

	FStatGruppe MakeOverview(const FStatBook& Stats, int32 ThisYear)
	{
		FStatGruppe Group;
		Group.Name = GameText::Overview;
		Group.Numbers = { { Number(Stats.Runs), GameText::Runs }, { Rekordtekst::Played(Stats.Seconds), GameText::Played }, { Number(Stats.Kills), GameText::Kills }, { Number(Stats.Days), Txt::DaysPlayed } };
		Group.Left.Add(MakeColumns(Txt::RunLength, Stats.Past, [](const FPastRun& Run) { return Run.Seconds; }, [](double Value) { return Length(Value); }));

		double Levels = 0.0;
		for (const FPastRun& Run : Stats.Past) { Levels += Run.Level; }
		FStatDel Short = MakeFacts(Txt::InShort);
		AddFact(Short, Txt::AverageRun, Stats.Seconds, Length(Per(Stats.Seconds, Stats.Runs)));
		AddFact(Short, Txt::KillsPerRun, Stats.Kills, Number(Per(Stats.Kills, Stats.Runs)));
		AddFact(Short, Txt::AverageLevel, Levels, Number(Per(Levels, Stats.Past.Num())));
		AddFact(Short, Txt::BestStreak, Stats.BestStreak, Number(Stats.BestStreak));
		AddFact(Short, Txt::LeftEarly, Stats.Abandoned, Number(Stats.Abandoned));
		Group.Left.Add(Short);

		FStatDel Latest = MakeFacts(Txt::LatestRuns);
		constexpr int32 NumLatest = 11;
		for (int32 Index = Stats.Past.Num() - 1; Index >= FMath::Max(0, Stats.Past.Num() - NumLatest); --Index)
		{
			const FPastRun& Run = Stats.Past[Index];
			FStatRad& Row = Latest.Rows.AddDefaulted_GetRef();
			Row.Name = Rekordtekst::Date(Run.When, ThisYear) + TEXT("   ") + Rekordtekst::GetCharacter(Run.Character);
			Row.Value = Txt::RunLine(Length(Run.Seconds), Number(Run.Kills));
		}
		Group.Right.Add(Latest);
		return Group;
	}

	FStatGruppe MakeCombat(const FStatBook& Stats, const FRecordBook& Records)
	{
		const double Damage = Stats.Get(ERunSum::Damage);
		FStatGruppe Group;
		Group.Name = Txt::Combat;
		Group.Numbers = { { Number(Damage), Txt::DamageDealt }, { Number(Stats.Kills), GameText::Kills }, { Number(Stats.GetPeak(ERunPeak::MinuteKills).Value), Txt::BestMinute }, { Number(Stats.GetPeak(ERunPeak::SecondDamage).Value), Txt::BestSecond } };

		TArray<FBar> Sources;
		for (const TPair<FName, double>& Entry : Stats.Damage) { Sources.Add(MakeDamage(Entry.Key, Entry.Value)); }
		Group.Left.Add(MakeShares(Txt::DamageFrom, Sources));
		Group.Left.Add(MakeColumns(Txt::PerMinuteLast, Stats.Past, [](const FPastRun& Run) { return static_cast<float>(Per(60.0 * Run.Kills, Run.Seconds)); }, [](double Value) { return Number(Value); }));

		TArray<FBar> Enemies;
		for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
		{
			const EHordeKind Kind = static_cast<EHordeKind>(Index);
			Enemies.Add({ Rekordtekst::GetName(Kind), static_cast<double>(Records.GetEnemy(Kind).Kills) });
		}
		Group.Right.Add(MakeBars(Txt::KillsByEnemy, Enemies, [](double Value) { return Number(Value); }));

		FStatDel Details = MakeFacts(Txt::Details);
		const double BestDamage = Stats.GetPeak(ERunPeak::Damage).Value;
		AddFact(Details, Txt::BestDamageRun, BestDamage, Number(BestDamage));
		AddFact(Details, Txt::FirstMinute, Stats.Get(ERunSum::KillsFirstMinute), Number(Per(Stats.Get(ERunSum::KillsFirstMinute), Stats.Runs)));
		AddFact(Details, Txt::BossKills, Stats.Get(ERunSum::KillsWithBoss), Number(Stats.Get(ERunSum::KillsWithBoss)));
		AddFact(Details, Txt::MostBosses, Stats.GetPeak(ERunPeak::Bosses).Value, Number(Stats.GetPeak(ERunPeak::Bosses).Value));
		AddFact(Details, Txt::BossTime, Stats.Get(ERunSum::BossSeconds), Length(Stats.Get(ERunSum::BossSeconds)));
		AddFact(Details, Txt::LowKills, Stats.Get(ERunSum::KillsLow), Number(Stats.Get(ERunSum::KillsLow)));
		Group.Right.Add(Details);
		return Group;
	}

	FStatGruppe MakeSurvival(const FStatBook& Stats)
	{
		const double Hits = Stats.Get(ERunSum::Hits);
		const double Taken = Stats.Get(ERunSum::DamageTaken);
		FStatGruppe Group;
		Group.Name = Txt::Survival;
		Group.Numbers = { { Number(Hits), Txt::HitsTaken }, { Number(Taken), Txt::DamageTaken }, { Number(Stats.Get(ERunSum::CloseCalls)), Txt::CloseCalls }, { Length(Stats.GetPeak(ERunPeak::UnhurtSeconds).Value), Txt::LongestUnhurt } };
		Group.Left.Add(MakeBars(Txt::WhoHit, MakeEnemies(Stats.HitsBy), [](double Value) { return Number(Value); }));
		Group.Right.Add(MakeBars(Txt::HowEnded, MakeEnemies(Stats.EndedBy), [](double Value) { return GameText::TimesCount(FMath::RoundToInt32(Value)); }));

		FStatDel Low = MakeFacts(Txt::CloseCalls);
		const double Lowest = Stats.GetPeak(ERunPeak::LowestHealth).Value;
		const double LowSeconds = Stats.Get(ERunSum::LowSeconds);
		AddFact(Low, Txt::ClosestCall, Lowest, GameText::Percent(FMath::Max(1, FMath::RoundToInt32(Lowest))));
		AddFact(Low, Txt::LowTime, LowSeconds, Length(LowSeconds));
		AddFact(Low, Txt::LowKills, Stats.Get(ERunSum::KillsLow), Number(Stats.Get(ERunSum::KillsLow)));
		AddFact(Low, Txt::LeftEarly, Stats.Abandoned, Number(Stats.Abandoned));
		Group.Left.Add(Low);

		FStatDel Details = MakeFacts(Txt::HitsTaken);
		AddFact(Details, Txt::HitsPerRun, Hits, Average(Per(Hits, Stats.Runs)));
		AddFact(Details, Txt::HitsPerMinute, Hits, Average(Per(60.0 * Hits, Stats.Seconds)));
		AddFact(Details, Txt::PerHit, Taken, Average(Per(Taken, Hits)));
		AddFact(Details, Txt::MostHits, Stats.GetPeak(ERunPeak::Hits).Value, Number(Stats.GetPeak(ERunPeak::Hits).Value));
		AddFact(Details, Txt::ShotsTaken, Stats.Get(ERunSum::Shots), Number(Stats.Get(ERunSum::Shots)));
		Group.Right.Add(Details);
		return Group;
	}

	FStatGruppe MakeCards(const FStatBook& Stats)
	{
		const double Choices = Stats.Get(ERunSum::Choices);
		// Auto Pick bruker ingen tid.
		const double ByHand = Stats.Get(ERunSum::PickedLeft) + Stats.Get(ERunSum::PickedMiddle) + Stats.Get(ERunSum::PickedRight);
		FStatGruppe Group;
		Group.Name = GameText::Cards;
		Group.Numbers = { { Number(Choices), Txt::CardsPicked }, { Number(Stats.Get(ERunSum::Stars)), Txt::StarsCollected }, { Number(Stats.Get(ERunSum::FiveStars)), Txt::FiveStarCards }, { Txt::ShortSeconds(Per(Stats.Get(ERunSum::ChoiceSeconds), ByHand)), Txt::PerChoice } };

		TArray<FBar> Picked;
		TArray<FBar> Rates;
		int32 Found = 0;
		for (const FCardId& Id : CardList::All())
		{
			const FCardRecord& Card = Stats.GetCard(CardList::GetKey(Id));
			Found += Card.IsFound() ? 1 : 0;
			const FString Name = Korttekst::Make(Id).Name;
			const FLinearColor Tint = Id.HasElement() ? MenyFigurer::GetTint(Id.Element) : MenyStil::Gold();
			Picked.Add({ Name, static_cast<double>(Card.Picked), Tint });
			// Noen faa tilbud sier ikke noe om hva spilleren liker.
			constexpr int32 Enough = 5;
			if (Card.Offered >= Enough) { Rates.Add({ Name, 100.0 * Card.Picked / Card.Offered, Tint }); }
		}
		Group.Left.Add(MakeBars(Txt::MostPicked, Picked, [](double Value) { return Number(Value); }));
		Group.Right.Add(MakeBars(Txt::PickRate, Rates, [](double Value) { return GameText::Percent(FMath::RoundToInt32(Value)); }));
		Group.Left.Add(MakeShares(Txt::WhichSide, { { Txt::SideLeft, Stats.Get(ERunSum::PickedLeft) }, { Txt::SideMiddle, Stats.Get(ERunSum::PickedMiddle) }, { Txt::SideRight, Stats.Get(ERunSum::PickedRight) } }, false));

		FStatDel Details = MakeFacts(Txt::Details);
		AddFact(Details, Txt::CardsFound, Found, Txt::FoundOf(Found, CardList::All().Num()));
		AddFact(Details, Txt::MostCards, Stats.GetPeak(ERunPeak::Cards).Value, Number(Stats.GetPeak(ERunPeak::Cards).Value));
		AddFact(Details, Txt::MostStars, Stats.GetPeak(ERunPeak::Stars).Value, Number(Stats.GetPeak(ERunPeak::Stars).Value));
		AddFact(Details, Txt::ChestCards, Stats.Get(ERunSum::Granted), Number(Stats.Get(ERunSum::Granted)));
		AddFact(Details, Txt::ChoosingTime, Stats.Get(ERunSum::ChoiceSeconds), Length(Stats.Get(ERunSum::ChoiceSeconds)));
		Group.Right.Add(Details);
		return Group;
	}

	FStatGruppe MakeCharacters(const FStatBook& Stats)
	{
		TArray<FBar> Times;
		TArray<FBar> Kills;
		TArray<FBar> Damages;
		TArray<FBar> Lengths;
		FString Favorite;
		double Most = 0.0;
		for (const TPair<FName, FCharacterStat>& Entry : Stats.Characters)
		{
			const FString Name = Rekordtekst::GetCharacter(Entry.Key);
			if (Name.IsEmpty()) { continue; }
			const FCharacterStat& Stat = Entry.Value;
			const FLinearColor Tint = TintOf(Entry.Key);
			Times.Add({ Name, Stat.Seconds, Tint });
			Kills.Add({ Name, Per(60.0 * Stat.Kills, Stat.Seconds), Tint });
			Damages.Add({ Name, Per(Stat.Damage, Stat.Runs), Tint });
			Lengths.Add({ Name, Per(Stat.Seconds, Stat.Runs), Tint });
			if (Stat.Seconds > Most)
			{
				Most = Stat.Seconds;
				Favorite = Name;
			}
		}
		FStatGruppe Group;
		Group.Name = GameText::Characters;
		Group.Numbers = { { Number(Times.Num()), Txt::CharactersPlayed }, { Favorite, Txt::Favorite } };
		Group.Left.Add(MakeBars(Txt::TimeByCharacter, Times, [](double Value) { return Length(Value); }));
		Group.Left.Add(MakeBars(Txt::LengthByCharacter, Lengths, [](double Value) { return Length(Value); }));
		Group.Right.Add(MakeBars(Txt::KillsByCharacter, Kills, [](double Value) { return Number(Value); }));
		Group.Right.Add(MakeBars(Txt::DamageByCharacter, Damages, [](double Value) { return Number(Value); }));
		return Group;
	}

	FStatGruppe MakeCuriosities(const FStatBook& Stats)
	{
		const double Distance = Stats.Get(ERunSum::Distance);
		FStatGruppe Group;
		Group.Name = Txt::Curiosities;
		Group.Numbers = { { Way(Distance), Txt::DistanceRun }, { Length(Stats.Get(ERunSum::StillSeconds)), Txt::StillTime }, { Number(Stats.GetPeak(ERunPeak::MostAlive).Value), Txt::MostAlive }, { Length(Stats.Get(ERunSum::ChoiceSeconds)), Txt::ChoosingTime } };

		FStatDel Week;
		Week.Kind = EStatDel::Week;
		Week.Title = Txt::WhenYouPlay;
		Week.Values = Stats.Hours;
		Group.Left.Add(Week);
		Group.Left.Add(MakeShares(Txt::WhereYouRun, { { Txt::Up, Stats.Get(ERunSum::Up) }, { Txt::SideRight, Stats.Get(ERunSum::Right) }, { Txt::Down, Stats.Get(ERunSum::Down) }, { Txt::SideLeft, Stats.Get(ERunSum::Left) } }, false));

		FStatDel Fun = MakeFacts(Txt::FunFacts);
		const double Marathons = Distance / 42195.0;
		const FString Busiest = Statistikktekst::GetBusiestHour(Stats.Hours);
		AddFact(Fun, Txt::Marathons, FMath::RoundToDouble(10.0 * Marathons), Average(Marathons));
		AddFact(Fun, Txt::LongestWay, Stats.GetPeak(ERunPeak::Distance).Value, Way(Stats.GetPeak(ERunPeak::Distance).Value));
		AddFact(Fun, Txt::Farthest, Stats.GetPeak(ERunPeak::Farthest).Value, Way(Stats.GetPeak(ERunPeak::Farthest).Value));
		AddFact(Fun, Txt::LongestStill, Stats.GetPeak(ERunPeak::StillSeconds).Value, Txt::ShortSeconds(Stats.GetPeak(ERunPeak::StillSeconds).Value));
		AddFact(Fun, Txt::Flowers, Stats.Get(ERunSum::Flowers), Number(Stats.Get(ERunSum::Flowers)));
		AddFact(Fun, Txt::StillKills, Stats.Get(ERunSum::KillsStanding), Number(Stats.Get(ERunSum::KillsStanding)));
		AddFact(Fun, Txt::ShortestRun, Stats.GetPeak(ERunPeak::ShortestRun).Value, Length(Stats.GetPeak(ERunPeak::ShortestRun).Value));
		AddFact(Fun, Txt::BusiestHour, Busiest.IsEmpty() ? 0.0 : 1.0, Busiest);
		AddFact(Fun, Txt::MostHits, Stats.GetPeak(ERunPeak::Hits).Value, Number(Stats.GetPeak(ERunPeak::Hits).Value));
		AddFact(Fun, Txt::BestStreak, Stats.BestStreak, Number(Stats.BestStreak));
		Group.Right.Add(Fun);
		return Group;
	}
}

FString Statistikktekst::Number(double Value)
{
	const double Held = FMath::IsFinite(Value) ? FMath::Max(0.0, Value) : 0.0;
	return Held < 1.0e7 ? RundeTekst::Grouped(FMath::RoundToInt32(Held)) : Txt::Millions(Held / 1.0e6);
}

FString Statistikktekst::Way(double Meters)
{
	return Meters < 1000.0 ? GameText::Meters(FMath::RoundToInt32(FMath::Max(0.0, Meters))) : Txt::Kilometers(Meters / 1000.0);
}

FString Statistikktekst::Length(double Seconds)
{
	return Seconds < 3600.0 ? RundeTekst::Countdown(FMath::FloorToInt32(FMath::Max(0.0, Seconds))) : Rekordtekst::Played(Seconds);
}

FString Statistikktekst::GetBusiestHour(const TArray<float>& Hours)
{
	if (Hours.Num() != StatRules::NumHours) { return FString(); }
	int32 Best = 0;
	for (int32 Index = 1; Index < Hours.Num(); ++Index) { Best = Hours[Index] > Hours[Best] ? Index : Best; }
	return Hours[Best] > 0.f ? FString::Printf(TEXT("%s %02d:00"), Days[Best / 24], Best % 24) : FString();
}

FStatVisning FStatVisning::Read(const FStatBook& Stats, const FRecordBook& Records)
{
	FStatVisning View;
	const int32 ThisYear = FDateTime::Now().GetYear();
	View.bEmpty = Stats.Runs <= 0;
	if (Stats.First.GetTicks() > 0) { View.Since = Txt::Since(Rekordtekst::Date(Stats.First, ThisYear)); }
	View.Groups = { MakeOverview(Stats, ThisYear), MakeCombat(Stats, Records), MakeSurvival(Stats), MakeCards(Stats), MakeCharacters(Stats), MakeCuriosities(Stats) };
	for (FStatGruppe& Group : View.Groups)
	{
		for (TArray<FStatDel>* Side : { &Group.Left, &Group.Right }) { Side->RemoveAll([](const FStatDel& Part) { return Part.IsEmpty(); }); }
	}
	return View;
}

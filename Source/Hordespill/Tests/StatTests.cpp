#include "../Meny/KortSide.h"
#include "../Meny/KortVisning.h"
#include "../Meny/MenyActor.h"
#include "../Meny/StatVisning.h"
#include "../Records/CardList.h"
#include "../Records/RecordBook.h"
#include "../Records/RunCounter.h"
#include "../Records/StatBook.h"
#include "../Records/StatSample.h"
#include "../Records/StatSaveGame.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#include <limits>

#if WITH_DEV_AUTOMATION_TESTS

namespace StatTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FRunMoment At(float Time, int32 Kills, float Forward, float Health = 100.f, bool bBoss = false)
	{
		FRunMoment Now;
		Now.Time = Time;
		Now.Kills = Kills;
		Now.Alive = 2 * Kills;
		Now.Damage = 10.0 * Kills;
		Now.Place = FVector2f(100.f * Forward, 0.f);
		Now.Health = Health;
		Now.MaxHealth = 100.f;
		Now.bBoss = bBoss;
		return Now;
	}

	/** En runde der spilleren valgte Power og bare fikk vist Reach. */
	FRunRecord Make(const TCHAR* Character, float Seconds)
	{
		FRunCounter Counter;
		const FName Offered[] = { TEXT("Power"), TEXT("Reach"), TEXT("Tempo") };
		Counter.AddOffer(Offered);
		Counter.AddPick(TEXT("Power"), 0, 4, 2.0);
		Counter.Update(At(0.f, 0, 0.f));
		Counter.Update(At(Seconds, 50, Seconds));
		Counter.AddHit(EHordeKind::Lancer, 12.f, false);
		FRunRecord Run;
		Run.Character = Character;
		Run.Seconds = Seconds;
		Run.Kills = 50;
		Run.Level = 2;
		Run.bDied = true;
		Run.Tally = Counter.Finish({ { TEXT("Power"), 2 } }, true);
		return Run;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatCounterTest, "Hordespill.Statistikk.TellerRunden", StatTest::Flags)
bool FStatCounterTest::RunTest(const FString&)
{
	using namespace StatTest;
	FRunCounter Counter;
	Counter.Update(At(0.f, 0, 0.f));
	Counter.Update(At(1.f, 10, 5.f));
	// Staar stille i to sekunder.
	Counter.Update(At(2.f, 14, 5.f));
	Counter.Update(At(3.f, 20, 5.f, 100.f, true));
	Counter.AddHit(EHordeKind::Skitter, 80.f, true);
	Counter.Update(At(4.f, 25, 2.f, 20.f));
	Counter.Update(At(5.f, 26, 2.5f, 10.f));
	Counter.Update(At(6.f, 26, 4.f, 60.f));
	const FRunTally Tally = Counter.Finish({}, false);
	TestEqual(TEXT("Veien er fram og tilbake"), Tally.Get(ERunSum::Distance), 10.0, 0.001);
	TestTrue(TEXT("Hver vei for seg"), FMath::IsNearlyEqual(Tally.Get(ERunSum::Up), 7.0, 0.001) && FMath::IsNearlyEqual(Tally.Get(ERunSum::Down), 3.0, 0.001));
	TestEqual(TEXT("Lengst fra start"), Tally.Get(ERunPeak::Farthest), 5.0, 0.001);
	TestTrue(TEXT("Stille"), Tally.Get(ERunSum::StillSeconds) == 2.0 && Tally.Get(ERunSum::KillsStanding) == 10.0 && Tally.Get(ERunPeak::StillSeconds) == 2.0);
	TestTrue(TEXT("Lite liv"), Tally.Get(ERunSum::LowSeconds) == 2.0 && Tally.Get(ERunSum::KillsLow) == 6.0);
	TestTrue(TEXT("Kom seg unna, og det laveste er husket"), Tally.Get(ERunSum::CloseCalls) == 1.0 && FMath::IsNearlyEqual(Tally.Get(ERunPeak::LowestHealth), 10.0, 0.001));
	TestTrue(TEXT("Med boss"), Tally.Get(ERunSum::BossSeconds) == 1.0 && Tally.Get(ERunSum::KillsWithBoss) == 6.0);
	TestTrue(TEXT("Treffet"), Tally.Get(ERunSum::Hits) == 1.0 && Tally.Get(ERunSum::Shots) == 1.0 && Tally.Get(ERunSum::DamageTaken) == 80.0 && Tally.HitsByKind[static_cast<int32>(EHordeKind::Skitter)] == 1 && Tally.LastHit == EHordeKind::Skitter);
	TestTrue(TEXT("Det beste"), Tally.Get(ERunPeak::MinuteKills) == 26.0 && Tally.Get(ERunPeak::SecondDamage) == 100.0 && Tally.Get(ERunPeak::MostAlive) == 52.0);
	TestEqual(TEXT("Uten treff til det foerste"), Tally.Get(ERunPeak::UnhurtSeconds), 3.0);
	TestEqual(TEXT("En avbrutt runde er ikke den korteste"), Tally.Get(ERunPeak::ShortestRun), 0.0);
	Counter.Reset();
	TestEqual(TEXT("Ny runde"), Counter.Finish({}, false).Get(ERunSum::Distance), 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatOfferTest, "Hordespill.Statistikk.RerollOgAutoPick", StatTest::Flags)
bool FStatOfferTest::RunTest(const FString&)
{
	const FName Power(TEXT("Power")), Tempo(TEXT("Tempo")), Reach(TEXT("Reach")), Swift(TEXT("Swift"));
	FRunCounter Counter;
	Counter.AddOffer({ Power, Tempo, Reach });
	// Banish bytter ett kort, og de to andre ligger der fortsatt.
	Counter.AddOffer({ Power, Tempo, Swift });
	Counter.AddPick(Power, 0, 3, 4.0);
	Counter.AddOffer({ Power, Tempo, Swift });
	Counter.AddPick(Tempo, INDEX_NONE, 5, 900.0);
	const FRunTally Tally = Counter.Finish({}, true);
	TestEqual(TEXT("Et kort telles en gang i hvert valg"), Tally.Cards[Power].Offered, 2);
	TestEqual(TEXT("Kortet som ble fjernet, er ogsaa tilbudt"), Tally.Cards[Reach].Offered, 1);
	TestEqual(TEXT("Det nye kortet telles"), Tally.Cards[Swift].Offered, 2);
	TestEqual(TEXT("Auto Pick er ogsaa et valg"), Tally.Get(ERunSum::Choices), 2.0);
	TestEqual(TEXT("Men bruker ingen tid"), Tally.Get(ERunSum::ChoiceSeconds), 4.0);
	TestEqual(TEXT("Og har ingen side"), Tally.Get(ERunSum::PickedLeft), 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatKeyTest, "Hordespill.Statistikk.Noekler", StatTest::Flags)
bool FStatKeyTest::RunTest(const FString&)
{
	TSet<FName> Sums;
	for (int32 Index = 0; Index < RunStats::NumSums; ++Index) { Sums.Add(RunStats::GetKey(static_cast<ERunSum>(Index))); }
	TestTrue(TEXT("Hver sum har sin egen noekkel"), Sums.Num() == RunStats::NumSums && !Sums.Contains(NAME_None));
	TSet<FName> Peaks;
	for (int32 Index = 0; Index < RunStats::NumPeaks; ++Index) { Peaks.Add(RunStats::GetKey(static_cast<ERunPeak>(Index))); }
	TestTrue(TEXT("Hver rekord ogsaa"), Peaks.Num() == RunStats::NumPeaks && !Peaks.Contains(NAME_None));

	TSet<FName> Cards;
	int32 Seconds = 0;
	int32 Fusions = 0;
	int32 Specials = 0;
	for (const FCardId& Id : CardList::All())
	{
		Cards.Add(CardList::GetKey(Id));
		Seconds += Id.Type == ECardType::SecondElement ? 1 : 0;
		Fusions += Id.Type == ECardType::Fusion ? 1 : 0;
		Specials += Id.Type == ECardType::Special ? 1 : 0;
		TestFalse(TEXT("Alle kort har navn"), Korttekst::Make(Id).Name.IsEmpty());
	}
	TestTrue(TEXT("Hvert kort har sin egen noekkel"), Cards.Num() == CardList::All().Num() && !Cards.Contains(NAME_None));
	TestEqual(TEXT("Alle Fusion-kortene er med"), Fusions, FusionRules::GetRecipes().Num());
	TestEqual(TEXT("og alle spesialkortene"), Specials, SpecialRules::GetCards().Num());
	// Fire kan velges av en figur med Sound, og omvendt.
	TSet<EHordeElement> Choices(UHordeUpgrades::GetSecondChoices(EHordeElement::Sound));
	Choices.Append(UHordeUpgrades::GetSecondChoices(EHordeElement::Fire));
	TestEqual(TEXT("Alle elementene som kan bli nummer to, er med"), Seconds, Choices.Num());
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		TestTrue(TEXT("Alle kortene i runden er i samlingen"), Cards.Contains(CardList::GetKey(static_cast<EHordeUpgrade>(Index), EHordeElement::Fire)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatBookTest, "Hordespill.Statistikk.Summer", StatTest::Flags)
bool FStatBookTest::RunTest(const FString&)
{
	using namespace StatTest;
	const FDateTime Monday(2026, 12, 21, 20, 0);
	FStatBook Book;
	FRunRecord Short = Make(TEXT("aurora"), 1.f);
	TestFalse(TEXT("Et feiltrykk teller ikke"), Book.Add(Short, Monday));
	TestTrue(TEXT("Tomt"), Book.Runs == 0 && Book.Cards.Num() == 0);

	Book.Add(Make(TEXT("aurora"), 60.f), Monday);
	Book.Add(Make(TEXT("lyric"), 90.f), Monday + FTimespan::FromDays(1.0));
	TestTrue(TEXT("Summene"), Book.Runs == 2 && Book.Kills == 100 && Book.Seconds == 150.0 && Book.Get(ERunSum::Hits) == 2.0);
	const FPeakRecord& Way = Book.GetPeak(ERunPeak::Distance);
	TestTrue(TEXT("Rekorden vet hvem"), Way.Character == TEXT("lyric") && FMath::IsNearlyEqual(Way.Value, 90.0, 0.01));
	TestEqual(TEXT("Korteste runde er lavest"), Book.GetPeak(ERunPeak::ShortestRun).Value, 60.0);
	const FCardRecord& Power = Book.GetCard(TEXT("Power"));
	TestTrue(TEXT("Kortet er funnet"), Power.IsFound() && Power.Picked == 2 && Power.Offered == 2 && Power.BestStars == 4 && Power.BestLevel == 2 && Power.Runs == 2 && Power.LongestRun == 90.f && Power.With.Num() == 2 && Power.Found == Monday);
	const FCardRecord& Reach = Book.GetCard(TEXT("Reach"));
	TestTrue(TEXT("Vist er ikke funnet"), !Reach.IsFound() && Reach.Offered == 2);
	TestTrue(TEXT("Hvem som endte runden"), Book.EndedBy.FindRef(TEXT("Lancer")) == 2);
	TestTrue(TEXT("To dager paa rad"), Book.Days == 2 && Book.Streak == 2 && Book.BestStreak == 2);
	TestEqual(TEXT("Timen den startet, fra mandag"), Book.Hours[19], 60.f);

	Book.Add(Make(TEXT("aurora"), 60.f), Monday + FTimespan::FromDays(5.0));
	TestTrue(TEXT("Et opphold starter paa nytt"), Book.Days == 3 && Book.Streak == 1 && Book.BestStreak == 2);
	for (int32 Index = 0; Index < StatRules::MaxRuns; ++Index) { Book.Add(Make(TEXT("aurora"), 100.f + Index), Monday + FTimespan::FromDays(6.0)); }
	TestTrue(TEXT("Bare de siste rundene huskes"), Book.Past.Num() == StatRules::MaxRuns && Book.Past[0].Seconds == 100.f && Book.Runs == StatRules::MaxRuns + 3);
	TestTrue(TEXT("Med kortene"), Book.Past.Last().Cards.Num() == 1 && Book.Past.Last().Cards[0].Key == TEXT("Power") && Book.Past.Last().Cards[0].Level == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatSaveTest, "Hordespill.Statistikk.Lagring", StatTest::Flags)
bool FStatSaveTest::RunTest(const FString&)
{
	using namespace StatTest;
	// Egen fil, saa testen aldri roerer framgangen til spilleren.
	const FString Slot = TEXT("AutomationStatistics");
	auto Clean = [&Slot] { for (const FString& Name : { Slot, UStatSaveGame::GetBackup(Slot), UStatSaveGame::GetUnreadable(Slot) }) { UGameplayStatics::DeleteGameInSlot(Name, 0); } };
	Clean();
	FStatStore Store(Slot);
	TestEqual(TEXT("Uten fil er alt tomt"), Store.Read().Stats.Runs, 0);
	FRunHistory History;
	const FDateTime Now(2026, 12, 22, 20, 0);
	History.Stats.Add(Make(TEXT("aurora"), 60.f), Now);
	TestTrue(TEXT("Lagres"), Store.Write(History));
	FRunHistory Read = Store.Read();
	TestTrue(TEXT("Det samme kommer tilbake"), Read.Stats.Runs == 1 && Read.Stats.GetCard(TEXT("Power")).Picked == 1 && Read.Stats.GetPeak(ERunPeak::Distance).Character == TEXT("aurora") && Read.Stats.Past.Num() == 1 && Read.Stats.Hours.Num() == StatRules::NumHours && Read.Stats.LastDay == Now.GetDate());

	History.Stats.Sums.Add(RunStats::GetKey(ERunSum::Distance), std::numeric_limits<double>::infinity());
	History.Stats.Cards[TEXT("Power")].Picked = -5;
	History.Stats.Cards[TEXT("Power")].BestStars = 9;
	History.Stats.Hours.SetNum(3);
	Store.Write(History);
	Read = Store.Read();
	TestTrue(TEXT("Umulige tall holdes paa plass"), Read.Stats.Get(ERunSum::Distance) == 0.0 && Read.Stats.GetCard(TEXT("Power")).Picked == 0 && Read.Stats.GetCard(TEXT("Power")).BestStars == 5 && Read.Stats.Hours.Num() == 0);
	TestTrue(TEXT("og neste runde kan telles"), Read.Stats.Add(Make(TEXT("aurora"), 60.f), Now) && Read.Stats.Hours.Num() == StatRules::NumHours);
	Clean();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatCardViewTest, "Hordespill.Statistikk.Kortsamlingen", StatTest::Flags)
bool FStatCardViewTest::RunTest(const FString&)
{
	using namespace StatTest;
	FStatBook Book;
	const FKortsamling Empty = FKortsamling::Read(Book);
	TestTrue(TEXT("Alle kortene vises fra start, men ingen er funnet"), Empty.Cards.Num() == CardList::All().Num() && Empty.Found == 0);
	Book.Add(Make(TEXT("aurora"), 60.f), FDateTime(2026, 12, 22));
	const FKortsamling View = FKortsamling::Read(Book);
	TestEqual(TEXT("Ett funnet"), View.Found, 1);
	const FSamlekort* Power = View.Cards.FindByPredicate([](const FSamlekort& Card) { return Card.Key == TEXT("Power"); });
	const FSamlekort* Reach = View.Cards.FindByPredicate([](const FSamlekort& Card) { return Card.Key == TEXT("Reach"); });
	if (!TestTrue(TEXT("Begge er der"), Power && Reach)) { return false; }
	TestTrue(TEXT("Tallene"), Power->bFound && Power->Picked == 1 && Power->Rate == 100 && Power->Stars == 4 && Power->Effect.Num() == UpgradeRules::MaxLevel && Power->Effect.Last() == UpgradeRules::GetPercent(EHordeUpgrade::Power, UpgradeRules::MaxLevel) && Power->Facts.Num() > 0);
	TestTrue(TEXT("Navnet avsloeres ikke"), !Reach->bFound && Reach->Icon.IsNone() && Reach->Facts.Num() == 0 && Reach->Name != UHordeUpgrades::MakeCard(EHordeUpgrade::Reach, EHordeElement::Fire, 0).Name);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatGridTest, "Hordespill.Statistikk.FlytteIKortene", StatTest::Flags)
bool FStatGridTest::RunTest(const FString&)
{
	constexpr int32 Count = 3 * KortSide::Columns + 2;
	TestEqual(TEXT("Uten kort"), KortSide::Step(4, 0, 1, 0), 0);
	TestEqual(TEXT("Videre paa neste rad"), KortSide::Step(KortSide::Columns - 1, Count, 1, 0), KortSide::Columns);
	TestEqual(TEXT("Rundt fra det siste"), KortSide::Step(Count - 1, Count, 1, 0), 0);
	TestEqual(TEXT("Rundt fra det foerste"), KortSide::Step(0, Count, -1, 0), Count - 1);
	TestEqual(TEXT("Ned i samme kolonne"), KortSide::Step(1, Count, 0, 1), 1 + KortSide::Columns);
	TestEqual(TEXT("Fra bunnen til toppen"), KortSide::Step(Count - 1, Count, 0, 1), 1);
	TestEqual(TEXT("Opp i en kortere kolonne"), KortSide::Step(3, Count, 0, -1), 3 + 2 * KortSide::Columns);
	for (int32 Marked = 0; Marked < Count; ++Marked)
	{
		const int32 Row = Marked / KortSide::Columns - KortSide::GetFirstRow(Marked, Count);
		TestTrue(TEXT("Det markerte er synlig"), Row >= 0 && Row < KortSide::NumRows);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatViewTest, "Hordespill.Statistikk.Visning", StatTest::Flags)
bool FStatViewTest::RunTest(const FString&)
{
	const FStatVisning Empty = FStatVisning::Read(FStatBook(), FRecordBook());
	TestEqual(TEXT("Alle gruppene finnes foer foerste runde"), Empty.Groups.Num(), FStatVisning::NumGroups);
	const FStatBook Book = StatSample::Make();
	const FStatVisning View = FStatVisning::Read(Book, FRecordBook());
	TestEqual(TEXT("Like mange med tall"), View.Groups.Num(), FStatVisning::NumGroups);
	for (const FStatGruppe& Group : View.Groups)
	{
		TestFalse(TEXT("Alle har navn"), Group.Name.IsEmpty());
		for (const TArray<FStatDel>* Side : { &Group.Left, &Group.Right })
		{
			for (const FStatDel& Part : *Side)
			{
				for (const FStatRad& Row : Part.Rows) { TestTrue(TEXT("Strekene er innenfor"), Row.Share >= 0.f && Row.Share <= 1.f && !Row.Name.IsEmpty()); }
			}
		}
	}
	TestTrue(TEXT("Eksemplet viser begge slagene kort som bare kommer en gang"), Book.GetCard(TEXT("ElementSound")).IsFound() && Book.GetCard(TEXT("FusionWildGarden")).IsFound());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatFlowerTest, "Hordespill.Statistikk.Blomster", StatTest::Flags)
bool FStatFlowerTest::RunTest(const FString&)
{
	FRunRecord Run = StatTest::Make(TEXT("juniper"), 60.f);
	Run.Tally.Add(ERunSum::Flowers, 12.0);
	Run.Tally.Reach(ERunPeak::Bosses, 2.0);
	FStatBook Book;
	Book.Add(Run, FDateTime(2026, 12, 22));
	Run.Tally.Reach(ERunPeak::Bosses, 1.0);
	Book.Add(Run, FDateTime(2026, 12, 22));
	TestEqual(TEXT("Blomstene legges sammen"), Book.Get(ERunSum::Flowers), 24.0);
	TestEqual(TEXT("Flest ulike bosser i en runde"), Book.GetPeak(ERunPeak::Bosses).Value, 2.0);
	return true;
}

#endif

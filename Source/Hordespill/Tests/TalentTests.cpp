#include "../Meny/MenyFigurer.h"
#include "../Meny/TalentVisning.h"
#include "../Talents/TalentSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TalentTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FName Aurora(TEXT("aurora"));

	int32 FindFigure(FName Id) { return MenyFigurer::All().IndexOfByPredicate([Id](const FMenyFigur& Figure) { return Figure.Id == Id; }); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentReglerTest, "Hordespill.Talents.PrisOgSkade", TalentTest::Flags)
bool FTalentReglerTest::RunTest(const FString&)
{
	TestEqual(TEXT("Nivaa 1 er som foer"), TalentRules::GetDamage(1), 1.f);
	TestEqual(TEXT("Nivaa 2 gir 15 %"), TalentRules::GetDamage(2), 1.15f);
	TestEqual(TEXT("Nivaa 3 endrer evnen, ikke skaden"), TalentRules::GetDamage(3), 1.15f);
	TestEqual(TEXT("Nivaa 4 gir 15 % til"), TalentRules::GetDamage(4), 1.3f);
	TestEqual(TEXT("Nivaa 5 endrer evnen, ikke skaden"), TalentRules::GetDamage(5), 1.3f);
	for (int32 Level = 1; Level < TalentRules::MaxLevel; ++Level)
	{
		TestTrue(TEXT("Alle nivaaer koster noe"), TalentRules::GetPrice(Level) > 0);
		TestTrue(TEXT("Et nivaa gir enten skade eller en endring"), (TalentRules::GetDamage(Level + 1) > TalentRules::GetDamage(Level)) != TalentRules::ChangesAbility(Level + 1));
	}
	TestEqual(TEXT("Ingen pris paa hoeyeste nivaa"), TalentRules::GetPrice(TalentRules::MaxLevel), 0);
	TestEqual(TEXT("Ingen pris paa et ugyldig nivaa"), TalentRules::GetPrice(0), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentKjoepTest, "Hordespill.Talents.Oppgrader", TalentTest::Flags)
bool FTalentKjoepTest::RunTest(const FString&)
{
	using namespace TalentTest;
	FTalentBook Book;
	int32 Embers = TalentRules::GetPrice(1) - 1;
	TestTrue(TEXT("Mangler en"), Book.Check(Aurora, 1, Embers, true) == ETalentAnswer::NotEnough);
	TestFalse(TEXT("For lite"), Book.Upgrade(Aurora, 1, Embers, true));
	TestEqual(TEXT("Ingenting er trukket"), Embers, TalentRules::GetPrice(1) - 1);
	TestEqual(TEXT("Fortsatt nivaa 1"), Book.GetLevel(Aurora, 1), 1);

	Embers = 0;
	for (const int32 Price : TalentRules::Prices) { Embers += Price; }
	Embers += 7;
	TestFalse(TEXT("Det som ikke er laget, kan ikke kjoepes"), Book.Upgrade(Aurora, 1, Embers, false));
	for (int32 Level = 2; Level <= TalentRules::MaxLevel; ++Level)
	{
		TestTrue(TEXT("Oppgradert"), Book.Upgrade(Aurora, 1, Embers, true));
		TestEqual(TEXT("Ett nivaa om gangen"), Book.GetLevel(Aurora, 1), Level);
	}
	TestEqual(TEXT("Resten er igjen"), Embers, 7);
	Embers = 100000;
	TestTrue(TEXT("Hoeyeste nivaa"), Book.Check(Aurora, 1, Embers, true) == ETalentAnswer::MaxLevel);
	TestFalse(TEXT("Ikke forbi hoeyeste nivaa"), Book.Upgrade(Aurora, 1, Embers, true));
	TestEqual(TEXT("Ingenting trukket paa hoeyeste nivaa"), Embers, 100000);
	TestEqual(TEXT("De andre talentene er uroert"), Book.GetLevel(Aurora, 0), 1);
	TestEqual(TEXT("De andre figurene er uroert"), Book.GetLevel(TEXT("lyric"), 1), 1);
	TestFalse(TEXT("Plass som ikke finnes"), Book.Upgrade(Aurora, TalentRules::NumTalents, Embers, true));
	TestFalse(TEXT("Figur uten navn"), Book.Upgrade(NAME_None, 0, Embers, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentLimitTest, "Hordespill.Talents.OedelagteTall", TalentTest::Flags)
bool FTalentLimitTest::RunTest(const FString&)
{
	using namespace TalentTest;
	FTalentBook Book;
	Book.Figures.FindOrAdd(Aurora).Levels = { -4, 99, 3, 2 };
	Book.Figures.FindOrAdd(NAME_None).Levels = { 2 };
	TestEqual(TEXT("Leses trygt ogsaa foer opprydding"), Book.GetLevel(Aurora, 1), TalentRules::MaxLevel);
	Book.Limit();
	TestTrue(TEXT("Innenfor nivaaene"), Book.Figures[Aurora].Levels == TArray<int32>({ 1, TalentRules::MaxLevel, 3 }));
	TestEqual(TEXT("Figuren uten navn er borte"), Book.Figures.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentSideTest, "Hordespill.Talents.SidenLoverIkkeForMye", TalentTest::Flags)
bool FTalentSideTest::RunTest(const FString&)
{
	const FTalentBook Book;
	for (int32 Index = 0; Index < MenyFigurer::All().Num(); ++Index)
	{
		const FMenyFigur& Figure = MenyFigurer::All()[Index];
		if (Figure.bUndecided) { continue; }
		const TArray<FMenyEvne> Abilities = MenyFigurer::GetAbilities(nullptr, Index);
		for (int32 Talent = 0; Talent < Abilities.Num(); ++Talent)
		{
			const FTalentVisning View = FTalentVisning::Read(Figure.Id, Abilities, Book, 100000, Talent);
			if (!TestTrue(TEXT("Alle evnene har en rad"), View.Rows.IsValidIndex(Talent))) { return false; }
			const FTalentRad& Row = View.Rows[Talent];
			const bool bWorks = Abilities[Talent].bReady && TalentRules::IsReady(Figure.Id, Talent);
			TestEqual(Figure.Name + TEXT(": bare det som virker, kan kjoepes"), View.Answer == ETalentAnswer::Ready, bWorks);
			TestEqual(Figure.Name + TEXT(": nivaa 3 loves bare naar det virker"), !Row.LevelThree.IsEmpty(), bWorks);
			TestEqual(Figure.Name + TEXT(": prisen vises bare naar det virker"), View.Price > 0, bWorks);
			TestEqual(Figure.Name + TEXT(": merket for evner som ikke er laget"), Row.bAbility, Abilities[Talent].bReady);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentVisningTest, "Hordespill.Talents.SidenViserNivaaOgPris", TalentTest::Flags)
bool FTalentVisningTest::RunTest(const FString&)
{
	using namespace TalentTest;
	const int32 Figure = FindFigure(Aurora);
	if (!TestTrue(TEXT("Aurora finnes"), Figure != INDEX_NONE)) { return false; }
	const TArray<FMenyEvne> Abilities = MenyFigurer::GetAbilities(nullptr, Figure);
	FTalentBook Book;
	Book.SetLevel(Aurora, 1, 2);
	FTalentVisning View = FTalentVisning::Read(Aurora, Abilities, Book, 240, 1, true);
	TestEqual(TEXT("Tre talents"), View.Rows.Num(), TalentRules::NumTalents);
	TestTrue(TEXT("Embers vises"), View.HasPrices());
	TestEqual(TEXT("Nivaaet"), View.Rows[1].Level, 2);
	TestEqual(TEXT("Prisen for nivaa 3"), View.Price, TalentRules::GetPrice(2));
	TestTrue(TEXT("Kan oppgraderes"), View.Answer == ETalentAnswer::Ready);
	for (const FTalentRad& Row : View.Rows)
	{
		TestFalse(TEXT("Nivaa 3 har tekst"), Row.LevelThree.IsEmpty());
		TestFalse(TEXT("Nivaa 5 har tekst"), Row.LevelFive.IsEmpty());
	}
	View = FTalentVisning::Read(Aurora, Abilities, Book, 0, 99, true);
	TestEqual(TEXT("Markeringen holder seg paa siden"), View.Marked, TalentRules::NumTalents - 1);
	TestTrue(TEXT("For faa Embers"), View.Answer == ETalentAnswer::NotEnough);
	TestEqual(TEXT("Uten evner er siden tom"), FTalentVisning::Read(Aurora, {}, Book, 0, 0).Rows.Num(), 0);
	return true;
}

#endif

#include "../HordeRoster.h"
#include "../Meny/MenyFigurer.h"
#include "../Meny/MenyFlyt.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace MenyTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyInnTest, "Hordespill.Meny.FraTittelTilRunde", MenyTest::Flags)
bool FMenyInnTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	TestTrue(TEXT("Starter paa tittelen"), Flow.GetSide() == EMenyside::Title);
	TestTrue(TEXT("Tittelen starter ikke runden"), Flow.Confirm() == EMenyhandling::None);
	TestTrue(TEXT("Hovedmeny"), Flow.GetSide() == EMenyside::Main);
	TestTrue(TEXT("Play er markert"), Flow.Confirm() == EMenyhandling::EnterRun);
	TestTrue(TEXT("Paa vei inn"), Flow.GetSide() == EMenyside::Entering);
	TestTrue(TEXT("Esc avbryter ikke reisen"), Flow.Back() == EMenyhandling::None && Flow.GetSide() == EMenyside::Entering);
	Flow.FinishEntering();
	TestTrue(TEXT("I runden"), Flow.GetSide() == EMenyside::Playing);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyMarkeringTest, "Hordespill.Meny.Markering", MenyTest::Flags)
bool FMenyMarkeringTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.Move(1);
	TestEqual(TEXT("Tittelen har ingen liste"), Flow.GetMarked(), 0);
	Flow.Confirm();
	const TConstArrayView<EMenyvalg> Choices = FMenyFlyt::GetChoices(EMenyside::Main);
	Flow.Move(-1);
	TestTrue(TEXT("Opp fra toppen gaar til Quit"), Choices[Flow.GetMarked()] == EMenyvalg::Quit);
	for (int32 Step = 0; Step < 10; ++Step)
	{
		Flow.Move(Step < 5 ? 1 : -1);
		TestTrue(TEXT("Markerer aldri et valg som er av"), FMenyFlyt::IsEnabled(Choices[Flow.GetMarked()]));
	}
	const int32 Before = Flow.GetMarked();
	Flow.Mark(Choices.IndexOfByKey(EMenyvalg::Settings));
	Flow.Mark(99);
	TestEqual(TEXT("Musa kan ikke markere av eller utenfor"), Flow.GetMarked(), Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyTilbakeTest, "Hordespill.Meny.PauseDoedOgTilbake", MenyTest::Flags)
bool FMenyTilbakeTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.PlayerDied();
	TestTrue(TEXT("Ingen doed i menyen"), Flow.GetSide() == EMenyside::Title);
	Flow.Confirm();
	Flow.Choose(EMenyvalg::Characters);
	TestTrue(TEXT("Characters"), Flow.GetSide() == EMenyside::Characters);
	TestTrue(TEXT("Play finnes ikke der"), Flow.Choose(EMenyvalg::Play) == EMenyhandling::None);
	Flow.Back();
	TestTrue(TEXT("Tilbake med Characters markert"), Flow.GetSide() == EMenyside::Main && Flow.GetMarked() == 1);
	Flow.Choose(EMenyvalg::Play);
	Flow.FinishEntering();
	TestTrue(TEXT("Esc gir pause"), Flow.Back() == EMenyhandling::Pause && Flow.GetSide() == EMenyside::Paused);
	TestTrue(TEXT("Esc igjen fortsetter"), Flow.Back() == EMenyhandling::Resume && Flow.GetSide() == EMenyside::Playing);
	Flow.PlayerDied();
	TestTrue(TEXT("Resultat"), Flow.GetSide() == EMenyside::Result);
	TestTrue(TEXT("Esc hopper ikke over resultatet"), Flow.Back() == EMenyhandling::None);
	TestTrue(TEXT("Ny runde"), Flow.Choose(EMenyvalg::Restart) == EMenyhandling::RestartRun && Flow.GetSide() == EMenyside::Playing);
	Flow.PlayerDied();
	TestTrue(TEXT("Hovedmeny"), Flow.Choose(EMenyvalg::MainMenu) == EMenyhandling::LeaveRun && Flow.GetSide() == EMenyside::Main);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyFigurTest, "Hordespill.Meny.FigurerFraListen", MenyTest::Flags)
bool FMenyFigurTest::RunTest(const FString&)
{
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	const TArray<FHordeCharacter>& Characters = UHordeRoster::Get().GetCharacters();
	if (!TestEqual(TEXT("Alle figurene i listen vises"), Figures.Num(), Characters.Num())) { return false; }
	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		TestEqual(TEXT("Samme rekkefoelge"), Figures[Index].Id, Characters[Index].Id);
		TestEqual(TEXT("Bare spillbare figurer kan velges"), Figures[Index].bPlayable, UHordeRoster::IsPlayable(Characters[Index]));
		TestTrue(TEXT("Navn og tekst er fylt ut"), !Figures[Index].Name.IsEmpty() && !Figures[Index].Tagline.IsEmpty());
		TestTrue(TEXT("Ingen evner i listen mangler paa siden"), Figures[Index].Abilities.Num() >= Characters[Index].Abilities.Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyFaneTest, "Hordespill.Meny.Faner", MenyTest::Flags)
bool FMenyFaneTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.Confirm();
	Flow.ShowTab(EMenyfane::Talents);
	TestTrue(TEXT("Bare Characters har faner"), Flow.GetTab() == EMenyfane::Overview);
	Flow.Choose(EMenyvalg::Characters);
	TestTrue(TEXT("Starter paa Overview"), Flow.GetTab() == EMenyfane::Overview);
	Flow.MoveTab(-1);
	TestTrue(TEXT("Venstre fra den foerste gaar til den siste"), Flow.GetTab() == EMenyfane::Awakening);
	Flow.MoveTab(1);
	Flow.MoveTab(1);
	TestTrue(TEXT("Hoeyre gaar en om gangen"), Flow.GetTab() == EMenyfane::Weapon);
	Flow.MoveTab(0);
	TestTrue(TEXT("Null flytter ikke"), Flow.GetTab() == EMenyfane::Weapon);
	Flow.Back();
	Flow.Choose(EMenyvalg::Characters);
	TestTrue(TEXT("Overview igjen naar siden aapnes paa nytt"), Flow.GetTab() == EMenyfane::Overview);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyUtstyrTest, "Hordespill.Meny.ElementOgVaapen", MenyTest::Flags)
bool FMenyUtstyrTest::RunTest(const FString&)
{
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		TestTrue(TEXT("Elementet figuren har, er et av valgene"), MenyFigurer::GetElements(nullptr, Index).Contains(MenyFigurer::GetElement(nullptr, Index)));
		int32 Equipped = 0;
		for (const FMenyVaapen& Weapon : MenyFigurer::GetWeapons(nullptr, Index))
		{
			TestFalse(TEXT("Vaapenet har navn"), Weapon.Name.IsEmpty());
			Equipped += Weapon.bEquipped ? 1 : 0;
		}
		TestTrue(TEXT("Hoeyst ett vaapen i haanden"), Equipped <= 1);
		TestFalse(TEXT("Et ukjent vaapen kan ikke tas i bruk"), MenyFigurer::EquipWeapon(nullptr, Index, TEXT("finnes-ikke")));
	}
	TestFalse(TEXT("En ukjent figur faar ikke element"), MenyFigurer::SetElement(nullptr, Figures.Num(), EHordeElement::Fire));
	TestEqual(TEXT("En ukjent figur har ingen vaapen"), MenyFigurer::GetWeapons(nullptr, INDEX_NONE).Num(), 0);
	return true;
}

#endif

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyFigurTest, "Hordespill.Meny.Figurvalg", MenyTest::Flags)
bool FMenyFigurTest::RunTest(const FString&)
{
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	const int32 Before = MenyFigurer::GetSelected();
	TestTrue(TEXT("Den valgte figuren er spillbar"), Figures.IsValidIndex(Before) && Figures[Before].bPlayable);
	TestFalse(TEXT("Ugyldig figur"), MenyFigurer::Select(-1) || MenyFigurer::Select(Figures.Num()));
	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		TestEqual(TEXT("Bare spillbare figurer kan velges"), MenyFigurer::Select(Index), Figures[Index].bPlayable);
		TestTrue(TEXT("Alt som vises er fylt ut"), !Figures[Index].Name.IsEmpty() && !Figures[Index].Element.IsEmpty() && Figures[Index].Abilities.Num() > 0);
	}
	MenyFigurer::Select(Before);
	return true;
}

#endif

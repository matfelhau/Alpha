#include "../Meny/MenyFlyt.h"
#include "../Meny/MenyMelding.h"
#include "../Meny/HudLag.h"
#include "../Meny/RundeVisning.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace MeldingTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FMenySide MakePage(FName Id, const TArray<EMenyside>& In, int32 Order)
	{
		FMenySide Page;
		Page.Id = Id;
		Page.In = In;
		Page.Order = Order;
		return Page;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeldingValgTest, "Hordespill.Melding.SiderFaarValg", MeldingTest::Flags)
bool FMeldingValgTest::RunTest(const FString&)
{
	const int32 Before = FMenyFlyt::GetChoices(EMenyside::Main).Num();
	{
		const TMeldt<FMenySide> First(MeldingTest::MakePage(TEXT("test-a"), { EMenyside::Main, EMenyside::Paused }, 21));
		const TMeldt<FMenySide> Second(MeldingTest::MakePage(TEXT("test-b"), {}, 1));
		const TArray<EMenyvalg> Choices = FMenyFlyt::GetChoices(EMenyside::Main);
		TestEqual(TEXT("Ett nytt valg"), Choices.Num(), Before + 1);
		const int32 At = Choices.IndexOfByPredicate([](EMenyvalg Each) { const FMenySide* Found = MenyMelding::FindSide(Each); return Found && Found->Id == TEXT("test-a"); });
		if (!TestTrue(TEXT("Etter Characters"), At > Choices.Find(EMenyvalg::Characters))) { return false; }
		const EMenyvalg Mine = Choices[At];
		TestNull(TEXT("De faste er ikke meldt inn"), MenyMelding::FindSide(EMenyvalg::Play));

		FMenyFlyt Flow;
		TestTrue(TEXT("Ikke fra tittelen"), Flow.Open(TEXT("test-a")) == EMenyhandling::None && Flow.GetSide() == EMenyside::Title);
		Flow.Confirm();
		const int32 Main = Flow.GetNumber();
		Flow.Choose(Mine);
		const EMenyside Page = Flow.GetSide();
		TestTrue(TEXT("Siden er oppe foer runden"), Page == MenyMelding::GetSide(TEXT("test-a")).Get(EMenyside::Title) && Flow.IsBeforeRun() && !Flow.IsHoldingRun());
		TestTrue(TEXT("Den bygges"), Flow.GetNumber() != Main);
		const int32 Built = Flow.GetNumber();
		Flow.Open(TEXT("test-b"));
		TestEqual(TEXT("En side oppaa siden"), Flow.GetDepth(), 2);
		TestTrue(TEXT("Tilbake til den foerste, uten aa bygge den paa nytt"), Flow.Back() == EMenyhandling::None && Flow.GetSide() == Page && Flow.GetNumber() == Built);
		Flow.Back();
		TestTrue(TEXT("Tilbake med valget markert"), Flow.GetSide() == EMenyside::Main && FMenyFlyt::GetChoices(EMenyside::Main)[Flow.GetMarked()] == Mine);
		TestTrue(TEXT("Ukjent side"), Flow.Open(TEXT("finnes-ikke")) == EMenyhandling::None && Flow.GetSide() == EMenyside::Main);
	}
	TestEqual(TEXT("Borte naar den ikke er meldt inn lenger"), FMenyFlyt::GetChoices(EMenyside::Main).Num(), Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeldingRundeTest, "Hordespill.Melding.SiderIRunden", MeldingTest::Flags)
bool FMeldingRundeTest::RunTest(const FString&)
{
	const TMeldt<FMenySide> Meldt(MeldingTest::MakePage(TEXT("test-a"), { EMenyside::Paused }, 25));
	FMenyFlyt Flow;
	Flow.Confirm();
	Flow.StartRun();
	Flow.FinishEntering();
	TestTrue(TEXT("Midt i runden stopper den"), Flow.Open(TEXT("test-a")) == EMenyhandling::Pause && Flow.IsHoldingRun() && !Flow.IsBeforeRun());
	TestTrue(TEXT("Og gaar videre etterpaa"), Flow.Back() == EMenyhandling::Resume && Flow.GetSide() == EMenyside::Playing && !Flow.IsHoldingRun());
	Flow.Open(TEXT("test-a"));
	Flow.OfferUpgrade(3);
	TestTrue(TEXT("Kort venter til siden er lukket"), Flow.Back() == EMenyhandling::Pause && Flow.GetSide() == EMenyside::Upgrade);
	Flow.EndUpgrade();
	Flow.Back();
	Flow.Open(TEXT("test-a"));
	TestTrue(TEXT("Fra pausen staar runden"), Flow.IsHoldingRun());
	TestTrue(TEXT("Ingen ny runde herfra"), Flow.StartRun() == EMenyhandling::None);
	Flow.PlayerDied();
	TestTrue(TEXT("Doeden lukker siden"), Flow.GetSide() == EMenyside::Result && Flow.GetDepth() == 0);
	Flow.Open(TEXT("test-a"));
	TestTrue(TEXT("Resultatet ligger under"), Flow.GetRoot() == EMenyside::Result && !Flow.IsBeforeRun() && !Flow.IsHoldingRun());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeldingForlatTest, "Hordespill.Melding.SidenForlaterRunden", MeldingTest::Flags)
bool FMeldingForlatTest::RunTest(const FString&)
{
	const TMeldt<FMenySide> End(MeldingTest::MakePage(TEXT("test-slutt"), {}, 0));
	const TMeldt<FMenySide> Next(MeldingTest::MakePage(TEXT("test-neste"), {}, 0));
	FMenyFlyt Flow;
	TestTrue(TEXT("Ingenting aa forlate paa tittelen"), Flow.LeaveRun() == EMenyhandling::None && Flow.GetSide() == EMenyside::Title);
	Flow.Confirm();
	Flow.Open(TEXT("test-slutt"));
	TestTrue(TEXT("Eller i hovedmenyen"), Flow.LeaveRun(TEXT("test-neste")) == EMenyhandling::None && Flow.GetDepth() == 1);
	for (const EMenyside Root : { EMenyside::Playing, EMenyside::Paused, EMenyside::Result })
	{
		Flow.StartRun();
		TestTrue(TEXT("Ikke paa vei inn"), Flow.LeaveRun() == EMenyhandling::None && Flow.GetSide() == EMenyside::Entering);
		Flow.FinishEntering();
		// Et kort som ventet, skal ikke dukke opp i neste runde.
		if (Root == EMenyside::Paused) { Flow.Back(); Flow.OfferUpgrade(3); }
		if (Root == EMenyside::Result) { Flow.PlayerDied(); }
		Flow.Open(TEXT("test-slutt"));
		TestTrue(TEXT("Siden ligger over runden"), Flow.GetRoot() == Root);
		TestTrue(TEXT("Rett til neste side"), Flow.LeaveRun(TEXT("test-neste")) == EMenyhandling::LeaveRun && Flow.IsBeforeRun());
		TestTrue(TEXT("Med hovedmenyen under"), Flow.Back() == EMenyhandling::None && Flow.GetSide() == EMenyside::Main && Flow.GetDepth() == 0);
	}
	Flow.StartRun();
	Flow.FinishEntering();
	Flow.Back();
	TestTrue(TEXT("Kortet er glemt"), Flow.Back() == EMenyhandling::Resume && Flow.GetSide() == EMenyside::Playing);
	TestTrue(TEXT("Uten side er det hovedmenyen"), Flow.LeaveRun() == EMenyhandling::LeaveRun && Flow.GetSide() == EMenyside::Main && Flow.GetDepth() == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeldingPlayTest, "Hordespill.Melding.SidenFoerRunden", MeldingTest::Flags)
bool FMeldingPlayTest::RunTest(const FString&)
{
	// Er det alt en slik side i spillet, er det den som gjelder.
	if (MenyMelding::FindBeforeRun()) { return true; }
	FMenySide Page = MeldingTest::MakePage(TEXT("test-a"), {}, 0);
	Page.bBeforeRun = true;
	const TMeldt<FMenySide> Meldt(Page);
	FMenyFlyt Flow;
	Flow.Confirm();
	TestTrue(TEXT("Play aapner siden"), Flow.Choose(EMenyvalg::Play) == EMenyhandling::None && Flow.GetDepth() == 1);
	TestTrue(TEXT("Siden starter runden"), Flow.StartRun() == EMenyhandling::EnterRun && Flow.GetSide() == EMenyside::Entering);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeldingFaneTest, "Hordespill.Melding.Faner", MeldingTest::Flags)
bool FMeldingFaneTest::RunTest(const FString&)
{
	FMenyFane Tab;
	Tab.Id = TEXT("test-fane");
	Tab.Order = 11;
	const TMeldt<FMenyFane> Meldt(Tab);
	const TMeldt<FMenySide> Page(MeldingTest::MakePage(TEXT("test-a"), {}, 0));
	const TArray<EMenyfane> Tabs = FMenyFlyt::GetTabs();
	const EMenyfane Mine = MenyMelding::GetTab(TEXT("test-fane")).Get(EMenyfane::Overview);
	TestTrue(TEXT("Mellom Overview og Weapon"), Tabs.Find(Mine) == 1 && Tabs[0] == EMenyfane::Overview);
	FMenyFlyt Flow;
	Flow.Confirm();
	Flow.Choose(EMenyvalg::Characters);
	Flow.MoveTab(1);
	TestTrue(TEXT("Tastene gaar innom den"), Flow.GetTab() == Mine);
	Flow.Open(TEXT("test-a"));
	TestTrue(TEXT("Figuren vises fortsatt"), Flow.IsBrowsing());
	Flow.Back();
	TestTrue(TEXT("Samme fane etter en side"), Flow.GetSide() == EMenyside::Characters && Flow.GetTab() == Mine);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeldingLagTest, "Hordespill.Melding.LagIRunden", MeldingTest::Flags)
bool FMeldingLagTest::RunTest(const FString&)
{
	struct FTestLag : public IRundeLag
	{
		virtual void Draw(const RundeTegning::FPen&, const FRundeVisning&) const override {}
	};
	const FRundeLagListe Before = FRundeLagListe::Make();
	TArray<int32> Made;
	auto MakeLayer = [&Made](FName Id, int32 Order, bool bUnder)
	{
		FRundeLag Layer;
		Layer.Id = Id;
		Layer.Order = Order;
		Layer.bUnder = bUnder;
		Layer.bQuiet = bUnder;
		Layer.Make = [&Made, Order]() -> TSharedRef<IRundeLag> { Made.Add(Order); return MakeShared<FTestLag>(); };
		return Layer;
	};
	const TMeldt<FRundeLag> Late(MakeLayer(TEXT("test-sen"), 50, false));
	const TMeldt<FRundeLag> Early(MakeLayer(TEXT("test-tidlig"), 5, false));
	const TMeldt<FRundeLag> World(MakeLayer(TEXT("test-verden"), 20, true));
	const FRundeLagListe After = FRundeLagListe::Make();
	TestEqual(TEXT("To over"), After.Over.Num(), Before.Over.Num() + 2);
	TestEqual(TEXT("Ett under"), After.Under.Num(), Before.Under.Num() + 1);
	auto CountQuiet = [](const TArray<FRundeLagListe::FDel>& Parts) { int32 Found = 0; for (const FRundeLagListe::FDel& Part : Parts) { Found += Part.bQuiet ? 1 : 0; } return Found; };
	TestTrue(TEXT("Bare det ene toner ut i ro"), CountQuiet(After.Under) == CountQuiet(Before.Under) + 1 && CountQuiet(After.Over) == CountQuiet(Before.Over));
	TestTrue(TEXT("Lavest foerst"), Made == TArray<int32>({ 5, 20, 50 }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeldingRaderTest, "Hordespill.Melding.MangeValgFaarPlass", MeldingTest::Flags)
bool FMeldingRaderTest::RunTest(const FString&)
{
	TestEqual(TEXT("Ti valg er som foer"), MenyMelding::GetRowHeight(10), 64.f);
	TestEqual(TEXT("Uten valg er som foer"), MenyMelding::GetRowHeight(0), 64.f);
	for (int32 Choices = 11; Choices <= 16; ++Choices)
	{
		const float Row = MenyMelding::GetRowHeight(Choices);
		TestTrue(TEXT("Lavere, men til aa treffe med pekeren"), Row < 64.f && Row >= 40.f);
		TestTrue(TEXT("Hele listen har plass over bunnlinjen"), Choices * (Row + MenyMelding::RowGap) <= 736.f);
	}
	return true;
}

#endif

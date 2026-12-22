#include "Fiender/BossSim.h"
#include "Meny/Figursider/BondSim.h"
#include "Meny/Figursider/Elementside.h"
#include "Meny/Figursider/Evnefilm.h"
#include "Meny/Figursider/FigurHistorie.h"
#include "Meny/Figursider/FigurVending.h"
#include "Meny/Figursider/Filmside.h"
#include "Meny/Figursider/Historieside.h"
#include "Meny/Figursider/Hjelpevalg.h"
#include "Meny/Figursider/PoseSim.h"
#include "Meny/Figursider/Positurside.h"
#include "Meny/Figursider/Prepareside.h"
#include "Meny/Figursider/Samlingside.h"
#include "Meny/Figursider/Vaapenside.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace FigursideTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	TArray<FSidefigur> MakeFigures(int32 Count, int32 Owned)
	{
		TArray<FSidefigur> Figures;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FSidefigur& Figure = Figures.AddDefaulted_GetRef();
			Figure.Id = FName(*FString::Printf(TEXT("figur%d"), Index));
			Figure.Name = TEXT("Test Figur");
			Figure.bOwned = Index < Owned;
		}
		return Figures;
	}

	FSidefelt Find(const FFigurside& Page, int32 Action, int32 Index)
	{
		for (const FSidefelt& Field : Page.GetFields()) { if (Field.Is(Action, Index)) { return Field; } }
		return FSidefelt();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBondNivaaTest, "Hordespill.Figursider.BondGaarOppMedRundene", FigursideTest::Flags)
bool FBondNivaaTest::RunTest(const FString&)
{
	TestEqual(TEXT("Nivaa 1 fra start"), BondRules::GetLevel(0), 1);
	TestEqual(TEXT("Oedelagt tall gir ogsaa nivaa 1"), BondRules::GetLevel(-4), 1);
	int32 Before = 1;
	bool bNeverDown = true;
	bool bInside = true;
	for (int32 Runs = 0; Runs < 200; ++Runs)
	{
		const int32 Level = BondRules::GetLevel(Runs);
		bNeverDown &= Level >= Before && Level <= BondRules::MaxLevel;
		bInside &= BondRules::GetProgress(Runs) >= 0.f && BondRules::GetProgress(Runs) <= 1.f;
		Before = Level;
	}
	TestTrue(TEXT("Gaar aldri ned, og aldri over det hoeyeste"), bNeverDown);
	TestTrue(TEXT("Linja er alltid mellom tom og full"), bInside);
	for (int32 Level = 2; Level <= BondRules::MaxLevel; ++Level)
	{
		const int32 Needed = BondRules::Runs[Level - 1];
		TestEqual(TEXT("Runden foer er en nivaa lavere"), BondRules::GetLevel(Needed - 1), Level - 1);
		TestEqual(TEXT("Paa runden er nivaaet naadd"), BondRules::GetLevel(Needed), Level);
		TestEqual(TEXT("Da er det en runde igjen"), BondRules::GetRunsLeft(Needed - 1, Level), 1);
		TestEqual(TEXT("Og etterpaa ingen"), BondRules::GetRunsLeft(Needed + 5, Level), 0);
	}
	TestEqual(TEXT("Full linje paa topp"), BondRules::GetProgress(1000), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBondGaverTest, "Hordespill.Figursider.BondGirBareHistorierOgPositurer", FigursideTest::Flags)
bool FBondGaverTest::RunTest(const FString&)
{
	int32 Chapters = 0;
	int32 Before = 0;
	for (const FBondGift& Gift : BondRules::GetGifts())
	{
		TestTrue(TEXT("Hvert nivaa gir noe, i rekkefoelge"), Gift.Level == Before + 1);
		Before = Gift.Level;
		Chapters += Gift.Kind == EBondGift::Chapter ? 1 : 0;
		TestFalse(TEXT("Laast rett foer nivaaet"), Gift.Level > 1 && BondRules::IsOpen(Gift.Kind, Gift.Index, BondRules::Runs[Gift.Level - 1] - 1));
		TestTrue(TEXT("Aapen paa nivaaet"), BondRules::IsOpen(Gift.Kind, Gift.Index, BondRules::Runs[Gift.Level - 1]));
	}
	TestEqual(TEXT("Alle kapitlene kan aapnes"), Chapters, BondRules::NumChapters);
	TestTrue(TEXT("Den vanlige posituren er aldri laast"), BondRules::IsOpen(EBondGift::Pose, PoseRules::Default, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHistorieTest, "Hordespill.Figursider.HistorieneErHele", FigursideTest::Flags)
bool FHistorieTest::RunTest(const FString&)
{
	for (const TCHAR* Id : { TEXT("aurora"), TEXT("lyric"), TEXT("juniper"), TEXT("tamsin"), TEXT("clementine"), TEXT("isolde"), TEXT("sable"), TEXT("odette") }) { TestNotNull(TEXT("De med egne evner har en historie"), FigurHistorie::Find(FName(Id))); }
	TestNull(TEXT("En ny figur har ingen ennaa"), FigurHistorie::Find(FName(TEXT("ukjent"))));
	for (const FFigurHistorie& Story : FigurHistorie::All())
	{
		TestTrue(TEXT("Sitat, liker og liker ikke"), FString(Story.Quote).Len() > 0 && FString(Story.Likes).Len() > 0 && FString(Story.Dislikes).Len() > 0);
		// Ruten har plass til fem linjer.
		for (const TCHAR* Chapter : Story.Chapters) { TestTrue(TEXT("Kapittelet er skrevet og faar plass"), Chapter && FString(Chapter).Len() > 40 && FString(Chapter).Len() < 260); }
	}
	FSidefigur Figure;
	Figure.Id = TEXT("aurora");
	TestEqual(TEXT("Aapner paa det nyeste kapittelet"), FHistorieside(Figure, BondRules::Runs[1]).GetChapter(), 1);
	FHistorieside Page(Figure, 0);
	Page.Key(ESidetast::Left);
	TestEqual(TEXT("Stopper foran det foerste"), Page.GetChapter(), 0);
	for (int32 Press = 0; Press < 9; ++Press) { Page.Key(ESidetast::Right); }
	TestEqual(TEXT("Og ved det siste"), Page.GetChapter(), BondRules::NumChapters - 1);
	TestFalse(TEXT("Esc er menyens"), Page.Key(ESidetast::Back));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPositurTest, "Hordespill.Figursider.PositurerMaaAapnes", FigursideTest::Flags)
bool FPositurTest::RunTest(const FString&)
{
	FPoseValg Poses;
	TestEqual(TEXT("Ready til noe er valgt"), Poses.Get(TEXT("aurora")), PoseRules::Default);
	TestFalse(TEXT("Playful er laast fra start"), Poses.Choose(TEXT("aurora"), 2, 0));
	TestEqual(TEXT("Da endres ingenting"), Poses.Get(TEXT("aurora")), PoseRules::Default);
	TestTrue(TEXT("Aapen etter nok runder"), Poses.Choose(TEXT("aurora"), 2, BondRules::Runs[2]));
	TestEqual(TEXT("Hun husker den"), Poses.Get(TEXT("aurora")), 2);
	TestEqual(TEXT("De andre har sin egen"), Poses.Get(TEXT("lyric")), PoseRules::Default);
	TestFalse(TEXT("Ukjent positur"), Poses.Choose(TEXT("aurora"), 3, 1000) || Poses.Choose(TEXT("aurora"), -1, 1000));
	TestTrue(TEXT("Hver positur har sitt klipp"), PoseRules::GetClip(0) == FFigurHvile::Idle && PoseRules::GetClip(1) == 0 && PoseRules::GetClip(2) == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPositurHvileTest, "Hordespill.Figursider.PositurenStyrerHvilen", FigursideTest::Flags)
bool FPositurHvileTest::RunTest(const FString&)
{
	const TArray<double> Clips = { 4.5, 5.0 };
	auto Play = [&Clips](FFigurHvile& Rest, TOptional<int32> Pose)
	{
		TArray<int32> Seen;
		for (int32 Frame = 0; Frame < 60 * 30; ++Frame)
		{
			Rest.Step(1.f / 60.f, true, 6.0, Clips, Pose);
			if (!Seen.Contains(Rest.GetClip())) { Seen.Add(Rest.GetClip()); }
		}
		return Seen;
	};
	FFigurHvile Rest;
	TestTrue(TEXT("Playful: bare det andre klippet, med Idle imellom"), Play(Rest, PoseRules::GetClip(2)) == TArray<int32>{ 1, FFigurHvile::Idle });
	Rest.Step(1.f / 60.f, true, 6.0, Clips, PoseRules::GetClip(1));
	TestTrue(TEXT("Et bytte synes med en gang, med myk overgang"), Rest.GetClip() == 0 && Rest.GetOldWeight() > 0.f);
	Rest.Step(1.f / 60.f, true, 6.0, Clips, PoseRules::GetClip(0));
	TestEqual(TEXT("Calm slutter midt i klippet"), Rest.GetClip(), FFigurHvile::Idle);
	TestTrue(TEXT("Og staar rolig siden"), Play(Rest, PoseRules::GetClip(0)) == TArray<int32>{ FFigurHvile::Idle });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVendingTest, "Hordespill.Figursider.FigurenKanSnus", FigursideTest::Flags)
bool FVendingTest::RunTest(const FString&)
{
	auto Settle = [](FFigurVending& Turning) { for (int32 Frame = 0; Frame < 240; ++Frame) { Turning.Tick(1.f / 60.f); } };
	FFigurVending Turning;
	TestTrue(TEXT("Hele figuren fra start"), FMath::IsNearlyEqual(Turning.GetShot().X, 840.0, 0.01));
	Turning.Drag(100.f);
	TestEqual(TEXT("Snur mykt, ikke med en gang"), Turning.GetYaw(), 0.f);
	Settle(Turning);
	TestTrue(TEXT("Foelger musa"), FMath::IsNearlyEqual(FMath::Abs(Turning.GetYaw()), 100.f * FFigurVending::DegreesPerPoint, 0.1f));
	for (int32 Step = 0; Step < 20; ++Step) { Turning.Zoom(1.f); }
	Settle(Turning);
	TestTrue(TEXT("Stopper ved ansiktet"), Turning.GetZoom() <= 1.f && Turning.GetZoom() > 0.99f && Turning.GetShot().X > 180.0);
	Turning.ToggleCloseUp();
	Settle(Turning);
	TestTrue(TEXT("Dobbelttrykk gaar tilbake"), Turning.GetZoom() < 0.01f);
	Turning.Turn(9);
	Turning.Release();
	Settle(Turning);
	TestTrue(TEXT("Slippes hun, ser hun mot kameraet igjen"), FMath::Abs(FMath::Fmod(Turning.GetYaw(), 360.f)) < 0.2f);
	// Samme sted uansett bildefrekvens.
	FFigurVending Slow;
	FFigurVending Fast;
	Slow.Turn(1);
	Fast.Turn(1);
	for (int32 Frame = 0; Frame < 6; ++Frame) { Slow.Tick(1.f / 30.f); }
	for (int32 Frame = 0; Frame < 48; ++Frame) { Fast.Tick(1.f / 240.f); }
	TestTrue(TEXT("Lik ved 30 og 240 bilder i sekundet"), FMath::IsNearlyEqual(Slow.GetYaw(), Fast.GetYaw(), 0.05f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHjelpevalgTest, "Hordespill.Figursider.HjelperneBeholderPlassen", FigursideTest::Flags)
bool FHjelpevalgTest::RunTest(const FString&)
{
	const FName A(TEXT("a"));
	const FName B(TEXT("b"));
	const FName C(TEXT("c"));
	FHjelpevalg Team;
	Team.Cycle(0, { A, B, C });
	Team.Cycle(1, { A, B, C });
	TestTrue(TEXT("Den andre plassen hopper over den som er med"), Team.Get(0) == A && Team.Get(1) == B);
	Team.Cycle(0, { A, B, C });
	TestTrue(TEXT("Bytter bare den ene"), Team.Get(0) == C && Team.Get(1) == B);
	Team.Cycle(0, { A, B, C });
	TestTrue(TEXT("Etter den siste er plassen tom"), Team.Get(0).IsNone());
	Team.Sync({ B, A });
	TestTrue(TEXT("Den som hadde en plass, beholder den"), Team.Get(0) == A && Team.Get(1) == B);
	Team.Sync({ B });
	TestTrue(TEXT("Den som er ute, er borte"), Team.Get(0).IsNone() && Team.Get(1) == B);
	Team.Lead(B, C, true);
	TestTrue(TEXT("Skal hjelperen spilles, bytter de plass"), Team.Get(1) == C);
	Team.Lead(C, A, false);
	TestTrue(TEXT("Kan den forrige ikke hjelpe, blir plassen tom"), Team.GetAll().Num() == 0);
	Team.Cycle(7, { A });
	Team.Remove(-1);
	TestEqual(TEXT("Ukjent plass gjoer ingenting"), Team.GetAll().Num(), 0);
	Team.Cycle(0, {});
	TestTrue(TEXT("Ingen aa velge i"), Team.Get(0).IsNone());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FElementhjulTest, "Hordespill.Figursider.DetValgteElementetErOeverst", FigursideTest::Flags)
bool FElementhjulTest::RunTest(const FString&)
{
	for (const int32 Count : { 1, 2, 3, 7 })
	{
		TArray<FElementvalg> Elements;
		for (int32 Index = 0; Index < Count; ++Index) { Elements.AddDefaulted(); }
		int32 Asked = INDEX_NONE;
		FElementside Page(TEXT("Aurora"), Elements, 0, [&Asked](int32 Index) { Asked = Index; return true; });
		for (int32 Press = 0; Press < Count + 2; ++Press)
		{
			Page.Key(ESidetast::Right);
			for (int32 Frame = 0; Frame < 240; ++Frame) { Page.Tick(1.f / 60.f); }
			const FVector2f Top = Page.GetPlace(Page.GetChosen());
			bool bHighest = true;
			for (int32 Index = 0; Index < Count; ++Index) { bHighest &= Page.GetPlace(Index).Y >= Top.Y - 0.01f; }
			TestTrue(TEXT("Oeverst og midt paa"), bHighest && FMath::Abs(Top.X - 960.f) < 1.f && Page.GetFocus(Page.GetChosen()) > 0.99f);
		}
		TestTrue(TEXT("Spillet faar vite om valget"), Count == 1 ? Asked == INDEX_NONE : Asked == Page.GetChosen());
	}
	TArray<FElementvalg> Two;
	Two.AddDefaulted(2);
	FElementside Refused(TEXT("Aurora"), Two, 0, [](int32) { return false; });
	Refused.Key(ESidetast::Right);
	TestEqual(TEXT("Sier spillet nei, staar hjulet"), Refused.GetChosen(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSamlingTest, "Hordespill.Figursider.SamlingenTaalerMangeFigurer", FigursideTest::Flags)
bool FSamlingTest::RunTest(const FString&)
{
	int32 Opened = INDEX_NONE;
	FSamlingside Page(FigursideTest::MakeFigures(11, 7), 0, [&Opened](int32 Index) { Opened = Index; });
	TestEqual(TEXT("Teller dem man har"), Page.GetOwned(), 7);
	TestEqual(TEXT("To rader om gangen"), Page.GetFields().Num(), 8);
	Page.Key(ESidetast::Confirm);
	TestEqual(TEXT("Enter aapner figuren"), Opened, 0);
	Page.Key(ESidetast::Left);
	TestEqual(TEXT("Stopper i kanten"), Page.GetMarked(), 0);
	for (int32 Press = 0; Press < 3; ++Press) { Page.Key(ESidetast::Right); }
	Page.Key(ESidetast::Down);
	Page.Key(ESidetast::Down);
	TestTrue(TEXT("Ned til en kortere rad gir den siste, og siden blar"), Page.GetMarked() == 10 && Page.GetFirstRow() == 1);
	Opened = INDEX_NONE;
	Page.Key(ESidetast::Confirm);
	TestEqual(TEXT("En laast figur aapnes ikke"), Opened, INDEX_NONE);
	Page.Scroll(1.f);
	Page.Scroll(1.f);
	TestEqual(TEXT("Musehjulet stopper oeverst"), Page.GetFirstRow(), 0);
	const TArray<FSidefelt> Fields = Page.GetFields();
	const FSidefelt* Hit = Page.FindField(Fields, Fields[5].Place + FVector2f(10.f, 10.f));
	TestTrue(TEXT("Musa treffer kortet"), Hit && Hit->Index == Fields[5].Index);
	FSamlingside None({}, 0, [](int32) {});
	None.Key(ESidetast::Confirm);
	TestEqual(TEXT("Taaler en tom liste"), None.GetFields().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVaapenstativTest, "Hordespill.Figursider.VaapnenePaaStativet", FigursideTest::Flags)
bool FVaapenstativTest::RunTest(const FString&)
{
	auto Make = [](const TCHAR* Id, int32 Order, const TCHAR* Owner, int32 Stars) { FStativvaapen Weapon; Weapon.Id = Id; Weapon.Name = Id; Weapon.Order = Order; Weapon.Owner = Owner; Weapon.Stars = Stars; return Weapon; };
	TArray<FStativvaapen> Weapons = { Make(TEXT("b4"), 1, TEXT(""), 4), Make(TEXT("a4"), 0, TEXT(""), 4), Make(TEXT("b5"), 1, TEXT("B"), 5), Make(TEXT("a5"), 0, TEXT("A"), 5) };
	Weapons[1].bUsable = Weapons[3].bUsable = true;
	Weapons[3].bEquipped = true;
	FName Equipped;
	FVaapenside Page(TEXT("A"), Weapons, [&Equipped](FName Id) { Equipped = Id; return true; });
	TArray<FName> Order;
	for (const FStativvaapen& Weapon : Page.GetWeapons()) { Order.Add(Weapon.Id); }
	TestTrue(TEXT("Etter figur, med signaturen foerst"), Order == TArray<FName>{ TEXT("a5"), TEXT("a4"), TEXT("b5"), TEXT("b4") });
	TestTrue(TEXT("Aapner paa det som er i bruk"), Page.GetMarked() && Page.GetMarked()->Id == FName(TEXT("a5")));
	Page.Key(ESidetast::Confirm);
	TestTrue(TEXT("Det som er i bruk, tas ikke i bruk igjen"), Equipped.IsNone());
	Page.Key(ESidetast::Right);
	Page.Key(ESidetast::Confirm);
	TestTrue(TEXT("Et annet av samme type kan brukes"), Equipped == FName(TEXT("a4")) && Page.GetMarked()->bEquipped && !Page.GetWeapons()[0].bEquipped);
	Page.Key(ESidetast::Right);
	Page.Key(ESidetast::Confirm);
	TestTrue(TEXT("Et vaapen for en annen kan ikke brukes"), Equipped == FName(TEXT("a4")));

	TArray<FStativvaapen> Many;
	for (int32 Index = 0; Index < 11; ++Index) { Many.Add(Make(*FString::Printf(TEXT("v%02d"), Index), Index, TEXT(""), 4)); }
	FVaapenside Long(TEXT("A"), Many, [](FName) { return true; });
	for (int32 Press = 0; Press < 20; ++Press) { Long.Key(ESidetast::Right); }
	bool bInside = true;
	for (const FSidefelt& Field : Long.GetFields()) { bInside &= Field.Place.X >= 99.f && Field.Place.X + Field.Size.X <= 1821.f; }
	TestTrue(TEXT("Elleve vaapen: det siste synes, og alle er paa skjermen"), bInside && FigursideTest::Find(Long, 0, 10).Size.X > 0.f && Long.GetFirst() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvnefilmTest, "Hordespill.Figursider.FilmenViserEvnen", FigursideTest::Flags)
bool FEvnefilmTest::RunTest(const FString&)
{
	for (const TCHAR* Ability : { TEXT("RadiantArc"), TEXT("Trail"), TEXT("Burst"), TEXT("PowerChord"), TEXT("Drop"), TEXT("Encore"), TEXT("Reap"), TEXT("Overgrowth"), TEXT("Harvest"), TEXT("FlareKick"), TEXT("WildfireDash"), TEXT("Flashpoint"), TEXT("PetalRing"), TEXT("SafeGarden"), TEXT("GoldenHour"), TEXT("Drizzle"), TEXT("Stillwater"), TEXT("FirstFrost"), TEXT("Nightfall"), TEXT("BorrowedTime"), TEXT("Midnight"), TEXT("LongStroke"), TEXT("SecondDraft"), TEXT("FinalPage"), TEXT("Fireball") })
	{
		int32 Hits = 0;
		bool bInTime = true;
		for (int32 Index = 0; Index < Evnefilm::NumEnemies; ++Index)
		{
			const float Hit = Evnefilm::GetHitTime(Ability, Evnefilm::GetEnemy(Index));
			if (Hit < 0.f) { continue; }
			++Hits;
			bInTime &= Hit < Evnefilm::Length - 0.4f;
		}
		TestTrue(FString::Printf(TEXT("%s treffer noen"), Ability), Evnefilm::Knows(Ability) && Hits > 2);
		TestTrue(FString::Printf(TEXT("%s er ferdig foer filmen begynner paa nytt"), Ability), bInTime);
	}
	TestFalse(TEXT("En ukjent evne har ingen film"), Evnefilm::Knows(TEXT("Ukjent")));
	FFilmside Page(FSidefigur(), { { TEXT("Burst"), TEXT("A") }, { TEXT("Trail"), TEXT("B") } });
	for (int32 Frame = 0; Frame < 1000; ++Frame) { Page.Tick(1.f / 60.f); }
	TestTrue(TEXT("Gaar i loekke"), Page.GetTime() < Evnefilm::Length);
	Page.Key(ESidetast::Down);
	TestTrue(TEXT("Neste evne begynner fra starten"), Page.GetShown() == 1 && Page.GetTime() == 0.f);
	Page.Key(ESidetast::Down);
	TestEqual(TEXT("Stopper nederst"), Page.GetShown(), 1);
	return true;
}

namespace FigursideTest
{
	class FProevespill : public IPreparespill
	{
	public:
		FPrepareVisning View;
		int32 Started = 0;
		int32 Cycled = 0;
		virtual FPrepareVisning Read() const override { return View; }
		virtual void MoveLeader(int32 Step) override { View.Leader.Name = Step > 0 ? TEXT("Neste") : TEXT("Forrige"); }
		virtual void SetElement(int32 Index) override { View.Element = Index; }
		virtual void CycleHelper(int32) override { ++Cycled; }
		virtual void RemoveHelper(int32 Slot) override { View.Helpers[Slot] = FPrepareHjelper(); }
		virtual void SetBoon(int32 Index) override { View.Boon = Index; }
		virtual void Start() override { ++Started; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrepareTest, "Hordespill.Figursider.Prepare", FigursideTest::Flags)
bool FPrepareTest::RunTest(const FString&)
{
	using namespace FigursideTest;
	const TSharedRef<FProevespill> Game = MakeShared<FProevespill>();
	FPrepareside Bare(Game);
	Bare.Key(ESidetast::One);
	Bare.Key(ESidetast::Boon);
	Bare.Key(ESidetast::Next);
	TestTrue(TEXT("Uten hjelpere, boons og element gjoer tastene ingenting"), Game->Cycled == 0 && Game->View.Boon == 0 && Game->View.Element == 0);
	TestTrue(TEXT("Og feltene er borte"), Find(Bare, FPrepareside::Swap, 0).Size.X == 0.f && Find(Bare, FPrepareside::Boon, 0).Size.X == 0.f);
	TestFalse(TEXT("Esc gaar tilbake"), Bare.Key(ESidetast::Back));

	Game->View.bHelpers = true;
	Game->View.Helpers[0].Figure.Id = TEXT("lyric");
	Game->View.Elements.AddDefaulted(7);
	Game->View.Boons.AddDefaulted(3);
	Game->View.Bosses = { { TEXT("Bell"), TEXT("A"), BossTuning::Period }, { TEXT("Moth"), TEXT("B"), 2.f * BossTuning::Period } };
	FPrepareside Page(Game);
	Page.Key(ESidetast::Previous);
	TestEqual(TEXT("Elementene gaar rundt"), Game->View.Element, 6);
	Page.Key(ESidetast::Boon);
	TestEqual(TEXT("Neste boon"), Game->View.Boon, 1);
	Page.Key(ESidetast::Two);
	TestEqual(TEXT("Bytter hjelper"), Game->Cycled, 1);
	const TArray<FSidefelt> Fields = Page.GetFields();
	const FSidefelt Remove = Find(Page, FPrepareside::Remove, 0);
	const FSidefelt* Hit = Page.FindField(Fields, Remove.Place + Remove.Size * 0.5f);
	TestTrue(TEXT("Remove ligger over figuren"), Hit && Hit->Action == FPrepareside::Remove);
	Page.Press(Remove);
	TestTrue(TEXT("Da er plassen tom, og uten Remove"), Game->View.Helpers[0].IsEmpty() && Find(Page, FPrepareside::Remove, 0).Size.X == 0.f);
	Page.Key(ESidetast::Confirm);
	Page.Press(Find(Page, FPrepareside::Start, 0));
	TestEqual(TEXT("Enter og knappen starter"), Game->Started, 2);

	for (const float Best : { 0.f, 40.f, 400.f, 2000.f })
	{
		Game->View.Best = Best;
		const float First = FPrepareside::GetShare(Game->View, BossTuning::Period);
		const float Second = FPrepareside::GetShare(Game->View, 2.f * BossTuning::Period);
		TestTrue(TEXT("Bossene og rekorden er alltid paa linja"), First > 0.f && First < Second && Second < 1.f && FPrepareside::GetShare(Game->View, Best) <= 1.f);
	}
	return true;
}

#endif

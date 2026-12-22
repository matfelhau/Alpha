#include "Fiender/BossSim.h"
#include "HordeRoster.h"
#include "Meny/Figursider/BondSim.h"
#include "Meny/Figursider/ElementRom.h"
#include "Meny/Figursider/Elementside.h"
#include "Meny/Figursider/Evnefilm.h"
#include "Meny/Figursider/FigurHistorie.h"
#include "Meny/Figursider/FigurListe.h"
#include "Meny/Figursider/FigurVending.h"
#include "Meny/Figursider/Filmside.h"
#include "Meny/Figursider/Forside.h"
#include "Meny/Figursider/Historieside.h"
#include "Meny/Figursider/Hjelpevalg.h"
#include "Meny/Figursider/PoseSim.h"
#include "Meny/Figursider/Positurside.h"
#include "Meny/Figursider/Prepareside.h"
#include "Meny/Figursider/Samlingside.h"
#include "Meny/Figursider/Spillestil.h"
#include "Meny/Figursider/Vaapenside.h"
#include "Meny/Figursider/Vaapensyn.h"
#include "Meny/MenyStil.h"
#include "Meny/RundeTegning.h"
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

	FName Seen;
	FVaapenside Inspected(TEXT("A"), Weapons, [](FName) { return true; }, [&Seen](const FStativvaapen& Weapon) { Seen = Weapon.Id; });
	TestTrue(TEXT("Uten noen som viser vaapenet er knappen borte"), FigursideTest::Find(Page, FVaapenside::Inspect, 0).Size.X == 0.f && FigursideTest::Find(Inspected, FVaapenside::Inspect, 0).Size.X > 0.f);
	Inspected.MarkWeapon(TEXT("b4"));
	Inspected.Key(ESidetast::Next);
	TestTrue(TEXT("Inspect gjelder det markerte vaapenet"), Seen == FName(TEXT("b4")));
	Inspected.MarkWeapon(TEXT("finnes ikke"));
	TestTrue(TEXT("Et ukjent vaapen flytter ikke markeringen"), Inspected.GetMarked()->Id == FName(TEXT("b4")));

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FElementRomTest, "Hordespill.Figursider.ElementRom", FigursideTest::Flags)
bool FElementRomTest::RunTest(const FString&)
{
	const TCHAR* const Elements[] = { TEXT("Fire"), TEXT("Sound"), TEXT("Bloom"), TEXT("Water"), TEXT("Time"), TEXT("Gravity"), TEXT("Magnetism"), TEXT("Ink"), TEXT("") };
	for (const TCHAR* Element : Elements)
	{
		bool bInRoom = true;
		bool bClear = true;
		bool bSmooth = true;
		for (int32 Index = 0; Index < ElementRom::NumMotes; ++Index)
		{
			ElementRom::FSvev Before = ElementRom::GetMote(Element, Index, 0.f);
			for (int32 Frame = 1; Frame < 1800; ++Frame)
			{
				const ElementRom::FSvev Now = ElementRom::GetMote(Element, Index, Frame / 60.f);
				bInRoom &= Now.Place.Z > -15.0 && Now.Place.X < 320.0 && Now.Size >= 0.f && Now.Size < 20.f;
				bClear &= Now.Place.X >= 60.0 || FMath::Abs(Now.Place.Y) >= ElementRom::ClearWidth - 0.1;
				// Hopp er lov bare mens tegnet er borte.
				bSmooth &= Now.Size < 0.5f || Before.Size < 0.5f || (FMath::Abs(Now.Place.Y - Before.Place.Y) < 6.0 && FMath::Abs(Now.Place.Z - Before.Place.Z) < 6.0 && FMath::Abs(Now.Place.X - Before.Place.X) < 6.0);
				Before = Now;
			}
		}
		TestTrue(FString::Printf(TEXT("%s: alt er foran veggen og over gulvet"), Element), bInRoom);
		TestTrue(FString::Printf(TEXT("%s: ingenting svever foran figuren"), Element), bClear);
		TestTrue(FString::Printf(TEXT("%s: ingenting hopper"), Element), bSmooth);
		TestTrue(FString::Printf(TEXT("%s har et tegn"), Element), ElementRom::GetShape(Element).Num() > 0);
	}
	const FLinearColor Orange(1.f, 0.3f, 0.09f);
	const FLinearColor Blue(0.16f, 0.58f, 1.f);
	const FLinearColor Warm = ElementRom::GetShade(Orange, 1.f, 0.0, 130.0);
	const FLinearColor Cold = ElementRom::GetShade(Blue, 1.f, 0.0, 130.0);
	TestTrue(TEXT("Rommet har fargen til elementet"), Warm.R > Warm.B && Cold.B > Cold.R);
	TestTrue(TEXT("Moerkt foer det tennes"), ElementRom::GetShade(Orange, 0.f, 0.0, 130.0).R < Warm.R * 0.2f);

	ElementRom::FFlate Surface;
	auto IsWhole = [&Surface]
	{
		bool bWhole = Surface.Places.Num() == Surface.Colors.Num() && Surface.Triangles.Num() > 0 && Surface.Triangles.Num() % 3 == 0;
		for (const int32 Corner : Surface.Triangles) { bWhole &= Corner >= 0 && Corner < Surface.Places.Num(); }
		return bWhole;
	};
	ElementRom::BuildSheet(Surface, Orange, 1.f);
	TestTrue(TEXT("Gulv og vegg"), IsWhole());
	ElementRom::BuildShadow(Surface, Orange, 1.f);
	TestTrue(TEXT("Skyggen"), IsWhole());
	ElementRom::BuildRays(Surface, Orange);
	TestTrue(TEXT("Straalene"), IsWhole());
	ElementRom::BuildMotes(Surface, TEXT("Fire"), Orange, 1.f, 1.f, 3.f);
	const int32 Count = Surface.Places.Num();
	TestTrue(TEXT("Tegnene"), IsWhole());
	ElementRom::BuildMotes(Surface, TEXT("Fire"), Orange, 1.f, 0.f, 9.f);
	TestEqual(TEXT("Like mange hjoerner hver gang, saa flaten kan brukes om igjen"), Surface.Places.Num(), Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FForsideTest, "Hordespill.Figursider.Forside", FigursideTest::Flags)
bool FForsideTest::RunTest(const FString&)
{
	TArray<FSidefigur> Figures;
	for (const TCHAR* Called : { TEXT("Aurora"), TEXT("Lyric Valentine"), TEXT("Mia") }) { Figures.AddDefaulted_GetRef().Name = Called; }
	Figures[0].Element = TEXT("Fire");
	int32 Shown = INDEX_NONE;
	int32 Plays = 0;
	FForside Page(Figures, 0, [&Shown](int32 Index) { Shown = Index; }, [&Plays] { ++Plays; });
	Page.Key(ESidetast::Confirm);
	TestEqual(TEXT("Enter viser hvordan hun spilles"), Plays, 1);
	Page.Key(ESidetast::Left);
	TestTrue(TEXT("Ett trykk, og rundt i enden"), Page.GetShown() == 2 && Shown == 2);
	Page.Key(ESidetast::Confirm);
	TestEqual(TEXT("Uten element er det ingenting aa vise"), Plays, 1);
	TestTrue(TEXT("Og knappen er borte"), FigursideTest::Find(Page, FForside::Play, 0).Size.X == 0.f);
	Page.Press(FigursideTest::Find(Page, FForside::Move, 1));
	TestTrue(TEXT("Pilen gaar videre"), Page.GetShown() == 0 && Shown == 0);
	TestFalse(TEXT("Esc gaar tilbake"), Page.Key(ESidetast::Back));

	for (const TCHAR* Word : { TEXT("MIA"), TEXT("CINDERELLA"), TEXT("LYRIC") })
	{
		float Tall = 0.f;
		const float Wide = RundeTegning::Measure(Word, MenyStil::Heading(FForside::GetNameSize(Word, 1780.f), 0), Tall);
		TestTrue(FString::Printf(TEXT("%s er stort og faar plass"), Word), Wide > 600.f && Wide < 1800.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpillestilTest, "Hordespill.Figursider.Spillestil", FigursideTest::Flags)
bool FSpillestilTest::RunTest(const FString&)
{
	for (const TCHAR* Id : { TEXT("aurora"), TEXT("lyric"), TEXT("juniper"), TEXT("tamsin"), TEXT("clementine"), TEXT("isolde"), TEXT("sable"), TEXT("odette") })
	{
		const TArray<FSpilletrinn> Steps = Spillestil::Find(Id);
		TestEqual(FString::Printf(TEXT("%s har tre steg"), Id), Steps.Num(), Spillestil::NumSteps);
		const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
		for (const FSpilletrinn& Step : Steps)
		{
			TestTrue(FString::Printf(TEXT("%s: %s er en av evnene hennes, og kan tegnes"), Id, *Step.Ability.ToString()), Character && Character->Abilities.Contains(Step.Ability) && Evnefilm::Knows(Step.Ability));
			// Bildet er 540 bredt, og teksten staar under det.
			float Tall = 0.f;
			TestTrue(FString::Printf(TEXT("%s faar plass"), *Step.Text), !Step.Text.IsEmpty() && RundeTegning::Measure(Step.Text, MenyStil::Heading(36.f, 20), Tall) < 540.f);
		}
	}
	TestEqual(TEXT("En ukjent figur har ingen"), Spillestil::Find(TEXT("ukjent")).Num(), 0);
	FSpillestilside Page(FSidefigur(), Spillestil::Find(TEXT("aurora")));
	TestEqual(TEXT("Foerste bilde foerst"), Page.GetLit(), 0);
	Page.Tick(1.7f);
	TestEqual(TEXT("Saa det neste"), Page.GetLit(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVaapensynTest, "Hordespill.Figursider.Vaapensyn", FigursideTest::Flags)
bool FVaapensynTest::RunTest(const FString&)
{
	for (const FHordeWeapon& Weapon : UHordeRoster::Get().GetWeapons())
	{
		const TArray<FVaapendetalj> Details = Vaapendetaljer::Find(Weapon.Id);
		TestTrue(FString::Printf(TEXT("%s har punkter"), *Weapon.Name), Details.Num() >= 2 && Details.Num() <= 3);
		for (const FVaapendetalj& Detail : Details) { TestTrue(FString::Printf(TEXT("%s sitter paa vaapenet"), *Detail.Title), FMath::Abs(Detail.Place.X) <= 1.f && FMath::Abs(Detail.Place.Y) <= 1.f && !Detail.Text.IsEmpty()); }
	}

	FStativvaapen Guitar;
	Guitar.Id = TEXT("heartbreaker");
	FVaapensyn Page(Guitar);
	auto Wait = [&Page] { for (int32 Frame = 0; Frame < 300; ++Frame) { Page.Tick(1.f / 60.f); } };
	auto IsNear = [](const FVector2f& A, const FVector2f& B, float Most) { return (A - B).Size() < Most; };
	const FVector2f Screen(960.f, 540.f);
	Wait();
	TestTrue(TEXT("Midten av vaapenet staar midt paa skjermen"), IsNear(Page.GetPoint(FVector2f(0.f, 0.f)), Screen, 1.f));
	const FVector2f Top = Page.GetPoint(FVector2f(0.f, 1.f));
	TestTrue(TEXT("Toppen er oppe til hoeyre, og synlig"), Top.X > 1200.f && Top.X < 1920.f && Top.Y > 0.f && Top.Y < 540.f);
	TestFalse(TEXT("Esc gaar tilbake naar ingenting er valgt"), Page.Key(ESidetast::Back));

	Page.Key(ESidetast::Next);
	Wait();
	TestTrue(TEXT("Punktet kommer midt i bildet, og naermere"), IsNear(Page.GetPoint(Page.GetDetails()[0].Place), Screen, 4.f) && Page.GetDistance() < 260.0);
	for (int32 Press = 0; Press < Page.GetDetails().Num(); ++Press) { Page.Key(ESidetast::Next); }
	TestEqual(TEXT("Etter det siste vises hele vaapenet"), Page.GetMarked(), static_cast<int32>(INDEX_NONE));
	Page.Key(ESidetast::Next);
	TestTrue(TEXT("Esc gaar foerst ut av punktet"), Page.Key(ESidetast::Back) && Page.GetMarked() == INDEX_NONE);

	Page.Drag(FVector2f(720.f, 0.f));
	Page.Scroll(40.f);
	Wait();
	TestTrue(TEXT("Dra 720 punkter er en halv omgang"), FMath::Abs(FMath::Abs(Page.GetYaw()) - 180.0) < 1.0);
	TestTrue(TEXT("Zoomen stopper foer kameraet er inne i vaapenet"), Page.GetDistance() > 0.9 * FVaapensyn::NearBy && Page.GetDistance() < 1.1 * FVaapensyn::NearBy);
	// Snudd en halv omgang bytter venstre og hoeyre side plass.
	const FVector Left = Page.GetSpot(FVector2f(-1.f, 0.f));
	TestTrue(TEXT("Baksiden er speilvendt"), Left.Y > 0.0);
	Page.Scroll(-40.f);
	// Kameraet svaier, og da skal punktene foelge modellen.
	Page.SetScene(0.5f, FVector(-FVaapensyn::FarAway, 7.0, 0.0), 1920.f);
	Wait();
	TestTrue(TEXT("Kameraet til hoeyre flytter vaapenet til venstre"), Page.GetPoint(FVector2f(0.f, 0.f)).X < 950.f);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFigurlisteTest, "Hordespill.Figursider.Figurliste", FigursideTest::Flags)
bool FFigurlisteTest::RunTest(const FString&)
{
	for (int32 Count = 1; Count <= 10; ++Count)
	{
		const FigurListe::FRow Row = FigurListe::GetRow(Count);
		TestTrue(TEXT("Alle radene slutter over tastene"), FigurListe::ListTop + Count * (Row.Height + Row.Gap) <= FigurListe::ListEnd + 0.5f);
		TestTrue(TEXT("Tegnet faar plass i raden"), 2.f * Row.Sign <= Row.Height);
	}
	TestTrue(TEXT("Faa figurer faar stoerre navn"), FigurListe::GetRow(3).Name > FigurListe::GetRow(10).Name);
	for (int32 Count = 2; Count <= 8; ++Count)
	{
		const FigurListe::FCell Cell = FigurListe::GetCell(Count);
		TestTrue(TEXT("Elementene faar plass i feltet"), Count * Cell.Width + (Cell.bLabelBeside ? FigurListe::LabelWidth : 0.f) <= FigurListe::Width + 0.5f);
		TestTrue(TEXT("Rammen rundt det valgte gaar ikke over naboens tegn"), (1.2f + 0.88f) * Cell.Sign <= Cell.Width);
	}
	TestEqual(TEXT("Et kort navn er stort"), FigurListe::GetNameSize(TEXT("Mia")), 74.f);
	TestTrue(TEXT("Et langt navn blir mindre"), FigurListe::GetNameSize(TEXT("Et veldig langt navn paa en figur")) < 40.f);
	return true;
}

#endif

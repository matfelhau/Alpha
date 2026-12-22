#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Meny/MenyFigurer.h"
#include "../Meny/MenyFlyt.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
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
	TestTrue(TEXT("Play er markert"), FMenyFlyt::GetChoices(EMenyside::Main)[Flow.GetMarked()] == EMenyvalg::Play);
	TestTrue(TEXT("Runden starter"), Flow.StartRun() == EMenyhandling::EnterRun);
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
	const TArray<EMenyvalg> Choices = FMenyFlyt::GetChoices(EMenyside::Main);
	Flow.Move(-1);
	TestTrue(TEXT("Opp fra toppen gaar til Quit"), Choices[Flow.GetMarked()] == EMenyvalg::Quit);
	for (int32 Step = 0; Step < 10; ++Step)
	{
		Flow.Move(Step < 5 ? 1 : -1);
		TestTrue(TEXT("Markeringen er alltid et valg"), Choices.IsValidIndex(Flow.GetMarked()));
	}
	const int32 Before = Flow.GetMarked();
	Flow.Mark(-1);
	Flow.Mark(99);
	TestEqual(TEXT("Musa kan ikke markere utenfor"), Flow.GetMarked(), Before);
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
	TestTrue(TEXT("Tilbake med Characters markert"), Flow.GetSide() == EMenyside::Main && FMenyFlyt::GetChoices(EMenyside::Main)[Flow.GetMarked()] == EMenyvalg::Characters);
	Flow.StartRun();
	Flow.FinishEntering();
	TestTrue(TEXT("Esc gir pause"), Flow.Back() == EMenyhandling::Pause && Flow.GetSide() == EMenyside::Paused);
	TestTrue(TEXT("Esc igjen fortsetter"), Flow.Back() == EMenyhandling::Resume && Flow.GetSide() == EMenyside::Playing);
	Flow.PlayerDied();
	TestTrue(TEXT("Resultat"), Flow.GetSide() == EMenyside::Result);
	TestTrue(TEXT("Esc hopper ikke over resultatet"), Flow.Back() == EMenyhandling::None);
	TestTrue(TEXT("Ny runde"), Flow.Choose(EMenyvalg::Restart) == EMenyhandling::RestartRun && Flow.GetSide() == EMenyside::Playing);
	Flow.PlayerDied();
	TestTrue(TEXT("Characters finnes ikke paa resultatet"), Flow.Choose(EMenyvalg::Characters) == EMenyhandling::None && Flow.GetSide() == EMenyside::Result);
	Flow.Mark(FMenyFlyt::GetChoices(EMenyside::Result).Find(EMenyvalg::MainMenu));
	TestTrue(TEXT("Hovedmenyen kan velges"), Flow.Confirm() == EMenyhandling::LeaveRun && Flow.GetSide() == EMenyside::Main);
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
	TestTrue(TEXT("Venstre fra den foerste gaar til den siste"), Flow.GetTab() == FMenyFlyt::GetTabs().Last());
	Flow.MoveTab(1);
	Flow.MoveTab(1);
	TestTrue(TEXT("Hoeyre gaar en om gangen"), Flow.GetTab() == FMenyFlyt::GetTabs()[1]);
	Flow.MoveTab(0);
	TestTrue(TEXT("Null flytter ikke"), Flow.GetTab() == FMenyFlyt::GetTabs()[1]);
	Flow.Back();
	Flow.Choose(EMenyvalg::Characters);
	TestTrue(TEXT("Overview igjen naar siden aapnes paa nytt"), Flow.GetTab() == EMenyfane::Overview);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyKortTest, "Hordespill.Meny.Oppgraderingskort", MenyTest::Flags)
bool FMenyKortTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.OfferUpgrade(3);
	TestTrue(TEXT("Ingen kort foer runden"), Flow.GetSide() == EMenyside::Title);
	Flow.Confirm();
	Flow.StartRun();
	Flow.FinishEntering();
	TestFalse(TEXT("Runden gaar"), Flow.IsHoldingRun());
	Flow.OfferUpgrade(0);
	TestTrue(TEXT("Et tomt tilbud viser ingenting"), Flow.GetSide() == EMenyside::Playing);

	Flow.OfferUpgrade(3);
	TestTrue(TEXT("Kortene vises, og runden staar"), Flow.GetSide() == EMenyside::Upgrade && Flow.IsHoldingRun() && !Flow.IsBeforeRun());
	Flow.Move(-1);
	TestEqual(TEXT("Rundt til det siste kortet"), Flow.GetMarked(), 2);
	Flow.Mark(3);
	TestEqual(TEXT("Ingen fjerde kort"), Flow.GetMarked(), 2);
	Flow.OfferUpgrade(3);
	TestTrue(TEXT("Neste nivaa starter paa det foerste kortet"), Flow.GetSide() == EMenyside::Upgrade && Flow.GetMarked() == 0);

	TestTrue(TEXT("Esc pauser"), Flow.Back() == EMenyhandling::Pause && Flow.GetSide() == EMenyside::Paused);
	TestTrue(TEXT("Fortsett viser kortene, og runden staar fortsatt"), Flow.Choose(EMenyvalg::Resume) == EMenyhandling::Pause && Flow.GetSide() == EMenyside::Upgrade);
	Flow.EndUpgrade();
	TestTrue(TEXT("Etter valget gaar runden"), Flow.GetSide() == EMenyside::Playing && !Flow.IsHoldingRun());

	Flow.OfferUpgrade(3);
	Flow.PlayerDied();
	TestTrue(TEXT("Doeden vinner over kortene"), Flow.GetSide() == EMenyside::Result);
	Flow.OfferUpgrade(3);
	TestTrue(TEXT("Ingen kort paa resultatet"), Flow.GetSide() == EMenyside::Result);
	Flow.Choose(EMenyvalg::Restart);
	Flow.OfferUpgrade(3);
	Flow.Back();
	Flow.Choose(EMenyvalg::Restart);
	Flow.Back();
	TestTrue(TEXT("En ny runde har glemt kortene"), Flow.Back() == EMenyhandling::Resume && Flow.GetSide() == EMenyside::Playing);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyKisteTest, "Hordespill.Meny.Kiste", MenyTest::Flags)
bool FMenyKisteTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	TestFalse(TEXT("Ikke utenfor runden"), Flow.OpenChest());
	Flow.Confirm();
	Flow.StartRun();
	Flow.FinishEntering();
	TestTrue(TEXT("Aapnes i runden"), Flow.OpenChest());
	TestTrue(TEXT("Runden staar stille"), Flow.IsHoldingRun() && !Flow.IsBeforeRun());
	TestFalse(TEXT("Ikke to samtidig"), Flow.OpenChest());
	Flow.CloseChest();
	TestTrue(TEXT("Tilbake i runden"), Flow.GetSide() == EMenyside::Playing && !Flow.IsHoldingRun());

	Flow.OpenChest();
	Flow.OfferUpgrade(3);
	TestTrue(TEXT("Kortene venter"), Flow.GetSide() == EMenyside::Chest);
	Flow.CloseChest();
	TestTrue(TEXT("Saa kommer de"), Flow.GetSide() == EMenyside::Upgrade && Flow.IsHoldingRun());
	TestFalse(TEXT("Kisten venter paa kortene"), Flow.OpenChest());
	Flow.EndUpgrade();
	Flow.OpenChest();
	Flow.PlayerDied();
	Flow.CloseChest();
	TestTrue(TEXT("Doeden vinner"), Flow.GetSide() == EMenyside::Result);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenyUtstyrTest, "Hordespill.Meny.ElementOgVaapen", MenyTest::Flags)
bool FMenyUtstyrTest::RunTest(const FString&)
{
	UHordeSelection* Selection = NewObject<UHordeSelection>(NewObject<UGameInstance>(GEngine));
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	TestEqual(TEXT("Bonus vises med fortegn"), GameText::Bonus(1.2f), FString(TEXT("+20%")));
	TestEqual(TEXT("Uten bonus"), GameText::Bonus(1.f), FString(TEXT("+0%")));
	TestTrue(TEXT("En ukjent figur har ikke tatt i bruk noe"), MenyFigurer::GetEquipped(Selection, INDEX_NONE).Id.IsNone());
	auto Equipped = [Selection](int32 Figure)
	{
		TArray<FName> Ids;
		for (const FMenyVaapen& Weapon : MenyFigurer::GetWeapons(Selection, Figure)) { if (Weapon.bEquipped) { Ids.Add(Weapon.Id); } }
		return Ids;
	};
	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		TestTrue(TEXT("Uten valg gjelder figurlisten"), MenyFigurer::GetElements(nullptr, Index).Contains(MenyFigurer::GetElement(nullptr, Index)));
		for (const EHordeElement Element : MenyFigurer::GetElements(Selection, Index))
		{
			TestTrue(TEXT("Hvert element som vises, kan velges"), MenyFigurer::SetElement(Selection, Index, Element));
			TestTrue(TEXT("Siden viser det valgte elementet"), MenyFigurer::GetElement(Selection, Index) == Element);
		}
		for (const FMenyVaapen& Weapon : MenyFigurer::GetWeapons(Selection, Index))
		{
			TestFalse(TEXT("Vaapenet har navn"), Weapon.Name.IsEmpty());
			TestTrue(TEXT("Tre til fem stjerner"), Weapon.Rarity >= 3 && Weapon.Rarity <= 5);
			TestTrue(TEXT("Signaturmerket stemmer med reglene"), Weapon.bSignature == Selection->IsSignature(Figures[Index].Id, Weapon.Id));
			TestEqual(TEXT("Viser skaden vaapenet gir figuren"), Weapon.Stats.Damage, Selection->GetWeaponStats(Figures[Index].Id, Weapon.Id).Damage);
			TestTrue(TEXT("Hvert vaapen som vises, kan tas i bruk"), MenyFigurer::EquipWeapon(Selection, Index, Weapon.Id));
			TestEqual(TEXT("Siden viser modellen til det nye"), MenyFigurer::GetEquipped(Selection, Index).Id, Weapon.Id);
			TestTrue(TEXT("Bare det nye er i haanden"), Equipped(Index) == TArray<FName>{ Weapon.Id });
		}
		const TArray<FName> Before = Equipped(Index);
		TestFalse(TEXT("Et ukjent vaapen kan ikke tas i bruk"), MenyFigurer::EquipWeapon(Selection, Index, TEXT("finnes-ikke")));
		TestTrue(TEXT("Vaapenet i haanden blir der"), Equipped(Index) == Before);
	}
	const int32 Lyric = Figures.IndexOfByPredicate([](const FMenyFigur& Figure) { return Figure.Id == TEXT("lyric"); });
	TestTrue(TEXT("Lyric har signaturvaapenet sitt"), MenyFigurer::GetWeapons(Selection, Lyric).ContainsByPredicate([](const FMenyVaapen& Weapon) { return Weapon.bSignature; }));
	const int32 Aurora = Figures.IndexOfByPredicate([](const FMenyFigur& Figure) { return Figure.Id == TEXT("aurora"); });
	TestEqual(TEXT("Aurora viser fire elementer"), MenyFigurer::GetElements(Selection, Aurora).Num(), 4);
	for (const EHordeElement Element : MenyFigurer::GetElements(Selection, Aurora))
	{
		MenyFigurer::SetElement(Selection, Aurora, Element);
		const TArray<FMenyEvne> Abilities = MenyFigurer::GetAbilities(Selection, Aurora);
		const FString Trail = MenyFigurer::GetElementName(Element) + TEXT(" Trail");
		TestTrue(TEXT("Evnene foelger elementet"), Abilities.ContainsByPredicate([&Trail](const FMenyEvne& Ability) { return Ability.Name == Trail; }));
		TestFalse(TEXT("Ingen plassholder synes"), Abilities.ContainsByPredicate([](const FMenyEvne& Ability) { return Ability.Name.Contains(TEXT("{")); }));
	}
	TestFalse(TEXT("En ukjent figur faar ikke element"), MenyFigurer::SetElement(Selection, Figures.Num(), EHordeElement::Fire));
	TestEqual(TEXT("En ukjent figur har ingen vaapen"), MenyFigurer::GetWeapons(Selection, INDEX_NONE).Num(), 0);
	return true;
}

#endif

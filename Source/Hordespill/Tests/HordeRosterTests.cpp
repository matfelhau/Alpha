#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HordeRoster.h"
#include "IldriFigure.h"
#include "IldriPawn.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRosterListTest, "Hordespill.Figurer.ListenErKomplett", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRosterListTest::RunTest(const FString&)
{
	const UHordeRoster& Roster = UHordeRoster::Get();
	TSet<FName> Ids;
	for (const FHordeCharacter& Character : Roster.GetCharacters())
	{
		TestFalse(TEXT("har id"), Character.Id.IsNone());
		TestFalse(Character.Id.ToString() + TEXT(" finnes bare en gang"), Ids.Contains(Character.Id));
		TestFalse(Character.Id.ToString() + TEXT(" har navn"), Character.Name.IsEmpty());
		TestTrue(Character.Id.ToString() + TEXT(" har evner"), Character.Abilities.Num() > 0);
		TestTrue(Character.Id.ToString() + TEXT(" har hoeyde"), Character.Height > 100.f && Character.Height < 400.f);
		Ids.Add(Character.Id);
	}
	const FHordeCharacter* Aurora = Roster.Find(TEXT("aurora"));
	const FHordeCharacter* Lyric = Roster.Find(TEXT("lyric"));
	const FHordeCharacter* Juniper = Roster.Find(TEXT("juniper"));
	if (!TestTrue(TEXT("Aurora, Lyric og Juniper finnes"), Aurora && Lyric && Juniper)) { return false; }
	TestTrue(TEXT("Aurora er Fire"), Aurora->Element == EHordeElement::Fire);
	TestTrue(TEXT("Lyric er Sound"), Lyric->Element == EHordeElement::Sound);
	TestTrue(TEXT("Juniper er Bloom"), Juniper->Element == EHordeElement::Bloom);
	TestEqual(TEXT("Lyrics vaapen"), Lyric->Weapon.Name, FString(TEXT("Heartbreaker")));
	TestEqual(TEXT("Junipers vaapen"), Juniper->Weapon.Name, FString(TEXT("Last Harvest")));
	TestTrue(TEXT("Aurora kan alltid spilles"), UHordeRoster::IsPlayable(*Aurora));
	TestNull(TEXT("ukjent id"), Roster.Find(TEXT("finnes-ikke")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRosterPlayableTest, "Hordespill.Figurer.LaastUtenModellEllerEvner", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRosterPlayableTest::RunTest(const FString&)
{
	FHordeCharacter Character;
	Character.Model = TEXT("/Game/Finnes/Ikke");
	TestFalse(TEXT("uten evner og modell"), UHordeRoster::IsPlayable(Character));
	Character.bReady = true;
	TestFalse(TEXT("uten modell"), UHordeRoster::IsPlayable(Character));
	Character.bStandIn = true;
	TestTrue(TEXT("med reservefigur"), UHordeRoster::IsPlayable(Character));
	Character.bReady = false;
	TestFalse(TEXT("reservefigur uten evner"), UHordeRoster::IsPlayable(Character));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRosterSelectTest, "Hordespill.Figurer.ValgAvFigur", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRosterSelectTest::RunTest(const FString&)
{
	UGameInstance* Game = NewObject<UGameInstance>(GEngine);
	UHordeSelection* Selection = NewObject<UHordeSelection>(Game);
	int32 Changes = 0;
	Selection->OnSelectionChanged.AddLambda([&Changes](const FHordeCharacter&) { ++Changes; });
	TestTrue(TEXT("noen er valgt fra start"), UHordeRoster::IsPlayable(Selection->GetSelected()));
	TestFalse(TEXT("ukjent figur"), Selection->SelectCharacter(TEXT("finnes-ikke")));
	TestEqual(TEXT("ingen endring"), Changes, 0);
	TestTrue(TEXT("Aurora kan velges"), Selection->SelectCharacter(TEXT("aurora")));
	TestTrue(TEXT("samme figur igjen"), Selection->SelectCharacter(TEXT("aurora")));
	TestEqual(TEXT("ett varsel"), Changes, 1);
	for (const FHordeCharacter& Character : UHordeRoster::Get().GetCharacters())
	{
		TestEqual(Character.Id.ToString() + TEXT(" kan velges bare naar den kan spilles"), Selection->SelectCharacter(Character.Id), UHordeRoster::IsPlayable(Character));
	}
	TestFalse(TEXT("ingen runde uten kart"), Selection->StartRun(TEXT("aurora")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRosterSimpleFigureTest, "Hordespill.Figurer.ReservefigurenErstattes", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRosterSimpleFigureTest::RunTest(const FString&)
{
	const FHordeCharacter* Aurora = UHordeRoster::Get().Find(TEXT("aurora"));
	const FHordeCharacter* Lyric = UHordeRoster::Get().Find(TEXT("lyric"));
	if (!TestTrue(TEXT("Aurora og Lyric finnes"), Aurora && Lyric)) { return false; }
	UGameInstance* Game = NewObject<UGameInstance>(GEngine);
	Game->InitializeStandalone();
	UWorld* World = Game->GetWorld();
	AIldriPawn* Pawn = World->SpawnActor<AIldriPawn>();
	if (TestNotNull(TEXT("spilleren"), Pawn))
	{
		auto CountParts = [Pawn]() { TInlineComponentArray<USceneComponent*> Parts(Pawn); return Parts.Num(); };
		Pawn->ShowCharacter(*Aurora, true);
		TestTrue(TEXT("reservefiguren vises naar modellen ikke kan bygges"), Pawn->IsShowingSimple());
		const int32 Simple = CountParts();
		Pawn->ShowCharacter(*Lyric, true);
		TestEqual(TEXT("ingen gamle deler blir igjen"), CountParts(), Simple);

		// Kan en modell bygges paa denne maskinen, skal den overta etter reservefiguren.
		UIldriFigure* Probe = NewObject<UIldriFigure>(Pawn);
		Probe->SetupAttachment(Pawn->GetRootComponent());
		Probe->RegisterComponent();
		const bool bCanBuild = Probe->Build(*Lyric);
		if (!bCanBuild) { AddInfo(TEXT("Verken modell eller mannequin finnes her, saa overgangen til en modell er ikke proevd")); }
		Pawn->ShowCharacter(*Lyric, false);
		TestEqual(TEXT("reservefiguren er borte naar modellen virker"), Pawn->IsShowingSimple(), !bCanBuild);
	}
	Game->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif

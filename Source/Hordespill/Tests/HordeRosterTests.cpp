#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "HordeRoster.h"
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

#endif

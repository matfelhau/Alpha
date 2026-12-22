#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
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
	TestEqual(TEXT("Lyrics vaapen"), Lyric->DefaultWeapon, FName(TEXT("heartbreaker")));
	TestEqual(TEXT("Junipers vaapen"), Juniper->DefaultWeapon, FName(TEXT("last-harvest")));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponListTest, "Hordespill.Figurer.VaapenlistenErKomplett", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FWeaponListTest::RunTest(const FString&)
{
	const UHordeRoster& Roster = UHordeRoster::Get();
	TSet<FName> Ids;
	for (const FHordeWeapon& Weapon : Roster.GetWeapons())
	{
		TestFalse(TEXT("har id"), Weapon.Id.IsNone());
		TestFalse(Weapon.Id.ToString() + TEXT(" finnes bare en gang"), Ids.Contains(Weapon.Id));
		TestFalse(Weapon.Id.ToString() + TEXT(" har navn"), Weapon.Name.IsEmpty());
		TestFalse(Weapon.Id.ToString() + TEXT(" har modell"), Weapon.Model.IsEmpty());
		TestTrue(Weapon.Id.ToString() + TEXT(" har grepet paa selve vaapenet"), Weapon.Grip.GetAbsMax() <= 0.5);
		Ids.Add(Weapon.Id);
	}
	TestTrue(TEXT("Heartbreaker og Last Harvest finnes"), Ids.Contains(TEXT("heartbreaker")) && Ids.Contains(TEXT("last-harvest")));
	for (const FHordeCharacter& Character : Roster.GetCharacters())
	{
		TestTrue(Character.Id.ToString() + TEXT(" har et vaapen som finnes, eller ikke noe"), Character.DefaultWeapon.IsNone() || Roster.FindWeapon(Character.DefaultWeapon));
		TestFalse(Character.Id.ToString() + TEXT(" har haandfeste"), Character.Hand.Bone.IsNone());
		// Modellene ligger utenfor git.
		if (!UHordeRoster::HasModel(Character)) { continue; }
		const USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Character.Model);
		if (!TestNotNull(Character.Id.ToString() + TEXT(" har modell"), Mesh)) { continue; }
		TestTrue(Character.Id.ToString() + TEXT(" har benet i haandfestet"), Mesh->GetRefSkeleton().FindBoneIndex(Character.Hand.Bone) != INDEX_NONE);
	}
	TestNull(TEXT("ukjent vaapen"), Roster.FindWeapon(TEXT("finnes-ikke")));
	TestNull(TEXT("tom id"), Roster.FindWeapon(FName()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSwapTest, "Hordespill.Figurer.VaapenKanByttes", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FWeaponSwapTest::RunTest(const FString&)
{
	const FName Aurora(TEXT("aurora"));
	const FName Lyric(TEXT("lyric"));
	const FName Juniper(TEXT("juniper"));
	const FName Guitar(TEXT("heartbreaker"));
	const FName Scythe(TEXT("last-harvest"));
	UHordeSelection* Selection = NewObject<UHordeSelection>(NewObject<UGameInstance>(GEngine));
	TArray<TPair<FName, FName>> Changes;
	Selection->OnWeaponChanged.AddLambda([&Changes](FName Who, FName What) { Changes.Emplace(Who, What); });
	auto Held = [Selection](FName Who) { const FHordeWeapon* Weapon = Selection->GetWeapon(Who); return Weapon ? Weapon->Id : FName(); };

	TestEqual(TEXT("Lyric starter med gitaren"), Held(Lyric), Guitar);
	TestEqual(TEXT("Aurora starter uten"), Held(Aurora), FName());
	TestEqual(TEXT("alle kan bruke alt"), Selection->GetWeaponsFor(Aurora).Num(), UHordeRoster::Get().GetWeapons().Num());

	TestTrue(TEXT("Lyric faar ljaaen"), Selection->EquipWeapon(Lyric, Scythe));
	TestEqual(TEXT("hun holder den"), Held(Lyric), Scythe);
	TestEqual(TEXT("Juniper er uendret"), Held(Juniper), Scythe);
	TestTrue(TEXT("Juniper faar gitaren"), Selection->EquipWeapon(Juniper, Guitar));
	TestEqual(TEXT("Lyric er uendret"), Held(Lyric), Scythe);
	TestTrue(TEXT("samme vaapen igjen"), Selection->EquipWeapon(Juniper, Guitar));
	TestTrue(TEXT("Aurora kan ogsaa faa et"), Selection->EquipWeapon(Aurora, Guitar));
	TestEqual(TEXT("ett varsel per endring"), Changes.Num(), 3);

	TestFalse(TEXT("ukjent vaapen"), Selection->EquipWeapon(Lyric, TEXT("finnes-ikke")));
	TestEqual(TEXT("Lyric faar sitt eget tilbake"), Held(Lyric), Guitar);
	TestFalse(TEXT("ukjent vaapen paa Aurora"), Selection->EquipWeapon(Aurora, TEXT("finnes-ikke")));
	TestEqual(TEXT("Aurora staar uten igjen"), Held(Aurora), FName());
	TestTrue(TEXT("varselet sier hvem og hva"), Changes.Num() == 5 && Changes[3].Key == Lyric && Changes[3].Value == Guitar && Changes[4].Value.IsNone());
	TestFalse(TEXT("ukjent figur"), Selection->EquipWeapon(TEXT("finnes-ikke"), Guitar));
	TestNull(TEXT("ukjent figur holder ikke noe"), Selection->GetWeapon(TEXT("finnes-ikke")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FElementChoiceTest, "Hordespill.Figurer.ElementKanVelges", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FElementChoiceTest::RunTest(const FString&)
{
	const FName Aurora(TEXT("aurora"));
	const FName Lyric(TEXT("lyric"));
	const FName Juniper(TEXT("juniper"));
	UHordeSelection* Selection = NewObject<UHordeSelection>(NewObject<UGameInstance>(GEngine));
	int32 Changes = 0;
	Selection->OnElementChanged.AddLambda([&](FName Who, EHordeElement What)
	{
		++Changes;
		TestTrue(TEXT("varselet sier hvem og hva"), Who == Aurora && What == Selection->GetElement(Aurora));
	});
	TestTrue(TEXT("Aurora starter med Fire"), Selection->GetElement(Aurora) == EHordeElement::Fire);
	TestEqual(TEXT("Aurora kan velge mellom tre"), Selection->GetElementsFor(Aurora).Num(), 3);
	TestTrue(TEXT("Aurora velger Sound"), Selection->SetElement(Aurora, EHordeElement::Sound));
	TestTrue(TEXT("samme igjen"), Selection->SetElement(Aurora, EHordeElement::Sound));
	TestTrue(TEXT("Sound er valgt"), Selection->GetElement(Aurora) == EHordeElement::Sound);
	TestEqual(TEXT("ett varsel"), Changes, 1);
	TestFalse(TEXT("et element som ikke finnes"), Selection->SetElement(Aurora, static_cast<EHordeElement>(250)));
	TestTrue(TEXT("valget staar"), Selection->GetElement(Aurora) == EHordeElement::Sound);

	TestFalse(TEXT("Lyric kan ikke bytte"), Selection->SetElement(Lyric, EHordeElement::Fire));
	TestFalse(TEXT("Juniper kan ikke bytte"), Selection->SetElement(Juniper, EHordeElement::Sound));
	TestTrue(TEXT("Lyric er Sound"), Selection->GetElement(Lyric) == EHordeElement::Sound && Selection->GetElementsFor(Lyric).Num() == 1);
	TestTrue(TEXT("Juniper er Bloom"), Selection->GetElement(Juniper) == EHordeElement::Bloom && Selection->GetElementsFor(Juniper).Num() == 1);
	TestFalse(TEXT("ukjent figur"), Selection->SetElement(TEXT("finnes-ikke"), EHordeElement::Fire));
	TestEqual(TEXT("ingen flere varsler"), Changes, 1);
	return true;
}

#endif

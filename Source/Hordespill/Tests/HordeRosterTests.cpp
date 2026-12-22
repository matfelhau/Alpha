#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Evner/TeamSim.h"
#include "HordeRoster.h"
#include "IldriFigure.h"
#include "IldriPawn.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Et valg med ett ekstra vaapen per type, som ikke finnes i spillet. */
struct FRosterTestAccess
{
	static inline const TArray<EHordeHold> Holds = { EHordeHold::OneHand, EHordeHold::Pole, EHordeHold::Guitar, EHordeHold::Staff,
		EHordeHold::TwinBlades, EHordeHold::Fan, EHordeHold::Parasol, EHordeHold::Quill };

	static UHordeSelection* MakeSelection(bool bByType)
	{
		UHordeRoster* Roster = NewObject<UHordeRoster>();
		Roster->bWeaponsByType = bByType;
		for (const EHordeHold Hold : Holds)
		{
			FHordeWeapon Weapon;
			Weapon.Id = FName(*FString::Printf(TEXT("test-%d"), static_cast<int32>(Hold)));
			Weapon.Hold = Hold;
			Weapon.Stats.Damage = 2.f;
			Weapon.SignatureOf = Hold == EHordeHold::Guitar ? FName(TEXT("lyric")) : FName();
			Weapon.SignatureBonus.Damage = 1.5f;
			Weapon.SignatureBonus.Area = 1.25f;
			Roster->Weapons.Add(Weapon);
		}
		UHordeSelection* Selection = NewObject<UHordeSelection>(NewObject<UGameInstance>(GEngine));
		Selection->TestRoster = Roster;
		return Selection;
	}
};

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
		TestTrue(Character.Id.ToString() + TEXT(" har evner, om de er bestemt"), Character.bUndecided || Character.Abilities.Num() > 0);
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
	TestEqual(TEXT("Auroras vaapen"), Aurora->DefaultWeapon, FName(TEXT("first-light")));
	TestTrue(TEXT("Aurora kan alltid spilles"), UHordeRoster::IsPlayable(*Aurora));
	TestTrue(TEXT("Figuren paa forsiden er tom eller i listen"), Roster.GetCover().IsNone() || Roster.Find(Roster.GetCover()) != nullptr);
	FHordeCharacter Undecided = *Aurora;
	Undecided.bUndecided = true;
	TestFalse(TEXT("En figur uten bestemte evner kan ikke spilles"), UHordeRoster::IsPlayable(Undecided));
	Undecided.bTrial = true;
	TestTrue(TEXT("Med laant angrep kan den proeves"), UHordeRoster::IsPlayable(Undecided));
	Undecided.bReady = false;
	TestFalse(TEXT("Men ikke foer angrepet virker"), UHordeRoster::IsPlayable(Undecided));
	for (const TCHAR* Id : { TEXT("tamsin"), TEXT("clementine") })
	{
		const FHordeCharacter* New = Roster.Find(Id);
		if (!TestNotNull(FString(Id) + TEXT(" finnes"), New)) { continue; }
		TestFalse(FString(Id) + TEXT(" har egne evner"), New->bUndecided);
		TestEqual(FString(Id) + TEXT(" har angrep, Q og E"), New->Abilities.Num(), 3);
		TestEqual(FString(Id) + TEXT(" kan hjelpe i laget"), TeamRules::GetAssist(New->Abilities).IsNone(), false);
	}
	for (const TCHAR* Id : { TEXT("isolde"), TEXT("sable") })
	{
		const FHordeCharacter* New = Roster.Find(Id);
		if (!TestNotNull(FString(Id) + TEXT(" finnes"), New)) { continue; }
		TestTrue(FString(Id) + TEXT(" er ikke bestemt"), New->bUndecided);
		TestTrue(FString(Id) + TEXT(" har et angrep hvis hun kan proeves"), !New->bTrial || New->Abilities.Num() > 0);
		TestEqual(FString(Id) + TEXT(" spilles bare naar modellen er importert"), UHordeRoster::IsPlayable(*New), New->bReady && New->bTrial && UHordeRoster::HasModel(*New));
	}
	const FHordeCharacter* Odette = Roster.Find(TEXT("odette"));
	TestTrue(TEXT("Odette vises, men kan ikke spilles ennaa"), Odette && Odette->bUndecided && !UHordeRoster::IsPlayable(*Odette));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRosterRevealTest, "Hordespill.Figurer.PositurVedTrekk", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FRosterRevealTest::RunTest(const FString& Parameters)
{
	FHordeCharacter Character;
	TestTrue(TEXT("Uten Idle finnes ingen positur"), UHordeRoster::GetRevealPath(Character).IsEmpty());
	Character.Idle = TEXT("/Game/Figur/V9/Anim_Armature_Idle");
	TestEqual(TEXT("Ligger ved siden av Idle"), UHordeRoster::GetRevealPath(Character), FString(TEXT("/Game/Figur/V9/Anim_Armature_Reveal")));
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
		TestTrue(Weapon.Id.ToString() + TEXT(" har 3 til 5 stjerner"), Weapon.Rarity >= 3 && Weapon.Rarity <= 5);
		TestTrue(Weapon.Id.ToString() + TEXT(" har gyldige verdier"), FMath::Min3(Weapon.Stats.Damage, Weapon.Stats.AttackSpeed, Weapon.Stats.Area) > 0.f);
		if (!Weapon.SignatureOf.IsNone())
		{
			const FHordeCharacter* Owner = Roster.Find(Weapon.SignatureOf);
			TestTrue(Weapon.Id.ToString() + TEXT(" er signaturen til en figur som finnes og kan holde det"), Owner && Owner->WeaponType == Weapon.Hold);
		}
		Ids.Add(Weapon.Id);
	}
	TestTrue(TEXT("Heartbreaker og Last Harvest finnes"), Ids.Contains(TEXT("heartbreaker")) && Ids.Contains(TEXT("last-harvest")));
	TestTrue(TEXT("de tre firestjernersvaapnene finnes"), Ids.Contains(TEXT("dawnless")) && Ids.Contains(TEXT("garage-days")) && Ids.Contains(TEXT("wayside")));
	for (const FHordeCharacter& Character : Roster.GetCharacters())
	{
		TestTrue(Character.Id.ToString() + TEXT(" har et vaapen som finnes, eller ikke noe"), Character.DefaultWeapon.IsNone() || (Roster.FindWeapon(Character.DefaultWeapon) && Roster.FindWeapon(Character.DefaultWeapon)->Hold == Character.WeaponType));
		TestFalse(Character.Id.ToString() + TEXT(" har haandfeste"), Character.Hand.Bone.IsNone());
		// Modellene ligger utenfor git.
		if (!UHordeRoster::HasModel(Character)) { continue; }
		const USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Character.Model);
		if (!TestNotNull(Character.Id.ToString() + TEXT(" har modell"), Mesh)) { continue; }
		TestTrue(Character.Id.ToString() + TEXT(" har benet i haandfestet"), Mesh->GetRefSkeleton().FindBoneIndex(Character.Hand.Bone) != INDEX_NONE);
	}
	const TPair<const TCHAR*, const TCHAR*> Signatures[] = { { TEXT("isolde"), TEXT("winters-vow") }, { TEXT("tamsin"), TEXT("ember-waltz") },
		{ TEXT("sable"), TEXT("nightshade") }, { TEXT("clementine"), TEXT("sunday-best") }, { TEXT("odette"), TEXT("last-word") } };
	for (const TPair<const TCHAR*, const TCHAR*>& Pair : Signatures)
	{
		const FHordeCharacter* Owner = Roster.Find(Pair.Key);
		const FHordeWeapon* Weapon = Roster.FindWeapon(Pair.Value);
		TestTrue(FString(Pair.Key) + TEXT(" starter med sitt eget signaturvaapen"), Owner && Weapon && Weapon->SignatureOf == Owner->Id && Owner->DefaultWeapon == Weapon->Id && Weapon->Rarity == 5);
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
	const FName OtherSword(TEXT("test-0"));
	const FName OtherScythe(TEXT("test-1"));
	const FName OtherGuitar(TEXT("test-2"));
	UHordeSelection* Selection = FRosterTestAccess::MakeSelection(true);
	TArray<TPair<FName, FName>> Changes;
	Selection->OnWeaponChanged.AddLambda([&Changes](FName Who, FName What) { Changes.Emplace(Who, What); });
	auto Held = [Selection](FName Who) { const FHordeWeapon* Weapon = Selection->GetWeapon(Who); return Weapon ? Weapon->Id : FName(); };

	TestEqual(TEXT("Lyric starter med gitaren"), Held(Lyric), Guitar);
	TestTrue(TEXT("Lyric bytter gitar"), Selection->EquipWeapon(Lyric, OtherGuitar));
	TestEqual(TEXT("hun holder den nye"), Held(Lyric), OtherGuitar);
	TestEqual(TEXT("Juniper er uendret"), Held(Juniper), Scythe);
	TestTrue(TEXT("Juniper bytter ljaa"), Selection->EquipWeapon(Juniper, OtherScythe));
	TestEqual(TEXT("Lyric er uendret"), Held(Lyric), OtherGuitar);
	TestTrue(TEXT("samme vaapen igjen"), Selection->EquipWeapon(Juniper, OtherScythe));
	TestEqual(TEXT("ett varsel per endring"), Changes.Num(), 2);

	TestFalse(TEXT("feil type"), Selection->EquipWeapon(Lyric, Scythe));
	TestEqual(TEXT("feil type endrer ingenting"), Held(Lyric), OtherGuitar);
	TestFalse(TEXT("ukjent vaapen"), Selection->EquipWeapon(Lyric, TEXT("finnes-ikke")));
	TestEqual(TEXT("Lyric faar sitt eget tilbake"), Held(Lyric), Guitar);
	TestTrue(TEXT("varselet sier hvem og hva"), Changes.Num() == 3 && Changes[2].Key == Lyric && Changes[2].Value == Guitar);

	TestTrue(TEXT("Aurora kan faa et sverd"), Selection->EquipWeapon(Aurora, OtherSword));
	TestEqual(TEXT("hun holder det"), Held(Aurora), OtherSword);
	TestFalse(TEXT("ukjent figur"), Selection->EquipWeapon(TEXT("finnes-ikke"), Guitar));
	TestNull(TEXT("ukjent figur holder ikke noe"), Selection->GetWeapon(TEXT("finnes-ikke")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponRuleTest, "Hordespill.Figurer.HvemKanBrukeHva", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FWeaponRuleTest::RunTest(const FString&)
{
	const UHordeRoster& Roster = UHordeRoster::Get();
	const UHordeSelection* ByType = FRosterTestAccess::MakeSelection(true);
	const UHordeSelection* Free = FRosterTestAccess::MakeSelection(false);
	for (const FHordeCharacter& Character : Roster.GetCharacters())
	{
		const TArray<const FHordeWeapon*> Own = ByType->GetWeaponsFor(Character.Id);
		TestTrue(Character.Id.ToString() + TEXT(" har minst testvaapenet"), Own.Num() >= 1);
		for (const FHordeWeapon* Weapon : Own) { TestTrue(TEXT("bare egen type"), Weapon->Hold == Character.WeaponType); }
		TestEqual(TEXT("fritt valg gir alle"), Free->GetWeaponsFor(Character.Id).Num(), Roster.GetWeapons().Num() + FRosterTestAccess::Holds.Num());
	}
	TestTrue(TEXT("spillet bruker egen type"), Roster.bWeaponsByType);
	TestFalse(TEXT("vaapen vises ikke paa figurene"), Roster.bShowWeapons);
	TestEqual(TEXT("ukjent figur faar ingen"), Free->GetWeaponsFor(TEXT("finnes-ikke")).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSignatureTest, "Hordespill.Figurer.SignaturbonusBareForRiktigFigur", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FWeaponSignatureTest::RunTest(const FString&)
{
	const FName Lyric(TEXT("lyric"));
	const FName Juniper(TEXT("juniper"));
	const FName Guitar(TEXT("test-2"));
	UHordeSelection* Selection = FRosterTestAccess::MakeSelection(false);
	TestTrue(TEXT("Heartbreaker er Lyrics"), Selection->IsSignature(Lyric, TEXT("heartbreaker")));
	TestTrue(TEXT("Last Harvest er Junipers"), Selection->IsSignature(Juniper, TEXT("last-harvest")));
	TestFalse(TEXT("ikke omvendt"), Selection->IsSignature(Juniper, TEXT("heartbreaker")));
	TestFalse(TEXT("vanlig vaapen er ingens"), Selection->IsSignature(FName(), TEXT("test-0")));

	TestEqual(TEXT("Lyric faar bonus"), Selection->GetWeaponStats(Lyric, Guitar).Damage, 3.f);
	TestEqual(TEXT("ogsaa paa omraadet"), Selection->GetWeaponStats(Lyric, Guitar).Area, 1.25f);
	TestEqual(TEXT("Juniper faar bare vaapenet"), Selection->GetWeaponStats(Juniper, Guitar).Damage, 2.f);
	TestEqual(TEXT("uendret omraade"), Selection->GetWeaponStats(Juniper, Guitar).Area, 1.f);
	Selection->EquipWeapon(Lyric, Guitar);
	TestEqual(TEXT("det hun holder, teller"), Selection->GetWeaponStats(Lyric).Damage, 3.f);
	TestEqual(TEXT("uten vaapen er alt 1"), Selection->GetWeaponStats(TEXT("finnes-ikke")).Damage, 1.f);
	// Balansen er ikke bestemt ennaa.
	for (const FHordeWeapon& Weapon : UHordeRoster::Get().GetWeapons())
	{
		const FHordeWeaponStats Total = Weapon.Stats * Weapon.SignatureBonus;
		TestTrue(Weapon.Id.ToString() + TEXT(" endrer ikke angrepet"), Total.Damage == 1.f && Total.AttackSpeed == 1.f && Total.Area == 1.f);
	}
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
	TestEqual(TEXT("Aurora kan velge mellom sju"), Selection->GetElementsFor(Aurora).Num(), 7);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRosterMenuChoiceTest, "Hordespill.Figurer.ValgVisesUtenNyRunde", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRosterMenuChoiceTest::RunTest(const FString&)
{
	UGameInstance* Game = NewObject<UGameInstance>(GEngine);
	Game->InitializeStandalone();
	UWorld* World = Game->GetWorld();
	UHordeSelection* Selection = Game->GetSubsystem<UHordeSelection>();
	AIldriPawn* Pawn = World->SpawnActor<AIldriPawn>();
	if (TestNotNull(TEXT("valget"), Selection) && TestNotNull(TEXT("spilleren"), Pawn))
	{
		if (!Pawn->HasActorBegunPlay()) { Pawn->DispatchBeginPlay(); }
		const float Health = Pawn->GetHealth();
		for (const TCHAR* Id : { TEXT("lyric"), TEXT("juniper"), TEXT("aurora") })
		{
			// Uten modellene paa maskinen kan ikke alle velges.
			if (!Selection->SelectCharacter(Id)) { AddInfo(FString(Id) + TEXT(" mangler modellen")); continue; }
			TestEqual(TEXT("figuren som vises"), Pawn->GetShownId(), FName(Id));
		}
		for (const EHordeElement Element : { EHordeElement::Bloom, EHordeElement::Fire })
		{
			const USceneComponent* Before = Pawn->FindComponentByClass<UIldriFigure>();
			TestTrue(TEXT("elementet kan velges"), Selection->SetElement(TEXT("aurora"), Element));
			TestTrue(TEXT("figuren bygges ikke paa nytt for et nytt element"), Pawn->FindComponentByClass<UIldriFigure>() == Before);
			Pawn->ResetForRun();
			TestTrue(TEXT("elementet gjelder fra neste runde"), Pawn->GetElement() == Element);
		}
		TestEqual(TEXT("livet er uendret"), Pawn->GetHealth(), Health);
	}
	Game->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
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

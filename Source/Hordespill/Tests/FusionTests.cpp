#include "../ChordSim.h"
#include "../HordeRoster.h"
#include "../Meny/MenyActor.h"
#include "../Meny/RundeLogg.h"
#include "../Upgrades/FusionRules.h"
#include "../Upgrades/HordeUpgrades.h"
#include "../Weapons/WaveSim.h"
#include "../Weapons/WeaponSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace FusionTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	int32 CountFusions(const TArray<FUpgradeOffer>& Offer)
	{
		int32 Count = 0;
		for (const FUpgradeOffer& Entry : Offer) { Count += Entry.bFusion ? 1 : 0; }
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionOfferTest, "Hordespill.Fusion.KommerNaarKortetErPaaTopp", FusionTest::Flags)
bool FFusionOfferTest::RunTest(const FString&)
{
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.SetFusion(EHordeUpgrade::Power);
		Sim.Give(EHordeUpgrade::Power, UpgradeRules::MaxLevel - 1);
		Sim.AddLevels(1);
		TestEqual(TEXT("Ikke foer kortet er paa topp"), FusionTest::CountFusions(Sim.GetOffer()), 0);
		Sim.DropChoices();
		Sim.Give(EHordeUpgrade::Power, 1);
		Sim.AddLevels(3);
		const FUpgradeOffer First = Sim.GetOffer()[0];
		TestTrue(TEXT("Foerst i tilbudet, med fem stjerner"), First.bFusion && First.Stars == 5);
		TestEqual(TEXT("Sammen med to vanlige kort"), Sim.GetOffer().Num(), UpgradeRules::CardsPerOffer);
		TestEqual(TEXT("Bare en"), FusionTest::CountFusions(Sim.GetOffer()), 1);
		FUpgradeOffer Taken;
		Sim.Choose(1, Taken);
		TestTrue(TEXT("Den kommer igjen til den er tatt"), Sim.GetOffer()[0].bFusion && !Sim.IsFused());
		Sim.Choose(0, Taken);
		TestTrue(TEXT("Tatt"), Taken.bFusion && Sim.IsFused());
		TestEqual(TEXT("Kortet den bygger paa, beholder nivaaet"), Sim.GetTaken(EHordeUpgrade::Power), UpgradeRules::MaxLevel);
		TestEqual(TEXT("Kommer ikke to ganger"), FusionTest::CountFusions(Sim.GetOffer()), 0);
		Sim.Reset(Seed);
		TestFalse(TEXT("Ny runde starter uten"), Sim.IsFused());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionNoneTest, "Hordespill.Fusion.AldriUtenRiktigVaapen", FusionTest::Flags)
bool FFusionNoneTest::RunTest(const FString&)
{
	FUpgradeSim Sim;
	Sim.Reset(5);
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Mend); ++Index) { Sim.Give(static_cast<EHordeUpgrade>(Index), UpgradeRules::MaxLevel); }
	Sim.AddLevels(1);
	TestEqual(TEXT("Ikke i valget"), FusionTest::CountFusions(Sim.GetOffer()), 0);
	TestEqual(TEXT("Ikke i kisten"), FusionTest::CountFusions(Sim.GrantRandom(5)), 0);
	TestEqual(TEXT("Annet vaapen"), FusionRules::Find(TEXT("aurora"), TEXT("dawnless")).Num(), 0);
	TestEqual(TEXT("Annen figur"), FusionRules::Find(TEXT("lyric"), TEXT("first-light")).Num(), 0);
	TestEqual(TEXT("Uten vaapen"), FusionRules::Find(TEXT("aurora"), FName()).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionChestTest, "Hordespill.Fusion.KanKommeIKisten", FusionTest::Flags)
bool FFusionChestTest::RunTest(const FString&)
{
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.SetFusion(EHordeUpgrade::Tempo);
		Sim.Give(EHordeUpgrade::Tempo, UpgradeRules::MaxLevel);
		const TArray<FUpgradeOffer> Gifts = Sim.GrantRandom(3);
		TestTrue(TEXT("Tre gaver, og Fusion er en av dem"), Gifts.Num() == 3 && FusionTest::CountFusions(Gifts) == 1 && Sim.IsFused());
		TestEqual(TEXT("Den neste kisten har den ikke"), FusionTest::CountFusions(Sim.GrantRandom(5)), 0);

		// Ligger kortet alt i et valg, gir ikke kisten det samme.
		Sim.Reset(Seed);
		Sim.SetFusion(EHordeUpgrade::Tempo);
		Sim.Give(EHordeUpgrade::Tempo, UpgradeRules::MaxLevel);
		Sim.AddLevels(1);
		TestEqual(TEXT("Valget beholder den"), FusionTest::CountFusions(Sim.GrantRandom(3)), 0);
		TestEqual(TEXT("og viser den fortsatt"), FusionTest::CountFusions(Sim.GetOffer()), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionAttackTest, "Hordespill.Fusion.HverFigurFaarSitt", FusionTest::Flags)
bool FFusionAttackTest::RunTest(const FString&)
{
	FWeaponSim Aurora;
	Aurora.Reset(EWeaponEffect::FirstHit, true);
	FWeaponSim Lyric;
	Lyric.Reset(EWeaponEffect::WideFourth, true);
	FWeaponSim Juniper;
	Juniper.Reset(EWeaponEffect::Execute, true);
	TestTrue(TEXT("Uten Fusion er angrepet vanlig"), !Aurora.NextAttack().bWave && Lyric.NextAttack().Echoes == 0 && !Juniper.NextAttack().bFullCircle);
	Aurora.SetFusion(EHordeFusion::Daybreak);
	Lyric.SetFusion(EHordeFusion::WallOfSound);
	Juniper.SetFusion(EHordeFusion::WildGarden);
	for (int32 Number = 0; Number < 6; ++Number)
	{
		const FWeaponAttack Sweep = Aurora.NextAttack();
		TestTrue(TEXT("Daybreak: boelge rundt fra hvert sveip"), Sweep.bWave && Sweep.bWaveAround && !Sweep.bFullCircle);
		TestEqual(TEXT("Wall of Sound: to ekko fra hver ring"), Lyric.NextAttack().Echoes, 2);
		const FWeaponAttack Reap = Juniper.NextAttack();
		TestTrue(TEXT("Wild Garden: rundt og lenger"), Reap.bFullCircle && Reap.Area > 1.3f);
	}
	TestEqual(TEXT("Vaapeneffekten virker fortsatt"), Juniper.GetHitBonus().ExecuteBelow, WeaponRules::ExecuteBelow);
	Aurora.Reset(EWeaponEffect::FirstHit, true);
	TestFalse(TEXT("Ny runde starter uten"), Aurora.NextAttack().bWave);

	FWaveSim Wave;
	Wave.Reset();
	Wave.Launch(FVector2f(0.f, 0.f), 0.f, UE_TWO_PI, 300.f, 1.f);
	Wave.Step(WaveNumbers::LifeTime);
	TestTrue(TEXT("Boelgen treffer bak og paa sidene"), Wave.Reaches(FVector2f(-450.f, 0.f), 30.f) && Wave.Reaches(FVector2f(0.f, 450.f), 30.f) && Wave.Reaches(FVector2f(0.f, -450.f), 30.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionChoiceTest, "Hordespill.Fusion.ToAaVelgeMellomMedSammeKrav", FusionTest::Flags)
bool FFusionChoiceTest::RunTest(const FString&)
{
	for (const FFusionRecipe& Recipe : FusionRules::GetRecipes())
	{
		const TArray<const FFusionRecipe*> Choices = FusionRules::Find(Recipe.Character, Recipe.Weapon);
		if (!TestEqual(TEXT("To til hver"), Choices.Num(), 2)) { continue; }
		TestTrue(TEXT("Samme kort paa topp, ulik virkning"), Choices[0]->Needs == Choices[1]->Needs && Choices[0]->Fusion != Choices[1]->Fusion);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionSecondTest, "Hordespill.Fusion.DeAndreTreffer", FusionTest::Flags)
bool FFusionSecondTest::RunTest(const FString&)
{
	FWeaponSim Aurora;
	Aurora.Reset(EWeaponEffect::FirstHit, true);
	TestEqual(TEXT("Vanlig boelge uten Fusion"), Aurora.NextAttack().WaveDamage, 1.f);
	Aurora.SetFusion(EHordeFusion::Noon);
	FWeaponSim Lyric;
	Lyric.Reset(EWeaponEffect::WideFourth, true);
	Lyric.SetFusion(EHordeFusion::Solo);
	FWeaponSim Juniper;
	Juniper.Reset(EWeaponEffect::Execute, true);
	Juniper.SetFusion(EHordeFusion::HarvestMoon);
	for (int32 Number = 1; Number <= 6; ++Number)
	{
		const FWeaponAttack Sweep = Aurora.NextAttack();
		TestTrue(TEXT("Noon: en sterk boelge framover"), Sweep.bWave && !Sweep.bWaveAround && Sweep.WaveDamage == FusionRules::NoonDamage && Sweep.Damage == 1.f);
		const float Wanted = Number % FusionRules::HeavyEvery == 0 ? FusionRules::HeavyDamage : 1.f;
		const FWeaponAttack Ring = Lyric.NextAttack();
		TestTrue(TEXT("Solo: hver tredje ring"), Ring.Damage == Wanted && Ring.Echoes == 0);
		const FWeaponAttack Reap = Juniper.NextAttack();
		TestTrue(TEXT("Harvest Moon: hvert tredje Reap"), Reap.Damage == Wanted && !Reap.bFullCircle && Reap.Area == 1.f);
	}
	// Ingen av de to skal vaere det opplagte valget: skaden over tid i det de treffer, er omtrent lik.
	const float Heavy = (FusionRules::HeavyEvery - 1 + FusionRules::HeavyDamage) / FusionRules::HeavyEvery;
	TestTrue(TEXT("Solo er ikke sterkere enn Wall of Sound"), Heavy <= 1.f + FusionRules::Echoes * FusionRules::EchoDamage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionEchoTest, "Hordespill.Fusion.EkkoeneTrefferEtterRingen", FusionTest::Flags)
bool FFusionEchoTest::RunTest(const FString&)
{
	for (const float Fps : { 5.f, 30.f, 60.f, 300.f })
	{
		FHordeSim Horde(3);
		Horde.AddEnemy(FVector2f(300.f, 0.f));
		FChordSim Sim;
		Sim.Play(FVector2f(0.f, 0.f), 0, 0.f);
		Sim.PlayEchoes(FusionRules::Echoes, FusionRules::EchoDelay, FusionRules::EchoDamage);
		TestEqual(TEXT("En ring og to ekko"), Sim.GetRings().Num(), 3);
		TestFalse(TEXT("Ekkoet synes ikke foer det starter"), FChordSim::HasStarted(Sim.GetRings()[1]));
		TArray<float> Strengths;
		for (int32 Frame = 0; Frame < Fps * 1.5f + 2.f; ++Frame)
		{
			Sim.Step(1.f / Fps, [&](FChordRing& Ring, float Radius)
			{
				Horde.HitInCircle(Ring.Center, Radius, 0.1f, 0.f, EHordeEffect::None, Ring.Struck, [&](const FHordeSimHit&) { Strengths.Add(Ring.Power); });
			});
		}
		Strengths.Sort();
		TestTrue(FString::Printf(TEXT("Tre treff ved %.0f FPS, to av dem svakere"), Fps), Strengths.Num() == 3 && Strengths[0] == FusionRules::EchoDamage && Strengths[1] == FusionRules::EchoDamage && Strengths[2] == 1.f);
		TestEqual(TEXT("Alle er borte etterpaa"), Sim.GetRings().Num(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionCardTest, "Hordespill.Fusion.AlleTreHarOppskriftOgKort", FusionTest::Flags)
bool FFusionCardTest::RunTest(const FString&)
{
	const UHordeRoster& Roster = UHordeRoster::Get();
	TestEqual(TEXT("To til hver"), FusionRules::GetRecipes().Num(), 6);
	for (const FFusionRecipe& Recipe : FusionRules::GetRecipes())
	{
		const FHordeCharacter* Character = Roster.Find(Recipe.Character);
		const FHordeWeapon* Weapon = Roster.FindWeapon(Recipe.Weapon);
		if (!TestNotNull(TEXT("Figuren finnes"), Character) || !TestNotNull(TEXT("Vaapenet finnes"), Weapon)) { continue; }
		TestTrue(TEXT("Vaapenet er signaturen hennes"), Weapon->SignatureOf == Character->Id);
		TestTrue(TEXT("Kortet kan naa toppen"), FUpgradeSim::GetMaxLevel(Recipe.Needs) > 0);
		const FMenyKort Card = UHordeUpgrades::MakeFusionCard(Recipe);
		TestTrue(TEXT("Kortet har navn, tekst og fem stjerner"), !Card.Name.IsEmpty() && !Card.Text.IsEmpty() && Card.Stars == 5);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionLogTest, "Hordespill.Fusion.TidslinjaViserKorteneSomTilbudt", FusionTest::Flags)
bool FFusionLogTest::RunTest(const FString&)
{
	FMenyKort Element = UHordeUpgrades::MakeElementCard(EHordeElement::Bloom);
	Element.Stars = 4;
	const FMenyKort Fusion = UHordeUpgrades::MakeFusionCard(FusionRules::GetRecipes()[0]);
	FMenyKort Potency = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Fire, 0);
	Potency.Stars = 3;
	FRundeLogg Log;
	for (const FMenyKort* Card : TArray<const FMenyKort*>{ &Element, &Fusion, &Potency }) { UHordeUpgrades::LogPick(Log, *Card); }
	if (!TestEqual(TEXT("Hvert valg en gang"), Log.GetPicks().Num(), 3)) { return false; }
	TestTrue(TEXT("Elementet"), Log.GetPicks()[0].Icon == Element.Icon && Log.GetPicks()[0].Stars == 4);
	TestTrue(TEXT("Fusion har sitt eget tegn, ikke grunnkortets"), Log.GetPicks()[1].Icon == TEXT("Fusion") && Log.GetPicks()[1].Stars == Fusion.Stars);
	TestTrue(TEXT("Bare Potency faar fargen til elementet"), Log.GetPicks()[2].bElement && !Log.GetPicks()[0].bElement && !Log.GetPicks()[1].bElement);
	return true;
}

#endif

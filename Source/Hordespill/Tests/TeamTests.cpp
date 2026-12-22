#include "../AbilitySim.h"
#include "../ChordSim.h"
#include "../Evner/TeamSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TeamTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FName Aurora(TEXT("aurora"));
	const FName Lyric(TEXT("lyric"));
	const FName Juniper(TEXT("juniper"));
	const FName Fourth(TEXT("fourth"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTeamPickTest, "Hordespill.Lag.HoeystToHjelpereOgAldriSegSelv", TeamTest::Flags)
bool FTeamPickTest::RunTest(const FString&)
{
	using namespace TeamTest;
	FTeamPick Team;
	TestEqual(TEXT("Tomt fra start"), Team.GetHelpers(Aurora).Num(), 0);
	TestFalse(TEXT("Ikke seg selv"), Team.Toggle(Aurora, Aurora));
	TestTrue(TEXT("Den foerste"), Team.Toggle(Lyric, Aurora));
	TestTrue(TEXT("Den andre"), Team.Toggle(Juniper, Aurora));
	TestFalse(TEXT("Fullt"), Team.Toggle(Fourth, Aurora));
	TestTrue(TEXT("I rekkefoelgen de ble valgt"), Team.GetHelpers(Aurora) == TArray<FName>({ Lyric, Juniper }));

	// Spilleren bytter til en av hjelperne.
	TestTrue(TEXT("Lyric hjelper ikke seg selv"), Team.GetHelpers(Lyric) == TArray<FName>({ Juniper }));
	TestTrue(TEXT("Da er det plass til en ny"), Team.Toggle(Aurora, Lyric));
	TestTrue(TEXT("To igjen"), Team.GetHelpers(Lyric) == TArray<FName>({ Juniper, Aurora }));
	TestTrue(TEXT("Tas bort"), Team.Toggle(Juniper, Lyric));
	TestTrue(TEXT("Bare en igjen"), Team.GetHelpers(Lyric) == TArray<FName>({ Aurora }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTeamAssistTest, "Hordespill.Lag.HverFigurHjelperMedEnEvne", TeamTest::Flags)
bool FTeamAssistTest::RunTest(const FString&)
{
	TestTrue(TEXT("Aurora"), TeamRules::GetAssist({ FName(TEXT("RadiantArc")), FName(TEXT("Trail")), FName(TEXT("Burst")) }) == FName(TEXT("Burst")));
	TestTrue(TEXT("Lyric"), TeamRules::GetAssist({ FName(TEXT("PowerChord")), FName(TEXT("Drop")), FName(TEXT("Encore")) }) == FName(TEXT("Encore")));
	TestTrue(TEXT("Juniper"), TeamRules::GetAssist({ FName(TEXT("Reap")), FName(TEXT("Overgrowth")), FName(TEXT("Harvest")) }) == FName(TEXT("Overgrowth")));
	TestTrue(TEXT("En figur uten kjente evner kan ikke hjelpe"), TeamRules::GetAssist({ FName(TEXT("Ukjent")) }) == FName());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTeamDamageTest, "Hordespill.Lag.SkadenTellesForSeg", TeamTest::Flags)
bool FTeamDamageTest::RunTest(const FString&)
{
	const FVector2f Spot(200.f, 0.f);
	FHordeSim Horde(1);
	Horde.AddEnemy(Spot, EHordeKind::Bellwether);
	Horde.HitBurst(Spot, 100.f, 12.f, 0.f, 0.f, EHordeEffect::None, EHordeDamage::AssistOne);
	Horde.HitTrail(Spot, Spot, 75.f, 2.f, 0.5f, EHordeEffect::None, EHordeDamage::AssistTwo);

	FChordSim Chord;
	Chord.PlayTogether(FVector2f(0.f, 0.f), TeamRules::HelperRings, 1.f, EHordeDamage::AssistOne);
	TestFalse(TEXT("Encore til spilleren husker ikke ringene til hjelperen"), Chord.CanEncore());
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Chord.Step(1.f / 60.f, [&](FChordRing& Ring, float Radius)
		{
			Horde.HitInCircle(Ring.Center, Radius, Chord.GetDamage(FUpgradeFactors(), Ring.Power), 0.f, EHordeEffect::None, Ring.Struck, [](const FHordeSimHit&) {}, Ring.Source);
		});
	}
	TestEqual(TEXT("Den foerste hjelperen"), static_cast<float>(Horde.GetDamageDone(EHordeDamage::AssistOne)), 12.f + TeamRules::HelperRings * FChordSettings().Damage);
	TestEqual(TEXT("Den andre"), static_cast<float>(Horde.GetDamageDone(EHordeDamage::AssistTwo)), 2.f);
	TestEqual(TEXT("Ingenting paa spillerens egne"), static_cast<float>(Horde.GetDamageDone(EHordeDamage::Basic) + Horde.GetDamageDone(EHordeDamage::Trail) + Horde.GetDamageDone(EHordeDamage::Burst)), 0.f);
	return true;
}

#endif

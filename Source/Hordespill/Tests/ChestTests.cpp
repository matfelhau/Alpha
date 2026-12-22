#include "../ChestSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ChestTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChestManyTest, "Hordespill.Kister.FemKisterSynesOgAapnes", ChestTest::Flags)
bool FChestManyTest::RunTest(const FString& Parameters)
{
	FChestSim Sim(4);
	int32 Room = 0;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Sim.Drop(FVector2f(-2000.f + 1000.f * Index, 0.f), Index == 4 ? EHordeKind::MotherLantern : EHordeKind::Bellwether);
		Room = ChestRules::GetDrawRoom(Room, Sim.GetChests().Num());
		TestTrue(TEXT("Tegneplass til alle"), Room >= Sim.GetChests().Num());
	}
	Sim.Step(ChestRules::LandTime + 0.01f);
	int32 Count = 0;
	EHordeKind Boss = EHordeKind::Count;
	TestTrue(TEXT("Den femte foerst"), Sim.TryOpen(FVector2f(2000.f, 0.f), Count, Boss));
	TestTrue(TEXT("Det var den femte"), Boss == EHordeKind::MotherLantern);
	for (int32 Index = 0; Index < 4; ++Index) { TestTrue(TEXT("Ingen premier er tapt"), Sim.TryOpen(FVector2f(-2000.f + 1000.f * Index, 0.f), Count, Boss)); }
	TestEqual(TEXT("Alle er aapnet"), Sim.GetChests().Num(), 0);
	TestEqual(TEXT("Plassen blir staaende"), ChestRules::GetDrawRoom(Room, 0), Room);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChestOpenTest, "Hordespill.Kister.AapnesEnGang", ChestTest::Flags)
bool FChestOpenTest::RunTest(const FString& Parameters)
{
	const FVector2f Place(500.f, -300.f);
	FChestSim Sim(4);
	int32 Count = 0;
	EHordeKind Boss = EHordeKind::Count;
	TestFalse(TEXT("Ingen kiste ennaa"), Sim.TryOpen(Place, Count, Boss));
	Sim.Drop(Place, EHordeKind::Bellwether);
	TestFalse(TEXT("Kan ikke aapnes foer den har landet"), Sim.TryOpen(Place, Count, Boss));
	Sim.Step(ChestRules::LandTime + 0.01f);
	TestFalse(TEXT("Ikke paa avstand"), Sim.TryOpen(Place + FVector2f(ChestRules::OpenDistance + 5.f, 0.f), Count, Boss));
	TestTrue(TEXT("Aapnes naar man staar ved den"), Sim.TryOpen(Place + FVector2f(ChestRules::OpenDistance - 5.f, 0.f), Count, Boss));
	TestTrue(TEXT("En, tre eller fem"), Count == 1 || Count == 3 || Count == 5);
	TestTrue(TEXT("Vet hvilken boss"), Boss == EHordeKind::Bellwether);
	TestFalse(TEXT("Bare en gang"), Sim.TryOpen(Place, Count, Boss));

	// En kiste i kanten kan alltid naas, og to kister er uavhengige.
	Sim.Drop(FVector2f(2999.f, -2999.f), EHordeKind::MotherLantern);
	Sim.Drop(Place, EHordeKind::Bellwether);
	Sim.Step(1.f);
	constexpr float Reach = Hordespill::ArenaHalfSize - Hordespill::PlayerRadius;
	TestTrue(TEXT("Hjoernet kan naas"), FMath::Abs(Sim.GetChests()[0].Position.X) < Reach && FMath::Abs(Sim.GetChests()[0].Position.Y) < Reach);
	TestTrue(TEXT("Den ene"), Sim.TryOpen(Place, Count, Boss));
	TestEqual(TEXT("Den andre staar igjen"), Sim.GetChests().Num(), 1);
	Sim.Reset(5);
	TestEqual(TEXT("Ny runde rydder"), Sim.GetChests().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChestCountTest, "Hordespill.Kister.Sjanser", ChestTest::Flags)
bool FChestCountTest::RunTest(const FString& Parameters)
{
	FChestSim Sim(9);
	int32 Counts[6] = {};
	constexpr int32 Num = 20000;
	for (int32 Index = 0; Index < Num; ++Index) { ++Counts[FMath::Clamp(Sim.RollCount(), 0, 5)]; }
	TestEqual(TEXT("Bare 1, 3 og 5"), Counts[1] + Counts[3] + Counts[5], Num);
	TestEqual(TEXT("Tre"), static_cast<float>(Counts[3]) / Num, ChestRules::Three, 0.015f);
	TestEqual(TEXT("Fem"), static_cast<float>(Counts[5]) / Num, ChestRules::Five, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChestShowTest, "Hordespill.Kister.BesteKortIMidtenOgSist", ChestTest::Flags)
bool FChestShowTest::RunTest(const FString& Parameters)
{
	const TArray<int32> Five = { 3, 5, 3, 4, 4 };
	const TArray<int32> Row = FChestSim::Arrange(Five);
	TestEqual(TEXT("Alle er med"), Row.Num(), 5);
	bool Seen[5] = {};
	for (const int32 Index : Row) { Seen[Index] = true; }
	for (const bool bSeen : Seen) { TestTrue(TEXT("Hvert kort en gang"), bSeen); }
	TestEqual(TEXT("5 stjerner i midten"), Five[Row[2]], 5);
	TestTrue(TEXT("4 ved siden av, 3 ytterst"), Five[Row[1]] == 4 && Five[Row[3]] == 4 && Five[Row[0]] == 3 && Five[Row[4]] == 3);
	TestEqual(TEXT("Tre kort"), FChestSim::Arrange({ 4, 3, 3 })[1], 0);
	TestEqual(TEXT("Ett kort"), FChestSim::Arrange({ 3 })[0], 0);
	for (const int32 Num : { 1, 3, 5 })
	{
		for (int32 Place = 0; Place < Num; ++Place)
		{
			if (Place != Num / 2) { TestTrue(TEXT("Midten sist"), FChestSim::GetCardTime(Place, Num) < FChestSim::GetCardTime(Num / 2, Num)); }
		}
		TestTrue(TEXT("Under tre sekunder"), FChestSim::GetShowTime(Num) < 3.f);
	}
	return true;
}

#endif

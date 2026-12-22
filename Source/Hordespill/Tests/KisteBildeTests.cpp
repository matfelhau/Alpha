#include "../Meny/KisteBilde.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace KisteBildeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	bool Overlap(const KisteBilde::FRect& A, const KisteBilde::FRect& B)
	{
		return A.Place.X < B.Place.X + B.Size.X && B.Place.X < A.Place.X + A.Size.X && A.Place.Y < B.Place.Y + B.Size.Y && B.Place.Y < A.Place.Y + A.Size.Y;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChestSlotTest, "Hordespill.Kister.SteinUnderHvertKort", KisteBildeTest::Flags)
bool FChestSlotTest::RunTest(const FString&)
{
	using namespace KisteBilde;
	TestEqual(TEXT("Ett kort staar i midten"), GetSlot(0, 1), 2);
	for (const int32 Num : { 1, 2, 3, 5 })
	{
		TestEqual(TEXT("Det beste er i midten"), GetSlot(Num / 2, Num), 2);
		for (int32 Place = 1; Place < Num; ++Place) { TestEqual(TEXT("Samme rekkefoelge som kortene"), GetSlot(Place, Num), GetSlot(Place - 1, Num) + 1); }
	}
	TestEqual(TEXT("Fem kort fyller fra venstre"), GetSlot(0, 5), 0);
	TestEqual(TEXT("Og til hoeyre"), GetSlot(4, 5), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChestLayoutTest, "Hordespill.Kister.KortOgSteinerOverlapperIkke", KisteBildeTest::Flags)
bool FChestLayoutTest::RunTest(const FString&)
{
	using namespace KisteBilde;
	const FRect Chest = GetChest();
	const FRect Gems = GetGems();
	TestTrue(TEXT("Steinene ligger i kisten"), Gems.Place.X > Chest.Place.X && Gems.Place.Y > Chest.Place.Y && Gems.Place.X + Gems.Size.X < Chest.Place.X + Chest.Size.X && Gems.Place.Y + Gems.Size.Y < Chest.Place.Y + Chest.Size.Y);
	float Next = Gems.Place.X;
	for (int32 Slot = 0; Slot < NumSlots; ++Slot)
	{
		const FRect Gem = GetGem(Slot);
		TestEqual(TEXT("Delene ligger kant i kant"), Gem.Place.X, Next);
		Next = Gem.Place.X + Gem.Size.X;
		const FRect Card = GetCard(Slot);
		TestTrue(TEXT("Kortet er paa skjermen"), Card.Place.X >= 0.f && Card.Place.Y >= 0.f && Card.Place.X + Card.Size.X <= 1920.f);
		TestFalse(TEXT("Kortet dekker ikke steinene"), KisteBildeTest::Overlap(Card, Gems));
		TestTrue(TEXT("Det i midten er stoerst"), Slot == 2 || Card.Size.X < GetCard(2).Size.X);
		if (Slot > 0) { TestFalse(TEXT("Kortene overlapper ikke"), KisteBildeTest::Overlap(Card, GetCard(Slot - 1))); }
	}
	TestEqual(TEXT("Delene dekker hele feltet"), Next, Gems.Place.X + Gems.Size.X);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChestLevelLineTest, "Hordespill.Kister.NivaaPaaKortet", KisteBildeTest::Flags)
bool FChestLevelLineTest::RunTest(const FString&)
{
	using namespace KisteBilde;
	const FLevelLine Up = GetLevelLine(3, 2, 5);
	TestTrue(TEXT("To nivaaer"), Up.Gain == TEXT("+2") && Up.From == TEXT("Level 3") && Up.To == TEXT("5"));
	const FLevelLine One = GetLevelLine(2, 1, 5);
	TestTrue(TEXT("Ett nivaa"), One.Gain.IsEmpty() && One.From == TEXT("Level 2") && One.To == TEXT("3"));
	const FLevelLine First = GetLevelLine(0, 1, 5);
	TestTrue(TEXT("Nytt kort"), First.From == TEXT("New") && First.To.IsEmpty() && First.Gain.IsEmpty());
	const FLevelLine Leap = GetLevelLine(0, 2, 5);
	TestTrue(TEXT("Nytt kort med to nivaaer"), Leap.Gain == TEXT("+2") && Leap.From == TEXT("Level 2") && Leap.To.IsEmpty());
	TestTrue(TEXT("Kort uten nivaaer"), GetLevelLine(0, 1, 0).From.IsEmpty());
	return true;
}

#endif

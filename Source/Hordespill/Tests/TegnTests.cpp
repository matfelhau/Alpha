#include "../HordeRoster.h"
#include "../Meny/MenyActor.h"
#include "../Meny/Tegn.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TegnTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Kantene bruker alle punktene en gang, trekantene peker paa punkter som finnes, og alt er inne i ruteren. */
	bool IsWhole(const Tegn::FShape& Shape)
	{
		const int32 Num = Shape.Points.Num() / 2;
		int32 Sum = 0;
		for (const uint16 Count : Shape.Rings) { Sum += Count; }
		if (Num < 3 || Shape.Points.Num() % 2 != 0 || Sum != Num || Shape.Faces.Num() < 3 || Shape.Faces.Num() % 3 != 0) { return false; }
		for (const uint16 Corner : Shape.Faces) { if (Corner >= Num) { return false; } }
		for (int32 Index = 0; Index < Num; ++Index)
		{
			if (FMath::Abs(Shape.Points[Index * 2]) + FMath::Abs(Shape.Points[Index * 2 + 1]) > 1.f / Tegn::Share) { return false; }
		}
		return true;
	}

	/** Flaten med fortegn, summert over kantene. Ytterkanter er positive og hull negative naar den myke kanten vender rett vei. */
	float GetArea(const Tegn::FShape& Shape)
	{
		float Area = 0.f;
		int32 Start = 0;
		for (const uint16 Count : Shape.Rings)
		{
			for (int32 Step = 0; Step < Count; ++Step)
			{
				const int32 A = (Start + Step) * 2;
				const int32 B = (Start + (Step + 1) % Count) * 2;
				Area += 0.5f * (Shape.Points[A] * Shape.Points[B + 1] - Shape.Points[B] * Shape.Points[A + 1]);
			}
			Start += Count;
		}
		return Area;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTegnFormTest, "Hordespill.Tegn.Formene", TegnTest::Flags)
bool FTegnFormTest::RunTest(const FString&)
{
	for (const TCHAR* Name : { TEXT("Power"), TEXT("Tempo"), TEXT("Swift"), TEXT("Magnet"), TEXT("Vitality"), TEXT("Mend"), TEXT("Potency"), TEXT("Fusion"), TEXT("CritChance"), TEXT("CritDamage"),
		TEXT("Fire"), TEXT("Sound"), TEXT("Bloom"), TEXT("Water"), TEXT("Time"), TEXT("Gravity"), TEXT("Magnetism"), TEXT("Ink") })
	{
		const Tegn::FSign* Sign = Tegn::Find(Name);
		if (!TestNotNull(Name, Sign)) { continue; }
		TestTrue(FString::Printf(TEXT("%s er hel"), Name), TegnTest::IsWhole(Sign->Light) && TegnTest::IsWhole(Sign->Shade));
		const float Light = TegnTest::GetArea(Sign->Light);
		const float Shade = TegnTest::GetArea(Sign->Shade);
		TestTrue(FString::Printf(TEXT("%s: skyggen dekker en del av tegnet"), Name), Shade > 0.15f * Light && Shade < 0.75f * Light);
	}
	TestNull(TEXT("Ukjent tegn"), Tegn::Find(TEXT("Nothing")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTegnKortTest, "Hordespill.Tegn.AlleKortene", TegnTest::Flags)
bool FTegnKortTest::RunTest(const FString&)
{
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const FMenyKort Card = UHordeUpgrades::MakeCard(static_cast<EHordeUpgrade>(Index), EHordeElement::Fire, 1);
		// Reach skal tegnes paa nytt, og har det gamle tegnet saa lenge.
		TestTrue(Card.Name, Card.Icon == TEXT("Reach") || Tegn::Find(Card.Icon) != nullptr);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTegnSkyggeTest, "Hordespill.Tegn.Skygge", TegnTest::Flags)
bool FTegnSkyggeTest::RunTest(const FString&)
{
	for (const FLinearColor& Tint : { FLinearColor(0.89f, 0.63f, 0.25f, 0.5f), FLinearColor(0.1f, 0.4f, 1.f), FLinearColor(1.f, 1.f, 1.f) })
	{
		const FLinearColor Shade = Tegn::GetShade(Tint);
		TestTrue(TEXT("Moerkere, men ikke svart"), Shade.GetLuminance() < 0.85f * Tint.GetLuminance() && Shade.GetLuminance() > 0.3f * Tint.GetLuminance());
		TestEqual(TEXT("Like gjennomsiktig"), Shade.A, Tint.A);
	}
	return true;
}

#endif

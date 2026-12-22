#include "../Meny/HudPlass.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace HudPlassTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	bool IsInside(const FBox2f& Box, const FVector2f& Screen) { return Box.Min.X >= -0.1f && Box.Min.Y >= -0.1f && Box.Max.X <= Screen.X + 0.1f && Box.Max.Y <= Screen.Y + 0.1f; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudPlassFlyttTest, "Hordespill.HudPlass.FlyttOgStoerrelse", HudPlassTest::Flags)
bool FHudPlassFlyttTest::RunTest(const FString&)
{
	using namespace HudPlassTest;
	const FVector2f Screen(1920.f, 1080.f);
	FHudPlass Places;
	for (int32 Index = 0; Index < FHudPlass::Num; ++Index)
	{
		const EHudDel Part = static_cast<EHudDel>(Index);
		TestTrue(TEXT("Innenfor skjermen fra start"), IsInside(FHudPlass::GetHome(Part, Screen), Screen));
		const FVector2f Shift = Places.GetShift(Part, Screen);
		TestTrue(TEXT("Uten valg tegnes alt som foer"), Places.GetScale(Part) == 1.f && FMath::Abs(Shift.X) < 0.01f && FMath::Abs(Shift.Y) < 0.01f);
	}
	TestTrue(TEXT("Fra start"), Places.IsDefault());

	const float Before = Places.GetBox(EHudDel::Map, Screen).Min.X;
	Places.Move(EHudDel::Map, FVector2f(-100.f, 0.f), Screen);
	TestTrue(TEXT("Flyttet 100 til venstre"), FMath::Abs(Places.GetBox(EHudDel::Map, Screen).Min.X - (Before - 100.f)) < 0.1f);
	Places.Move(EHudDel::Map, FVector2f(5000.f, -5000.f), Screen);
	TestTrue(TEXT("Stopper i kanten"), IsInside(Places.GetBox(EHudDel::Map, Screen), Screen));
	Places.SetSize(EHudDel::Map, 900);
	TestEqual(TEXT("Stoerrelsen har en grense"), Places.Get(EHudDel::Map).Size, FHudPlass::MaxSize);
	TestTrue(TEXT("Innenfor ogsaa naar den blir stoerre"), IsInside(Places.GetBox(EHudDel::Map, Screen), Screen));
	TestTrue(TEXT("Innenfor paa en smal skjerm"), IsInside(Places.GetBox(EHudDel::Map, FVector2f(1440.f, 1080.f)), FVector2f(1440.f, 1080.f)));
	Places.SetOpacity(EHudDel::Map, 0);
	TestEqual(TEXT("Kan ikke bli usynlig"), Places.Get(EHudDel::Map).Opacity, FHudPlass::MinOpacity);

	const FBox2f Home = FHudPlass::GetHome(EHudDel::Map, Screen);
	const FBox2f Now = Places.GetBox(EHudDel::Map, Screen);
	const FVector2f Shift = Places.GetShift(EHudDel::Map, Screen);
	const float Right = Home.Max.X * Places.GetScale(EHudDel::Map) + Shift.X;
	TestTrue(TEXT("Tegningen havner i rammen"), FMath::Abs(Right - Now.Max.X) < 0.1f);

	TestTrue(TEXT("Ingenting i midten"), Places.Find(FVector2f(960.f, 540.f), Screen) == EHudDel::Count);
	Places = FHudPlass();
	const FBox2f Kills = Places.GetBox(EHudDel::Kills, Screen);
	Places.Move(EHudDel::Map, FVector2f(0.f, -80.f), Screen);
	TestTrue(TEXT("Den minste oeverst"), Places.Find((Kills.Min + Kills.Max) * 0.5f, Screen) == EHudDel::Kills);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudPlassLagringTest, "Hordespill.HudPlass.Lagring", HudPlassTest::Flags)
bool FHudPlassLagringTest::RunTest(const FString&)
{
	const FVector2f Screen(1920.f, 1080.f);
	FHudPlass Places;
	Places.Move(EHudDel::Clock, FVector2f(-240.f, 54.f), Screen);
	Places.SetSize(EHudDel::Clock, 85);
	Places.SetOpacity(EHudDel::Exp, 60);
	TestEqual(TEXT("Bare det som er endret"), Places.Save().Num(), 2);

	FHudPlass Loaded;
	Loaded.Load(Places.Save());
	const float Apart = Loaded.GetBox(EHudDel::Clock, Screen).Min.X - Places.GetBox(EHudDel::Clock, Screen).Min.X;
	TestTrue(TEXT("Samme plass etter lagring"), FMath::Abs(Apart) < 0.5f && Loaded.Get(EHudDel::Clock).Size == 85 && Loaded.Get(EHudDel::Exp).Opacity == 60);
	Loaded.Load({ TEXT("tull"), TEXT("Fly=0,0,100,100"), TEXT("Map=1,2"), TEXT("") });
	TestTrue(TEXT("Oedelagte linjer hoppes over"), Loaded.IsDefault());
	Loaded.Load({ TEXT("Map=99,-99,5000,-20") });
	TestTrue(TEXT("Rare tall holdes innenfor"), Loaded.Get(EHudDel::Map).Size == FHudPlass::MaxSize && Loaded.Get(EHudDel::Map).Opacity == FHudPlass::MinOpacity && Loaded.GetBox(EHudDel::Map, Screen).Max.X <= Screen.X + 0.1f);
	return true;
}

#endif

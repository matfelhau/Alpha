#include "ArenaLook.h"
#include "HordespillTypes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ArenaLookTestsPriv
{
	float Luminance(const FColor& Color) { return FLinearColor(Color).GetLuminance(); }

	float Contrast(const FColor& A, const FColor& B)
	{
		const float Light = FMath::Max(Luminance(A), Luminance(B));
		const float Dark = FMath::Min(Luminance(A), Luminance(B));
		return (Light + 0.05f) / (Dark + 0.05f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaLookReadableTest, "Hordespill.Kart.LesbareFarger", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FArenaLookReadableTest::RunTest(const FString&)
{
	using namespace ArenaLookTestsPriv;
	const TConstArrayView<FArenaLook> Looks = Hordespill::GetArenaLooks();
	TestTrue(TEXT("Minst to kart aa bytte mellom"), Looks.Num() >= 2);
	for (const FArenaLook& Look : Looks)
	{
		const FString Name(Look.Name);
		for (const FColor& Floor : { Look.Tile, Look.TileAlt })
		{
			TestTrue(Name + TEXT(": moerke fiender synes mot gulvet"), Contrast(Floor, Hordespill::Navy) > 2.f);
			TestTrue(Name + TEXT(": ildkulene er lysere enn gulvet"), Contrast(Floor, Hordespill::Yellow) > 2.f);
			TestTrue(Name + TEXT(": gulvet er moerkere enn ildkulene"), Luminance(Floor) < Luminance(Hordespill::Orange));
		}
		TestTrue(Name + TEXT(": sprekkene er moerkere enn ildkulene"), Luminance(Look.CrackCore) < Luminance(Hordespill::Orange) * 0.6f);
		TestTrue(Name + TEXT(": sprekkene gloeder svakt"), Look.CrackGlow <= 0.5f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaLookDataTest, "Hordespill.Kart.GyldigeData", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FArenaLookDataTest::RunTest(const FString&)
{
	for (const FArenaLook& Look : Hordespill::GetArenaLooks())
	{
		const FString Name(Look.Name);
		float Total = 0.f;
		for (const float Weight : Look.Weights) { TestTrue(Name + TEXT(": ingen negative vekter"), Weight >= 0.f); Total += Weight; }
		TestTrue(Name + TEXT(": noe aa velge mellom utenfor muren"), Total > 0.f);
		TestTrue(Name + TEXT(": de fleste heller og murblokker staar"), Look.MissingTiles < 0.2f && Look.WallMissing < 0.4f);
		TestTrue(Name + TEXT(": sola staar over horisonten"), Look.Sun.Pitch < -20.f);
	}
	return true;
}

#endif

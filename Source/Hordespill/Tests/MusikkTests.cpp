#include "../BeatClock.h"
#include "../Lyd/HordeMusikk.h"
#include "../Lyd/MusikkRegler.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Sound/SoundWave.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace MusikkTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Lar det samme staa en stund, og gir sporet til slutt. */
	EMusikk Run(FMusikkRegler& Rules, const FMusikkBilde& Now, float Seconds)
	{
		EMusikk Track = EMusikk::None;
		for (int32 Frame = 0; Frame < FMath::Max(1, FMath::RoundToInt32(Seconds * 60.f)); ++Frame) { Track = Rules.Step(Now, 1.f / 60.f); }
		return Track;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMusikkValgTest, "Hordespill.Musikk.RiktigSpor", MusikkTest::Flags)
bool FMusikkValgTest::RunTest(const FString&)
{
	using namespace MusikkTest;
	FMusikkRegler Rules;
	FMusikkBilde Now;
	Now.bBeforeRun = true;
	TestTrue(TEXT("Menyen"), Run(Rules, Now, 1.f) == EMusikk::Menu);
	Now.bBeforeRun = false;
	Now.Alive = 20;
	TestTrue(TEXT("Runden starter rolig"), Run(Rules, Now, 1.f) == EMusikk::Run);

	Now.Alive = MusikkRules::HighAlive;
	TestTrue(TEXT("Et lite blaff er ikke nok"), Run(Rules, Now, MusikkRules::HighAfter * 0.5f) == EMusikk::Run);
	TestTrue(TEXT("Mange fiender"), Run(Rules, Now, MusikkRules::HighAfter) == EMusikk::RunHigh);
	Now.Alive = MusikkRules::LowAlive + 5;
	TestTrue(TEXT("Litt faerre bytter ikke"), Run(Rules, Now, 60.f) == EMusikk::RunHigh);
	Now.Alive = 10;
	TestTrue(TEXT("Rolig, men ikke lenge nok"), Run(Rules, Now, MusikkRules::LowAfter * 0.5f) == EMusikk::RunHigh);
	Now.bHeld = true;
	TestTrue(TEXT("Pausen teller ikke"), Run(Rules, Now, 60.f) == EMusikk::RunHigh);
	Now.bHeld = false;
	TestTrue(TEXT("Rolig igjen"), Run(Rules, Now, MusikkRules::LowAfter) == EMusikk::Run);

	Now.bBoss = true;
	TestTrue(TEXT("Boss med en gang"), Run(Rules, Now, 0.f) == EMusikk::Boss);
	Now.bBoss = false;
	TestTrue(TEXT("Litt til etter at bossen falt"), Run(Rules, Now, MusikkRules::BossTail * 0.5f) == EMusikk::Boss);
	TestTrue(TEXT("Tilbake til runden"), Run(Rules, Now, MusikkRules::BossTail) == EMusikk::Run);

	Now.Alive = 500;
	Run(Rules, Now, 5.f);
	Now.bRunOver = true;
	TestTrue(TEXT("Stille naar spilleren doer"), Run(Rules, Now, 1.f) == EMusikk::None);
	Now.bResult = true;
	TestTrue(TEXT("Resultatet"), Run(Rules, Now, 1.f) == EMusikk::Menu);
	FMusikkBilde Next;
	Next.Alive = 500;
	TestTrue(TEXT("Neste runde starter rolig"), Run(Rules, Next, 0.f) == EMusikk::Run);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMusikkVolumTest, "Hordespill.Musikk.DempesIPausen", MusikkTest::Flags)
bool FMusikkVolumTest::RunTest(const FString&)
{
	FMusikkBilde Now;
	TestEqual(TEXT("Fullt i runden"), FMusikkRegler::GetVolume(Now), 1.f);
	Now.bHeld = true;
	TestTrue(TEXT("Lavere, men ikke borte"), FMusikkRegler::GetVolume(Now) < 0.6f && FMusikkRegler::GetVolume(Now) > 0.2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMusikkTaktTest, "Hordespill.Musikk.TaktenFinnerSlaget", MusikkTest::Flags)
bool FMusikkTaktTest::RunTest(const FString&)
{
	TestEqual(TEXT("Enige"), FMusikkRegler::GetBeatRate(7.25, 31.25), 1.0);
	TestTrue(TEXT("Klokken ligger bak"), FMusikkRegler::GetBeatRate(7.9, 31.1) > 1.0);
	TestTrue(TEXT("Klokken ligger foran"), FMusikkRegler::GetBeatRate(8.1, 30.9) < 1.0);

	// Fra alle steder i slaget, ved lav og hoey bildefrekvens.
	const double BeatLength = 60.0 / MusikkRules::BeatsPerMinute;
	for (const float Delta : { 1.f / 30.f, 1.f / 144.f })
	{
		for (int32 Start = 0; Start < 10; ++Start)
		{
			FBeatClock Clock;
			Clock.Advance(static_cast<float>(BeatLength) * 0.05f);
			double Music = Start * 0.1 * BeatLength;
			auto Beats = [&Clock]() { return static_cast<double>(Clock.GetBeat()) + Clock.GetAge() / Clock.GetBeatLength(); };
			const double Before = Beats();
			for (float Time = 0.f; Time < 5.f; Time += Delta)
			{
				const double Rate = FMusikkRegler::GetBeatRate(Beats(), Music / BeatLength);
				TestTrue(TEXT("Aldri merkbart fortere eller saktere"), FMath::Abs(Rate - 1.0) <= MusikkRules::MaxCatchUp + 0.001);
				Clock.Advance(static_cast<float>(Delta * Rate));
				Music += Delta;
			}
			TestTrue(TEXT("Paa slaget etter fem sekunder"), FMath::Abs(FMusikkRegler::GetBeatRate(Beats(), Music / BeatLength) - 1.0) < 0.02);
			TestTrue(TEXT("Mister ingen slag"), FMath::Abs(Beats() - Before - 5.0 / BeatLength) < 0.7);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMusikkFilTest, "Hordespill.Musikk.FileneFinnesOgGaarIRing", MusikkTest::Flags)
bool FMusikkFilTest::RunTest(const FString&)
{
	TestTrue(TEXT("Runden og den tette er samme sang"), FMusikkRegler::IsSameSong(EMusikk::Run, EMusikk::RunHigh) && !FMusikkRegler::IsSameSong(EMusikk::Run, EMusikk::Boss));
	for (int32 Index = static_cast<int32>(EMusikk::Menu); Index < static_cast<int32>(EMusikk::Count); ++Index)
	{
		const EMusikk Track = static_cast<EMusikk>(Index);
		const FString Path = UHordeMusikk::GetAssetPath(Track);
		const USoundWave* Song = FPackageName::DoesPackageExist(Path) ? LoadObject<USoundWave>(nullptr, *Path) : nullptr;
		if (!TestNotNull(*Path, Song)) { continue; }
		TestTrue(Path + TEXT(" gaar i ring"), Song->bLooping);
		TestTrue(Path + TEXT(" er saa lang som reglene sier"), FMath::Abs(Song->Duration - FMusikkRegler::GetLoopSeconds(Track)) < 0.01);
	}
	return true;
}

#endif

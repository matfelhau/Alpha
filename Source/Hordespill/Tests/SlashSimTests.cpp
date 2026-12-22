#include "../ElementEffects.h"
#include "../HordeRoster.h"
#include "../HordeSim.h"
#include "../SlashSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SlashTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Forward(1.f, 0.f);

	FVector2f At(float Degrees, float Distance)
	{
		const float Angle = FMath::DegreesToRadians(Degrees);
		return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Distance;
	}

	/** Ett sveip mot stillestaaende fiender. Gir hvor mange ganger hver av dem ble truffet. */
	TArray<int32> Swing(FSlashSim& Slash, const FSlashSettings& Settings, TConstArrayView<FVector2f> Enemies, float Fps)
	{
		FHordeSim Horde(3);
		for (const FVector2f& Enemy : Enemies) { Horde.AddEnemy(Enemy); }
		TArray<int32> Hits;
		Hits.Init(0, Enemies.Num());
		while (!Slash.TickTrigger(1.f / Fps, true, Forward, Settings)) {}
		for (int32 Frame = 0; Frame < Fps * 0.5f + 1.f; ++Frame)
		{
			if (!Slash.Advance(1.f / Fps)) { continue; }
			Horde.HitInCircle(FVector2f(0.f, 0.f), Slash.GetSwing().Radius, 0.1f, 0.f, EHordeEffect::None, Slash.GetStruck(),
				[&Slash](const FVector2f& Offset, float Radius) { return Slash.IsInArc(Offset, Radius); },
				[&](const FHordeSimHit& Hit) { ++Hits[Enemies.IndexOfByKey(Hit.EnemyPosition)]; });
		}
		return Hits;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlashArcTest, "Hordespill.Sveip.TrefferBuenEnGang", SlashTest::Flags)
bool FSlashArcTest::RunTest(const FString&)
{
	for (const FSlashSettings& Settings : { SlashNumbers::GetArc(EHordeElement::Fire), SlashNumbers::GetArc(EHordeElement::Sound), SlashNumbers::GetReap() })
	{
		// Fiendens halve bredde sett fra midten, saa kanten av buen blir riktig.
		const float Near = Settings.Radius * 0.8f;
		const float Edge = Settings.Arc * 0.5f + FMath::RadiansToDegrees(FMath::Asin(Hordespill::EnemyRadius * 1.2f / Near)) + 2.f;
		const TArray<FVector2f> Enemies = {
			SlashTest::At(0.f, Near), SlashTest::At(Settings.Arc * 0.45f, Near), SlashTest::At(Settings.Arc * -0.45f, Near),
			SlashTest::At(Edge, Near), SlashTest::At(-Edge, Near), SlashTest::At(180.f, Near), SlashTest::At(10.f, Settings.Radius + 60.f) };
		for (const float Fps : { 5.f, 30.f, 300.f })
		{
			FSlashSim Slash;
			Slash.Reset();
			// To sveip, saa begge retningene proeves.
			for (int32 Round = 0; Round < 2; ++Round)
			{
				const TArray<int32> Hits = SlashTest::Swing(Slash, Settings, Enemies, Fps);
				TestTrue(FString::Printf(TEXT("De tre i buen en gang ved %.0f FPS, sveip %d"), Fps, Round), Hits[0] == 1 && Hits[1] == 1 && Hits[2] == 1);
				TestTrue(FString::Printf(TEXT("Ingen utenfor ved %.0f FPS, sveip %d"), Fps, Round), Hits[3] + Hits[4] + Hits[5] + Hits[6] == 0);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlashRhythmTest, "Hordespill.Sveip.LikeMangeVedAlleBildefrekvenser", SlashTest::Flags)
bool FSlashRhythmTest::RunTest(const FString&)
{
	const FSlashSettings Settings = SlashNumbers::GetArc(EHordeElement::Fire);
	const int32 Expected = FMath::CeilToInt(20.f / Settings.Interval);
	for (const float Fps : { 30.f, 60.f, 120.f, 300.f })
	{
		FSlashSim Slash;
		Slash.Reset();
		int32 Swings = 0;
		for (int32 Frame = 0; Frame < Fps * 20.f; ++Frame) { Swings += Slash.TickTrigger(1.f / Fps, true, SlashTest::Forward, Settings) ? 1 : 0; }
		TestEqual(FString::Printf(TEXT("Antall ved %.0f FPS"), Fps), Swings, Expected);
	}
	FSlashSim Slash;
	Slash.Reset();
	for (int32 Frame = 0; Frame < 600; ++Frame) { TestFalse(TEXT("Slaar ikke i tomme lufta"), Slash.TickTrigger(1.f / 60.f, false, SlashTest::Forward, Settings)); }
	TestTrue(TEXT("Klar med en gang noen kommer"), Slash.TickTrigger(1.f / 60.f, true, SlashTest::Forward, Settings));
	TestFalse(TEXT("Sparer ikke opp flere"), Slash.TickTrigger(1.f / 60.f, true, SlashTest::Forward, Settings));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlashHitTimeTest, "Hordespill.Sveip.TrefferPaaBildetIAnimasjonen", SlashTest::Flags)
bool FSlashHitTimeTest::RunTest(const FString&)
{
	for (const float Speed : { 1.f, 1.6f, 3.f })
	{
		FSlashSettings Settings = SlashNumbers::GetArc(EHordeElement::Sound);
		Settings.Interval /= Speed;
		int32 Expected = 0;
		for (const float Fps : { 300.f, 30.f, 60.f, 120.f })
		{
			FSlashSim Slash;
			Slash.Reset();
			int32 Hits = 0;
			int32 Swings = 0;
			float ClipTime = 0.f;
			for (int32 Frame = 0; Frame < Fps * 12.f; ++Frame)
			{
				if (Slash.TickTrigger(1.f / Fps, Frame < Fps * 10.f, SlashTest::Forward, Settings)) { ++Swings; ClipTime = 0.f; }
				ClipTime += Slash.GetRate() / Fps;
				if (!Slash.Advance(1.f / Fps)) { continue; }
				++Hits;
				const float Late = ClipTime - Settings.Steps[Slash.GetStep()].HitTime;
				if (Late < -0.001f || Late > Slash.GetRate() / Fps + 0.001f) { AddError(FString::Printf(TEXT("Traff %.3f s fra treffbildet ved %.0f FPS"), Late, Fps)); }
			}
			TestEqual(TEXT("Hvert sveip treffer en gang"), Hits, Swings);
			if (Expected == 0) { Expected = Hits; }
			TestTrue(FString::Printf(TEXT("Like mange ved %.0f FPS, fart %.1f"), Fps, Speed), FMath::Abs(Hits - Expected) <= 1);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlashComboTest, "Hordespill.Sveip.AnnethvertSnurHvertTredjeErTungt", SlashTest::Flags)
bool FSlashComboTest::RunTest(const FString&)
{
	const FSlashSettings Sword = SlashNumbers::GetArc(EHordeElement::Fire);
	FSlashSim Slash;
	Slash.Reset();
	float LastTurn = 0.f;
	for (int32 Count = 1; Count <= 6; ++Count)
	{
		TestTrue(TEXT("Slaar"), Slash.TickTrigger(1.f, true, SlashTest::Forward, Sword));
		const float Turn = FMath::Sign(Slash.GetAngle(1.f) - Slash.GetAngle(0.f));
		TestTrue(TEXT("Motsatt vei av forrige, men samme foelge av tre"), Turn != 0.f && (Count % 3 == 1 || Turn != LastTurn));
		LastTurn = Turn;
		TestEqual(TEXT("Hvert tredje er tungt"), Slash.IsHeavy(), Count % 3 == 0);
		TestTrue(TEXT("Tungt er bredere og kraftigere"), !Slash.IsHeavy() || (Slash.GetSwing().Damage > Sword.Damage && Slash.GetSwing().Arc > Sword.Arc && Slash.GetSwing().Radius > Sword.Radius));
	}
	// Den stoerste fienden skader henne paa under 90 cm.
	for (const EHordeElement Element : { EHordeElement::Fire, EHordeElement::Sound, EHordeElement::Bloom, EHordeElement::Water, EHordeElement::Time, EHordeElement::Gravity, EHordeElement::Magnetism, EHordeElement::Ink })
	{
		TestTrue(TEXT("Naar klart lenger enn fiendene"), SlashNumbers::GetArc(Element).Radius > 2.f * (Hordespill::PlayerRadius + Hordespill::EnemyRadius * 1.16f));
	}
	return true;
}

#endif

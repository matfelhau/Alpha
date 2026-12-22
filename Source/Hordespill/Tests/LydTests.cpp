#include "../Lyd/HordeLyd.h"
#include "../Lyd/LydRegler.h"
#include "../Meny/MenyFlyt.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace LydTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	TArray<ELyd> Listen(const FLydBilde& Before, const FLydBilde& Now)
	{
		TArray<ELyd> Heard;
		LydVakt::Compare(Before, Now, [&Heard](ELyd Sound, int32) { Heard.Add(Sound); });
		return Heard;
	}

	FLydBilde InRun()
	{
		FLydBilde State;
		State.bRun = true;
		State.RunTime = 10.f;
		State.Health = 100.f;
		State.Side = static_cast<int32>(EMenyside::Playing);
		return State;
	}

	bool Only(const TArray<ELyd>& Heard, ELyd Sound) { return Heard.Num() == 1 && Heard[0] == Sound; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLydHordeTest, "Hordespill.Lyd.StorHordeBlirIkkeStoey", LydTest::Flags)
bool FLydHordeTest::RunTest(const FString&)
{
	FLydRegler Rules;
	FLydAvspilling Out;
	int32 Started = 0;
	int32 Most = 0;
	int32 MostDeaths = 0;
	// Ti sekunder i 120 bilder i sekundet, med drap og treff i hvert eneste bilde.
	for (int32 Frame = 0; Frame < 1200; ++Frame)
	{
		const double Now = Frame / 120.0;
		Started += Rules.Request(ELyd::EnemyDie, Now, 30, 0.42f, Out) ? 1 : 0;
		TestTrue(TEXT("Mange drap gir aldri mer enn halvannen gang volumet"), Out.Volume <= FLydRegler::GetRule(ELyd::EnemyDie).Volume * 1.5f + 0.001f);
		Rules.Request(ELyd::Hit, Now, 1, 0.13f, Out);
		Rules.Request(ELyd::Exp, Now, 1, 0.41f, Out);
		Rules.Request(ELyd::AttackSound, Now, 1, 0.77f, Out);
		Most = FMath::Max(Most, Rules.GetVoices(Now));
		MostDeaths = FMath::Max(MostDeaths, Rules.GetVoices(ELyd::EnemyDie, Now));
	}
	TestTrue(TEXT("Horden hoeres hele tiden"), Started > 50);
	TestTrue(TEXT("Aldri flere doedslyder enn regelen sier"), MostDeaths <= FLydRegler::GetRule(ELyd::EnemyDie).MaxVoices);
	TestTrue(TEXT("Aldri flere enn grensen samlet"), Most <= FLydRegler::MaxVoices);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLydViktigTest, "Hordespill.Lyd.ViktigeLyderSlipperGjennom", LydTest::Flags)
bool FLydViktigTest::RunTest(const FString&)
{
	FLydRegler Rules;
	FLydAvspilling Out;
	double Now = 0.0;
	for (int32 Step = 0; Step < 400; ++Step)
	{
		Now += 0.02;
		for (int32 Index = 0; Index < static_cast<int32>(ELyd::Count); ++Index)
		{
			if (!FLydRegler::GetRule(static_cast<ELyd>(Index)).bImportant) { Rules.Request(static_cast<ELyd>(Index), Now, 1, 100.f, Out); }
		}
	}
	TestEqual(TEXT("Fullt"), Rules.GetVoices(Now), FLydRegler::MaxVoices);
	TestFalse(TEXT("Vanlige lyder venter"), Rules.Request(ELyd::Hit, Now + 1.0, 1, 0.1f, Out));
	TestTrue(TEXT("Skade paa spilleren hoeres"), Rules.Request(ELyd::PlayerHurt, Now, 1, 0.5f, Out));
	TestTrue(TEXT("Nytt nivaa hoeres"), Rules.Request(ELyd::LevelUp, Now, 1, 3.5f, Out));
	TestFalse(TEXT("Ingenting skjedde, ingen lyd"), Rules.Request(ELyd::BossDown, Now, 0, 1.f, Out));
	TestTrue(TEXT("Plassene blir ledige igjen"), Rules.Request(ELyd::Hit, Now + 200.0, 1, 0.1f, Out));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLydVariantTest, "Hordespill.Lyd.VarianterOgTonehoeyde", LydTest::Flags)
bool FLydVariantTest::RunTest(const FString&)
{
	FLydRegler Rules;
	FLydAvspilling Out;
	double Now = 0.0;
	int32 Before = INDEX_NONE;
	for (int32 Step = 0; Step < 60; ++Step)
	{
		Now += 1.0;
		Rules.Request(ELyd::Hit, Now, 1, 0.1f, Out);
		TestTrue(TEXT("Aldri samme treff to ganger paa rad"), Out.Variant != Before && Out.Variant >= 0 && Out.Variant < 4);
		TestTrue(TEXT("Litt ulik tone"), FMath::Abs(Out.Pitch - 1.f) <= FLydRegler::GetRule(ELyd::Hit).PitchSpread + 0.001f);
		Before = Out.Variant;
	}
	for (int32 Step = 0; Step < 9; ++Step)
	{
		Now += 0.5;
		Rules.Request(ELyd::AttackSound, Now, 1, 0.4f, Out);
		TestEqual(TEXT("Akkordene kommer i rekkefoelge"), Out.Variant, Step % 4);
	}

	float Pitch = 0.f;
	for (int32 Step = 0; Step < 6; ++Step)
	{
		Now += 0.2;
		Rules.Request(ELyd::Exp, Now, 1, 0.1f, Out);
		TestTrue(TEXT("Tonen stiger for hver krystall"), Out.Pitch > Pitch);
		Pitch = Out.Pitch;
	}
	Now += 0.2;
	Rules.Request(ELyd::Exp, Now, 1, 0.1f, Out);
	TestEqual(TEXT("Hoeyst en oktav opp"), Out.Pitch, 2.f);
	Now += 2.0;
	Rules.Request(ELyd::Exp, Now, 1, 0.1f, Out);
	TestEqual(TEXT("Starter paa nytt etter en pause"), Out.Pitch, 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLydRundeTest, "Hordespill.Lyd.HendelserIRunden", LydTest::Flags)
bool FLydRundeTest::RunTest(const FString&)
{
	using namespace LydTest;
	const FLydBilde Before = InRun();
	TestEqual(TEXT("Stille naar ingenting skjer"), Listen(Before, Before).Num(), 0);

	FLydBilde Now = Before;
	++Now.Casts;
	TestTrue(TEXT("Ild"), Only(Listen(Before, Now), ELyd::AttackFire));
	Now.Element = EHordeElement::Sound;
	TestTrue(TEXT("Lyd"), Only(Listen(Before, Now), ELyd::AttackSound));
	Now.Element = EHordeElement::Bloom;
	TestTrue(TEXT("Blomst"), Only(Listen(Before, Now), ELyd::AttackBloom));

	Now = Before;
	Now.Health = 80.f;
	TestTrue(TEXT("Skade"), Only(Listen(Before, Now), ELyd::PlayerHurt));
	Now.Health = 0.f;
	TestTrue(TEXT("Doeden har bare sin egen lyd"), Only(Listen(Before, Now), ELyd::PlayerDeath));

	Now = Before;
	Now.Exp = 3;
	TestTrue(TEXT("EXP"), Only(Listen(Before, Now), ELyd::Exp));
	Now.Exp = 0;
	Now.Level = 2;
	TestTrue(TEXT("Nytt nivaa"), Only(Listen(Before, Now), ELyd::LevelUp));

	Now = Before;
	Now.EffectDamage = 5.0;
	TestEqual(TEXT("Brann tikker uten lyd"), Listen(Before, Now).Num(), 0);
	Now.Element = EHordeElement::Sound;
	TestTrue(TEXT("Sjokkboelge"), Only(Listen(Before, Now), ELyd::Shockwave));

	Now = Before;
	Now.CooldownLeft[0] = 7.f;
	TestTrue(TEXT("Trail"), Only(Listen(Before, Now), ELyd::TrailFire));
	Now.CooldownLeft[0] = 0.f;
	Now.CooldownLeft[1] = 9.f;
	Now.Element = EHordeElement::Bloom;
	TestTrue(TEXT("Burst"), Only(Listen(Before, Now), ELyd::BurstBloom));
	TestEqual(TEXT("Nedkjoelingen gaar stille"), Listen(Now, Before).Num(), 0);

	Now = Before;
	Now.bBossWarning = true;
	TestTrue(TEXT("Bossvarsel"), Only(Listen(Before, Now), ELyd::BossWarning));
	Now.Bosses = 1;
	TestTrue(TEXT("Bossen faller"), Only(Listen(Now, Before), ELyd::BossDown));

	FLydBilde Late = Before;
	Late.RunTime = 300.f;
	Late.Kills = 900;
	Late.Bosses = 1;
	Late.Health = 200.f;
	TestEqual(TEXT("Ny runde er stille"), Listen(Late, Before).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLydMenyTest, "Hordespill.Lyd.HendelserIMenyen", LydTest::Flags)
bool FLydMenyTest::RunTest(const FString&)
{
	using namespace LydTest;
	auto Go = [](EMenyside From, EMenyside To)
	{
		FLydBilde Before;
		Before.Side = static_cast<int32>(From);
		FLydBilde Now = Before;
		Now.Side = static_cast<int32>(To);
		// Markeringen flytter seg nesten alltid sammen med skjermen, og skal ikke gi en lyd til.
		Now.Marked = 2;
		return Listen(Before, Now);
	};
	TestTrue(TEXT("Inn"), Only(Go(EMenyside::Title, EMenyside::Main), ELyd::MenuConfirm) && Only(Go(EMenyside::Main, EMenyside::Settings), ELyd::MenuConfirm));
	TestTrue(TEXT("Tilbake"), Only(Go(EMenyside::Settings, EMenyside::Main), ELyd::MenuBack) && Only(Go(EMenyside::Paused, EMenyside::Playing), ELyd::MenuBack));
	TestTrue(TEXT("Av seg selv"), Go(EMenyside::Entering, EMenyside::Playing).Num() == 0 && Go(EMenyside::Playing, EMenyside::Result).Num() == 0 && Go(EMenyside::Playing, EMenyside::Upgrade).Num() == 0);

	TestTrue(TEXT("Kisten"), Only(Go(EMenyside::Playing, EMenyside::Chest), ELyd::LevelUp) && Only(Go(EMenyside::Chest, EMenyside::Playing), ELyd::MenuConfirm));

	FLydBilde Before;
	Before.Side = static_cast<int32>(EMenyside::Upgrade);
	FLydBilde Now = Before;
	Now.Marked = 1;
	TestTrue(TEXT("Flytte mellom kortene"), Only(Listen(Before, Now), ELyd::MenuMove));
	Now.OfferNumber = 1;
	Now.Side = static_cast<int32>(EMenyside::Playing);
	TestTrue(TEXT("Velge kort"), Only(Listen(Before, Now), ELyd::CardPick));
	Now = Before;
	Now.bMaxed = true;
	const TArray<ELyd> Topped = Listen(Before, Now);
	TestTrue(TEXT("Kortet som naar toppen"), Topped.Num() == 2 && Topped.Contains(ELyd::CardPick) && Topped.Contains(ELyd::LevelUp));
	FLydBilde After = Before;
	After.OfferNumber = 1;
	TestTrue(TEXT("Kortet lyder ikke en gang til naar det neste tilbudet kommer"), Listen(Now, After).Num() == 0);
	Now = Before;
	Now.bRevealed = true;
	TestTrue(TEXT("Fem stjerner snus"), Only(Listen(Before, Now), ELyd::LevelUp));
	Now = Before;
	Now.Setting = 5;
	TestTrue(TEXT("Stille paa noe"), Only(Listen(Before, Now), ELyd::MenuMove));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLydFilerTest, "Hordespill.Lyd.AlleFilerFinnes", LydTest::Flags)
bool FLydFilerTest::RunTest(const FString&)
{
	for (int32 Index = 0; Index < static_cast<int32>(ELyd::Count); ++Index)
	{
		const ELyd Sound = static_cast<ELyd>(Index);
		for (int32 Variant = 0; Variant < FLydRegler::GetRule(Sound).Variants; ++Variant)
		{
			const FString Path = UHordeLyd::GetAssetPath(Sound, Variant);
			TestTrue(Path, FPackageName::DoesPackageExist(Path));
		}
	}
	return true;
}

#endif

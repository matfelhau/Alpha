#include "../Challenges/ChallengeSim.h"
#include "../Shop/HordeProgress.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ChallengeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChallengeRuleTest, "Hordespill.Utfordringer.Regler", ChallengeTest::Flags)
bool FChallengeRuleTest::RunTest(const FString&)
{
	FChallenges Rules;
	TestTrue(TEXT("Uten regler er alt som foer"), Rules.GetBonus() == 0 && Rules.GetReward() == 1.f && Rules.GetHordeScale() == 1.f && Rules.GetSpeedScale() == 1.f && Rules.GetBossTimeScale() == 1.f && Rules.CanHeal());

	for (int32 Index = 0; Index < ChallengeRules::Num; ++Index)
	{
		const EChallenge Rule = static_cast<EChallenge>(Index);
		FChallenges One;
		One.Set(Rule, true);
		TestEqual(TEXT("Hver regel gir sitt eget tillegg"), One.GetBonus(), ChallengeRules::Bonus[Index]);
		const int32 Effects = (One.GetHordeScale() > 1.f ? 1 : 0) + (One.GetSpeedScale() > 1.f ? 1 : 0) + (One.GetBossTimeScale() < 1.f ? 1 : 0) + (One.CanHeal() ? 0 : 1);
		TestEqual(TEXT("og endrer bare en ting i runden"), Effects, 1);
		One.Set(Rule, true);
		TestEqual(TEXT("Aa slaa paa to ganger teller en gang"), One.GetBonus(), ChallengeRules::Bonus[Index]);
		One.Set(Rule, false);
		TestEqual(TEXT("og den kan slaas av"), One.Chosen, 0);
	}

	Rules.Set(EChallenge::TwiceHorde, true);
	Rules.Set(EChallenge::NoHealing, true);
	Rules.Set(EChallenge::Faster, true);
	TestEqual(TEXT("Tilleggene legges sammen, som paa bildet"), Rules.GetBonus(), 90);
	TestEqual(TEXT("og premien foelger summen"), Rules.GetReward(), 1.9f, 0.001f);

	Rules.Chosen = -1;
	Rules.Limit();
	int32 All = 0;
	for (const int32 Bonus : ChallengeRules::Bonus) { All += Bonus; }
	TestTrue(TEXT("Ukjente regler fra disk teller ikke"), Rules.GetBonus() == All && Rules.Chosen == (1 << ChallengeRules::Num) - 1);
	Rules.Set(EChallenge::Count, false);
	TestEqual(TEXT("En regel som ikke finnes, endrer ingenting"), Rules.GetBonus(), All);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChallengeRewardTest, "Hordespill.Utfordringer.Premie", ChallengeTest::Flags)
bool FChallengeRewardTest::RunTest(const FString&)
{
	/** Bare i minnet, og kan nekte. */
	class FMinne : public FProgressDisk
	{
	public:
		virtual bool Exists(const FString& Name) const override { return Files.Contains(Name); }
		virtual bool Load(TArray<uint8>& Bytes, const FString& Name) const override
		{
			const TArray<uint8>* Found = Files.Find(Name);
			if (Found) { Bytes = *Found; }
			return Found != nullptr;
		}
		virtual bool Save(const TArray<uint8>& Bytes, const FString& Name) override
		{
			if (!bWorks) { return false; }
			Files.Add(Name, Bytes);
			return true;
		}
		TMap<FString, TArray<uint8>> Files;
		bool bWorks = true;
	};
	const TSharedRef<FMinne> Disk = MakeShared<FMinne>();
	const FProgressStore Store(TEXT("ChallengeTest"), Disk);
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->Open(Store);
	TestEqual(TEXT("Ingenting er valgt foerste gang"), Progress->GetChallenges().Chosen, 0);
	TestTrue(TEXT("En regel kan velges"), Progress->SetChallenge(EChallenge::TwiceHorde, true));

	AddExpectedMessage(TEXT("kunne ikke lagres"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Disk->bWorks = false;
	TestFalse(TEXT("Et valg som ikke lagres, gjelder ikke"), Progress->SetChallenge(EChallenge::Faster, true));
	TestEqual(TEXT("og siden viser det som gjelder"), Progress->GetChallenges().GetBonus(), 40);
	Disk->bWorks = true;

	FRunRecord Run;
	Run.Seconds = 600.f;
	Progress->EndRun(Run);
	const int32 Plain = Progress->GetLastReward();
	Progress->EndRun(Run, Progress->GetChallenges().GetReward());
	TestEqual(TEXT("Premien er 40 prosent hoeyere"), Progress->GetLastReward(), Plain * 140 / 100);
	TestEqual(TEXT("og alt er tjent"), Progress->GetWallet().GetEarned(), Plain + Plain * 140 / 100);

	UHordeProgress* Again = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Again->Open(Store);
	TestTrue(TEXT("Valget huskes etter omstart"), Again->GetChallenges().Has(EChallenge::TwiceHorde) && Again->GetChallenges().GetBonus() == 40);
	return true;
}

#endif

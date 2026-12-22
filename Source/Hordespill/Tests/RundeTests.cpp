#include "../Meny/MenyFlyt.h"
#include "../Meny/RundeResultat.h"
#include "../Meny/RundeVisning.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace RundeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeUtenBossTest, "Hordespill.Runde.TidslinjeUtenBoss", RundeTest::Flags)
bool FRundeUtenBossTest::RunTest(const FString&)
{
	FRundeTidslinje Timeline;
	Timeline.Update(42.f, {});
	TestNull(TEXT("Ingen aa vente paa"), Timeline.GetNext());
	TestEqual(TEXT("Ingen nedtelling"), Timeline.GetSecondsToNext(), 0);
	TestEqual(TEXT("Ingen framdrift"), Timeline.GetProgress(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeEnBossTest, "Hordespill.Runde.TidslinjeMedEnBoss", RundeTest::Flags)
bool FRundeEnBossTest::RunTest(const FString&)
{
	FRundeTidslinje Timeline;
	TArray<FRundeBoss> Coming = { { TEXT("Foerste"), 180.f } };
	Timeline.Update(0.f, Coming);
	Timeline.Update(45.f, Coming);
	TestEqual(TEXT("En fjerdedel er gaatt"), Timeline.GetProgress(), 0.25f);
	TestEqual(TEXT("Bossen staar i enden"), Timeline.GetPlace(180.f), 1.f);
	TestEqual(TEXT("Nedtelling"), Timeline.GetSecondsToNext(), 135);
	Timeline.Update(179.5f, Coming);
	TestEqual(TEXT("Siste sekund vises helt ut"), Timeline.GetSecondsToNext(), 1);

	// Bossen lever, og den neste meldes foerst naar den har falt.
	Timeline.Update(200.f, {});
	TestNull(TEXT("Ingen linje mens bossen lever"), Timeline.GetNext());
	Coming[0] = FRundeBoss{ TEXT("Andre"), 360.f };
	Timeline.Update(240.f, Coming);
	TestEqual(TEXT("Linjen begynner da den forrige falt"), Timeline.GetProgress(), 0.f);
	Timeline.Update(300.f, Coming);
	TestEqual(TEXT("Halvveis"), Timeline.GetProgress(), 0.5f);

	Coming[0] = FRundeBoss{ TEXT("Foerste"), 180.f };
	Timeline.Update(0.f, Coming);
	Timeline.Update(90.f, Coming);
	TestEqual(TEXT("En ny runde begynner paa null"), Timeline.GetProgress(), 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeToBosserTest, "Hordespill.Runde.TidslinjeMedToBosser", RundeTest::Flags)
bool FRundeToBosserTest::RunTest(const FString&)
{
	FRundeTidslinje Timeline;
	const TArray<FRundeBoss> Coming = { { TEXT("Foerste"), 100.f }, { TEXT("Andre"), 200.f } };
	Timeline.Update(0.f, Coming);
	Timeline.Update(50.f, Coming);
	TestEqual(TEXT("Den foerste staar midt paa"), Timeline.GetPlace(100.f), 0.5f);
	if (!TestNotNull(TEXT("Venter paa en boss"), Timeline.GetNext())) { return false; }
	TestEqual(TEXT("Den naermeste foerst"), Timeline.GetNext()->Name, FString(TEXT("Foerste")));
	TestEqual(TEXT("Nedtelling til den foerste"), Timeline.GetSecondsToNext(), 50);
	Timeline.Update(130.f, Coming);
	TestEqual(TEXT("Saa den andre"), Timeline.GetNext()->Name, FString(TEXT("Andre")));
	TestEqual(TEXT("Nedtelling til den andre"), Timeline.GetSecondsToNext(), 70);
	TestEqual(TEXT("Tiden er paa samme linje"), Timeline.GetProgress(), 0.65f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeHjelperTest, "Hordespill.Runde.HjelperenSierNaarHunErKlar", RundeTest::Flags)
bool FRundeHjelperTest::RunTest(const FString&)
{
	FRundeHjelper Helper;
	Helper.Ability.Cooldown = 15.f;
	Helper.Ability.Left = 5.2f;
	TestEqual(TEXT("Hele sekunder, rundet opp"), Helper.GetStatus(), FString(TEXT("6 s")));
	Helper.Ability.Left = 0.01f;
	TestEqual(TEXT("Aldri 0 mens hun venter"), Helper.GetStatus(), FString(TEXT("1 s")));
	Helper.Ability.Left = 0.f;
	TestEqual(TEXT("Klar"), Helper.GetStatus(), FString(TEXT("Ready")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeEvneTest, "Hordespill.Runde.Ventetid", RundeTest::Flags)
bool FRundeEvneTest::RunTest(const FString&)
{
	FRundeEvne Ability;
	Ability.Cooldown = 8.f;
	TestTrue(TEXT("Klar fra start"), Ability.IsReady() && Ability.GetSeconds() == 0 && Ability.GetProgress() == 1.f);
	Ability.Left = 8.f;
	TestTrue(TEXT("Nettopp brukt"), !Ability.IsReady() && Ability.GetSeconds() == 8 && Ability.GetProgress() == 0.f);
	Ability.Left = 2.f;
	TestEqual(TEXT("Tre fjerdedeler er gaatt"), Ability.GetProgress(), 0.75f);
	Ability.Left = 0.05f;
	TestEqual(TEXT("Viser aldri 0 mens den venter"), Ability.GetSeconds(), 1);
	Ability.Cooldown = 0.f;
	TestEqual(TEXT("Uten ventetid"), Ability.GetProgress(), 1.f);

	const FVector2f Center(10.f, 20.f);
	TestEqual(TEXT("Ingen kant ved start"), RundeForm::GetBorder(Center, 5.f, 0.f).Num(), 0);
	const TArray<FVector2f> Half = RundeForm::GetBorder(Center, 5.f, 0.5f);
	if (!TestEqual(TEXT("Halve kanten er to sider"), Half.Num(), 3)) { return false; }
	TestTrue(TEXT("Begynner oeverst"), Half[0].Equals(FVector2f(10.f, 15.f)));
	TestTrue(TEXT("Gaar med klokka"), Half[1].Equals(FVector2f(15.f, 20.f)) && Half[2].Equals(FVector2f(10.f, 25.f)));
	const TArray<FVector2f> Whole = RundeForm::GetBorder(Center, 5.f, 1.f);
	TestTrue(TEXT("Hele kanten er lukket"), Whole.Num() == 5 && Whole[0].Equals(Whole.Last()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeTallTest, "Hordespill.Runde.Tall", RundeTest::Flags)
bool FRundeTallTest::RunTest(const FString&)
{
	TestEqual(TEXT("Klokka"), RundeTekst::Clock(402.9f), FString(TEXT("06:42")));
	TestEqual(TEXT("Nedtelling"), RundeTekst::Countdown(78), FString(TEXT("1:18")));
	TestEqual(TEXT("Aldri under null"), RundeTekst::Countdown(-3), FString(TEXT("0:00")));
	TestEqual(TEXT("Smaa tall"), RundeTekst::Grouped(999), FString(TEXT("999")));
	TestEqual(TEXT("Tusen"), RundeTekst::Grouped(3906), FString(TEXT("3,906")));
	TestEqual(TEXT("Million"), RundeTekst::Grouped(1234567), FString(TEXT("1,234,567")));
	TestEqual(TEXT("Fullt liv viser aldri mer enn det hoeyeste"), RundeTekst::Health(120.4f, 120.4f), 120);
	TestEqual(TEXT("Nesten doed er ikke 0"), RundeTekst::Health(0.2f, 100.f), 1);
	TestEqual(TEXT("Doed er 0"), RundeTekst::Health(0.f, 100.f), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeBosslinjeTest, "Hordespill.Runde.LivlinjaTilBossen", RundeTest::Flags)
bool FRundeBosslinjeTest::RunTest(const FString& Parameters)
{
	const float Marks[] = { 0.5f };
	FRundeBosslinje Boss;
	TestEqual(TEXT("Skjult uten boss"), Boss.Shown, 0.f);
	Boss.Update(1.f, MakeArrayView(Marks, 1), 0.1f);
	TestTrue(TEXT("Fylles opp"), Boss.Health > 0.f && Boss.Health < 0.5f);
	TestEqual(TEXT("Men prosenten er den ekte"), Boss.GetPercent(), 100);
	for (int32 Frame = 0; Frame < 60; ++Frame) { Boss.Update(1.f, MakeArrayView(Marks, 1), 1.f / 60.f); }
	TestEqual(TEXT("Full"), Boss.Health, 1.f);
	TestEqual(TEXT("Foerste fase"), Boss.Phase, 1);
	TestEqual(TEXT("Av to"), Boss.GetPhases(), 2);

	Boss.Update(0.58f, MakeArrayView(Marks, 1), 1.f / 60.f);
	TestEqual(TEXT("58 prosent"), Boss.GetPercent(), 58);
	TestTrue(TEXT("Etterslepet henger igjen"), Boss.Trail > 0.9f);
	TestEqual(TEXT("Fortsatt foerste fase"), Boss.Phase, 1);
	Boss.Update(0.49f, MakeArrayView(Marks, 1), 1.f / 60.f);
	TestEqual(TEXT("Andre fase"), Boss.Phase, 2);
	Boss.Update(0.0001f, MakeArrayView(Marks, 1), 1.f / 60.f);
	TestEqual(TEXT("Aldri null mens den lever"), Boss.GetPercent(), 1);

	Boss.AttackShown = 1.f;
	Boss.Hide();
	TestTrue(TEXT("Alt forsvinner naar den er slaatt"), Boss.Shown <= 0.f && Boss.AttackShown <= 0.f);
	Boss.Update(1.f, MakeArrayView(Marks, 1), 0.1f);
	TestTrue(TEXT("Neste boss fyller opp fra bunnen"), Boss.Health < 0.5f && Boss.Trail < 0.5f && Boss.Phase == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeSkjultTest, "Hordespill.Runde.SkjultBakMenyene", RundeTest::Flags)
bool FRundeSkjultTest::RunTest(const FString&)
{
	auto Hidden = [](const FMenyFlyt& State) { return State.IsHidingMeters(); };
	FMenyFlyt Flow;
	TestTrue(TEXT("Tittelen"), Hidden(Flow) && Flow.IsShowingCover());
	Flow.Confirm();
	TestTrue(TEXT("Hovedmenyen"), Hidden(Flow) && !Flow.IsShowingCover());
	Flow.Choose(EMenyvalg::Characters);
	TestTrue(TEXT("Characters viser figuren man blar til"), Hidden(Flow) && !Flow.IsShowingCover());
	Flow.Back();
	Flow.Choose(EMenyvalg::Settings);
	TestTrue(TEXT("Settings fra hovedmenyen"), Hidden(Flow) && !Flow.IsShowingCover());
	Flow.Back();
	Flow.Choose(EMenyvalg::Play);
	TestTrue(TEXT("Paa vei inn"), Hidden(Flow) && !Flow.IsShowingCover());
	Flow.FinishEntering();
	TestTrue(TEXT("Synlig i runden"), !Hidden(Flow) && !Flow.IsShowingCover());
	Flow.OfferUpgrade(3);
	TestTrue(TEXT("Bak kortene"), Hidden(Flow));
	Flow.Back();
	TestTrue(TEXT("Bak pausen"), Hidden(Flow));
	Flow.Choose(EMenyvalg::Settings);
	TestTrue(TEXT("Settings fra pausen viser ikke forsiden"), Hidden(Flow) && !Flow.IsShowingCover());
	Flow.Back();
	Flow.Back();
	Flow.EndUpgrade();
	TestFalse(TEXT("Synlig igjen"), Hidden(Flow));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeForsideTest, "Hordespill.Runde.ForsidenFoelgerValget", RundeTest::Flags)
bool FRundeForsideTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	TestTrue(TEXT("Tittelen viser forsiden"), Flow.IsShowingCover());
	Flow.Confirm();
	TestFalse(TEXT("Hovedmenyen viser den spilleren skal spille"), Flow.IsShowingCover());
	TestTrue(TEXT("En figur staar der fortsatt"), Flow.HasFigureBehind());
	Flow.Choose(EMenyvalg::Settings);
	TestTrue(TEXT("Det samme i Settings"), !Flow.IsShowingCover() && Flow.HasFigureBehind());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeSkadeTest, "Hordespill.Runde.SkadeIProsent", RundeTest::Flags)
bool FRundeSkadeTest::RunTest(const FString&)
{
	TArray<TPair<FString, double>> Damage;
	TestEqual(TEXT("Ingen skade gir ingen liste"), RundeResultat::GetShares(Damage).Num(), 0);
	Damage.Emplace(TEXT("Liten"), 1.0);
	Damage.Emplace(TEXT("Stor"), 1.0);
	Damage.Emplace(TEXT("Ingenting"), 0.0);
	Damage.Emplace(TEXT("Tredje"), 1.0);
	TArray<FRundeAndel> Shares = RundeResultat::GetShares(Damage);
	if (!TestEqual(TEXT("Det som ikke gjorde skade, er ikke med"), Shares.Num(), 3)) { return false; }
	TestEqual(TEXT("Tredeler blir 100 til sammen"), Shares[0].Percent + Shares[1].Percent + Shares[2].Percent, 100);

	Damage[1].Value = 97.0;
	Damage[3].Value = 0.001;
	Shares = RundeResultat::GetShares(Damage);
	if (!TestEqual(TEXT("Under en prosent er ikke med"), Shares.Num(), 2)) { return false; }
	TestEqual(TEXT("Stoerst foerst"), Shares[0].Name, FString(TEXT("Stor")));
	TestEqual(TEXT("Fortsatt 100"), Shares[0].Percent + Shares[1].Percent, 100);
	TestEqual(TEXT("Den faktiske skaden foelger med"), Shares[0].Amount, 97.0, 0.001);
	TestEqual(TEXT("Ogsaa for den minste"), Shares[1].Amount, 1.0, 0.001);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeBosslisteTest, "Hordespill.Runde.BosserSamles", RundeTest::Flags)
bool FRundeBosslisteTest::RunTest(const FString&)
{
	TestEqual(TEXT("Ingen bosser"), RundeResultat::Group({}).Num(), 0);
	const TArray<FString> Names = RundeResultat::Group({ TEXT("Ram"), TEXT("Moth"), TEXT("Ram") });
	if (!TestEqual(TEXT("Hver boss staar en gang"), Names.Num(), 2)) { return false; }
	TestTrue(TEXT("Med antall"), Names[0].StartsWith(TEXT("Ram")) && Names[0].EndsWith(TEXT("2")));
	TestEqual(TEXT("Uten antall naar det er en"), Names[1], FString(TEXT("Moth")));
	return true;
}

#endif

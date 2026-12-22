#include "../Meny/Skadetall.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SkadetallTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FHordeHitMark Make(float Amount, EHordeDamage Source = EHordeDamage::Basic, bool bBurn = false)
	{
		FHordeHitMark Mark;
		Mark.Amount = Amount;
		Mark.Source = Source;
		Mark.bBurn = bBurn;
		return Mark;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkadetallValgTest, "Hordespill.Runde.SkadetallValg", SkadetallTest::Flags)
bool FSkadetallValgTest::RunTest(const FString&)
{
	using namespace SkadetallTest;
	const TArray<FHordeHitMark> Marks = { Make(10.f), Make(20.f), Make(3.f, EHordeDamage::Effect, true), Make(11.f, EHordeDamage::Trail) };
	FSkadetallListe List;
	List.Add(Marks, EMenyskadetall::All);
	if (!TestEqual(TEXT("Alle treffene"), List.GetNumbers().Num(), 4)) { return false; }
	TestTrue(TEXT("Vanlig, stort, brann og vanlig"), List.GetNumbers()[0].Sort == ESkadetall::Small && List.GetNumbers()[1].Sort == ESkadetall::Big
		&& List.GetNumbers()[2].Sort == ESkadetall::Burn && List.GetNumbers()[3].Sort == ESkadetall::Small);
	TestEqual(TEXT("Skaden i hele tall"), List.GetNumbers()[1].Amount, 20);

	List.Reset();
	List.Add(Marks, EMenyskadetall::Big);
	TestTrue(TEXT("Bare det store"), List.GetNumbers().Num() == 1 && List.GetNumbers()[0].Amount == 20);
	List.Reset();
	List.Add(Marks, EMenyskadetall::Off);
	TestEqual(TEXT("Ingen"), List.GetNumbers().Num(), 0);

	// Mange tunge treff paa rad gjoer dem ikke vanlige.
	List.Reset();
	for (int32 Swing = 0; Swing < 30; ++Swing) { List.Add({ Make(4.f), Make(8.f), Make(8.f), Make(8.f) }, EMenyskadetall::Off); }
	List.Add({ Make(8.f) }, EMenyskadetall::Big);
	TestEqual(TEXT("Dobbel skade er fortsatt stort"), List.GetNumbers().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkadetallTakTest, "Hordespill.Runde.SkadetallTak", SkadetallTest::Flags)
bool FSkadetallTakTest::RunTest(const FString&)
{
	using namespace SkadetallTest;
	FSkadetallListe List;
	List.Add({ Make(10.f) }, EMenyskadetall::All);
	List.Step(0.1f);
	for (int32 Hit = 0; Hit < 500; ++Hit) { List.Add({ Make(10.f) }, EMenyskadetall::All); }
	TestEqual(TEXT("Aldri flere enn taket"), List.GetNumbers().Num(), FSkadetallListe::MaxShown);
	List.Add({ Make(50.f) }, EMenyskadetall::All);
	TestEqual(TEXT("Fortsatt ikke flere"), List.GetNumbers().Num(), FSkadetallListe::MaxShown);
	TestTrue(TEXT("Det store tok plassen til det eldste"), List.GetNumbers()[0].Amount == 50 && List.GetNumbers()[0].Age == 0.f);
	TestEqual(TEXT("Lesbart med en gang"), List.GetNumbers()[0].GetShown(), 1.f);
	List.Step(FSkadetallListe::Life);
	TestEqual(TEXT("Alle er borte etterpaa"), List.GetNumbers().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkadetallHordeTest, "Hordespill.Horde.MerkerTreffene", SkadetallTest::Flags)
bool FSkadetallHordeTest::RunTest(const FString&)
{
	const FVector2f Far(5000.f, 0.f);
	FHordeSim Sim(7);
	Sim.AddEnemy(FVector2f(0.f, 0.f), EHordeKind::Thornback);
	TBitArray<> Struck(false, FHordeSim::MaxSlots);
	auto Ignore = [](const FHordeSimHit&) {};
	Sim.HitInCircle(FVector2f(0.f, 0.f), 50.f, 5.f, 0.f, EHordeEffect::None, Struck, Ignore);
	TestEqual(TEXT("Ingen merker naar ingen spoer"), Sim.GetMarks().Num(), 0);

	Sim.SetMarking(true);
	Struck.Init(false, FHordeSim::MaxSlots);
	Sim.HitInCircle(FVector2f(0.f, 0.f), 50.f, 5.f, 0.f, EHordeEffect::Burning, Struck, Ignore);
	if (!TestEqual(TEXT("Ett treff"), Sim.GetMarks().Num(), 1)) { return false; }
	TestTrue(TEXT("Skaden og kilden"), Sim.GetMarks()[0].Amount == 5.f && Sim.GetMarks()[0].Source == EHordeDamage::Basic && !Sim.GetMarks()[0].bBurn);
	Sim.ClearMarks();

	// Brannen samles til ett tall i sekundet, ikke ett per bilde.
	for (int32 Frame = 0; Frame < 240; ++Frame) { Sim.Step(1.f / 60.f, Far, true); }
	float Burned = 0.f;
	for (const FHordeHitMark& Mark : Sim.GetMarks()) { Burned += Mark.bBurn ? Mark.Amount : 0.f; }
	TestTrue(TEXT("Tre eller fire tall"), Sim.GetMarks().Num() >= 3 && Sim.GetMarks().Num() <= 4);
	TestEqual(TEXT("Hele brannskaden er med"), Burned, ElementEffects::BurnPerSecond * ElementEffects::BurnTime, 0.05f);

	Sim.ClearMarks();
	for (int32 Hit = 0; Hit < 2 * FHordeSim::MaxMarks; ++Hit)
	{
		Struck.Init(false, FHordeSim::MaxSlots);
		Sim.HitInCircle(Sim.GetPosition(0), 50.f, 0.01f, 0.f, EHordeEffect::None, Struck, Ignore);
	}
	TestEqual(TEXT("Listen har et tak"), Sim.GetMarks().Num(), FHordeSim::MaxMarks);
	Sim.Reset(1);
	TestEqual(TEXT("En ny runde begynner tomt"), Sim.GetMarks().Num(), 0);
	return true;
}

#endif

#include "../Meny/Lag/ReaksjonNavn.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ReaksjonNavnTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Count fiender som reagerer rundt et sted. */
	TArray<FHordeReactionEvent> Around(const FVector2f& Center, int32 Count, EHordeReaction Reaction = EHordeReaction::Wildfire)
	{
		TArray<FHordeReactionEvent> Events;
		for (int32 Index = 0; Index < Count; ++Index) { Events.Add({ Reaction, Center + FVector2f(Index % 2 ? 100.f : -100.f, 0.f) }); }
		return Events;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReaksjonsnavnDelesTest, "Hordespill.Reaksjonsnavn.FienderTettSammenDelerNavn", ReaksjonNavnTest::Flags)
bool FReaksjonsnavnDelesTest::RunTest(const FString&)
{
	using namespace ReaksjonNavnTest;
	FReaksjonsliste List;
	List.Add(Around(FVector2f(0.f, 0.f), 6));
	if (!TestEqual(TEXT("Ett navn"), List.GetNames().Num(), 1)) { return false; }
	TestEqual(TEXT("Med alle seks"), List.GetNames()[0].Count, 6);
	const float Six = List.GetNames()[0].GetSize();
	List.Step(0.5f * FReaksjonsliste::JoinSeconds);
	List.Add(Around(FVector2f(0.f, 0.f), 4));
	TestTrue(TEXT("Flere rett etter blir med"), List.GetNames().Num() == 1 && List.GetNames()[0].Count == 10);
	TestTrue(TEXT("Og navnet vokser"), List.GetNames()[0].GetSize() > Six && Six > 1.f);
	TestTrue(TEXT("Midt mellom dem"), List.GetNames()[0].Position.Size() < 100.f);
	List.Add(Around(FVector2f(5000.f, 0.f), 1));
	TestEqual(TEXT("De som staar langt unna, faar sitt eget"), List.GetNames().Num(), 2);
	TestEqual(TEXT("En fiende er minst"), List.GetNames()[1].GetSize(), 1.f);
	List.Add(Around(FVector2f(0.f, 0.f), 1, EHordeReaction::None));
	TestEqual(TEXT("Ingen reaksjon gir ikke navn"), List.GetNames().Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReaksjonsnavnTidTest, "Hordespill.Reaksjonsnavn.NavnetBlirBorteOgStarterPaaNytt", ReaksjonNavnTest::Flags)
bool FReaksjonsnavnTidTest::RunTest(const FString&)
{
	using namespace ReaksjonNavnTest;
	FReaksjonsliste List;
	List.Add(Around(FVector2f(0.f, 0.f), 2));
	List.Step(1.1f * FReaksjonsliste::JoinSeconds);
	List.Add(Around(FVector2f(0.f, 0.f), 2));
	TestEqual(TEXT("For sent til aa dele"), List.GetNames().Num(), 2);
	List.Step(1.01f * FReaksjonsliste::Life);
	TestEqual(TEXT("Alle er borte"), List.GetNames().Num(), 0);

	// En hage som brenner lenge, gir reaksjoner i hver rute.
	int32 Most = 0;
	for (int32 Frame = 0; Frame < 600; ++Frame)
	{
		List.Step(1.f / 60.f);
		List.Add(Around(FVector2f(0.f, 0.f), 1));
		for (const FReaksjonsnavn& Name : List.GetNames()) { Most = FMath::Max(Most, Name.Count); }
	}
	TestTrue(TEXT("Tallet vokser ikke uten stopp"), Most <= FMath::CeilToInt(60.f * FReaksjonsliste::MaxJoinAge) + 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReaksjonsnavnTakTest, "Hordespill.Reaksjonsnavn.StoreHorderFyllerIkkeSkjermen", ReaksjonNavnTest::Flags)
bool FReaksjonsnavnTakTest::RunTest(const FString&)
{
	using namespace ReaksjonNavnTest;
	FReaksjonsliste List;
	for (int32 Index = 0; Index < 40; ++Index)
	{
		List.Step(0.001f);
		List.Add(Around(FVector2f(2000.f * Index, 0.f), 1));
	}
	TestEqual(TEXT("Taket holder"), List.GetNames().Num(), FReaksjonsliste::MaxShown);
	bool bNewest = false;
	for (const FReaksjonsnavn& Name : List.GetNames()) { bNewest |= Name.Position.X > 2000.f * 38.5f; }
	TestTrue(TEXT("Det nyeste er med"), bNewest);
	List.Reset();
	List.Add(Around(FVector2f(0.f, 0.f), 1000));
	TestEqual(TEXT("Tusen fiender er ett navn"), List.GetNames().Num(), 1);
	TestEqual(TEXT("Og ikke stoerre enn skjermen taaler"), List.GetNames()[0].GetSize(), FReaksjonsliste::MaxSize);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReaksjonsnavnTekstTest, "Hordespill.Reaksjonsnavn.AlleReaksjonerHarNavn", ReaksjonNavnTest::Flags)
bool FReaksjonsnavnTekstTest::RunTest(const FString&)
{
	for (const FReactionRow& Row : ReactionRules::GetTable()) { TestTrue(TEXT("Navnet er skrevet"), ReaksjonText::GetName(Row.Reaction)[0] != 0); }
	return true;
}

#endif

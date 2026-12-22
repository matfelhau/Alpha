#include "../Upgrades/CardPlan.h"
#include "../Upgrades/FusionRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CardPlanTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardPlanPickTest, "Hordespill.Kortplan.TarDetSomStaarHoeyest", CardPlanTest::Flags)
bool FCardPlanPickTest::RunTest(const FString&)
{
	FCardPlan Plan;
	TestEqual(TEXT("Alle kortene med nivaaer"), Plan.GetOrder().Num(), 7);
	Plan.Move(5, 0);
	TestTrue(TEXT("Vitality foerst, og Power rykket ned"), Plan.GetOrder()[0] == EHordeUpgrade::Vitality && Plan.GetOrder()[1] == EHordeUpgrade::Power);
	Plan.Move(0, 9);
	Plan.Move(-1, 2);
	TestTrue(TEXT("Plasser utenfor listen gjoer ingenting"), Plan.GetOrder()[0] == EHordeUpgrade::Vitality);

	const FUpgradeOffer Tempo{ EHordeUpgrade::Tempo, 5 };
	const FUpgradeOffer Power{ EHordeUpgrade::Power, 3 };
	const FUpgradeOffer Vitality{ EHordeUpgrade::Vitality, 3 };
	const FUpgradeOffer Mend{ EHordeUpgrade::Mend, 3 };
	FUpgradeOffer Fusion{ EHordeUpgrade::Reach, 5 };
	Fusion.bFusion = true;
	TestEqual(TEXT("Listen bestemmer, ikke stjernene"), Plan.Pick({ Tempo, Power, Vitality }), 2);
	TestEqual(TEXT("Mend bare naar det er alt"), Plan.Pick({ Mend, Tempo }), 1);
	TestEqual(TEXT("Bare Mend"), Plan.Pick({ Mend }), 0);
	TestEqual(TEXT("Fusion foerst"), Plan.Pick({ Vitality, Fusion }), 1);
	FUpgradeOffer Element;
	Element.Stars = 4;
	Element.Element = 0;
	TestEqual(TEXT("Nytt element foran listen"), Plan.Pick({ Vitality, Element }), 1);
	TestEqual(TEXT("Men etter Fusion"), Plan.Pick({ Element, Fusion }), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardPlanFavouriteTest, "Hordespill.Kortplan.HoeystTreFavoritter", CardPlanTest::Flags)
bool FCardPlanFavouriteTest::RunTest(const FString&)
{
	FCardPlan Plan;
	TestTrue(TEXT("Tre"), Plan.ToggleFavourite(EHordeUpgrade::Reach) && Plan.ToggleFavourite(EHordeUpgrade::Power) && Plan.ToggleFavourite(EHordeUpgrade::Potency));
	TestTrue(TEXT("Ikke fire"), !Plan.ToggleFavourite(EHordeUpgrade::Swift) && !Plan.IsFavourite(EHordeUpgrade::Swift));
	TestTrue(TEXT("En ut, saa er det plass"), Plan.ToggleFavourite(EHordeUpgrade::Power) && !Plan.IsFavourite(EHordeUpgrade::Power) && Plan.ToggleFavourite(EHordeUpgrade::Swift));
	TestFalse(TEXT("Mend har ingen nivaaer"), FCardPlan().ToggleFavourite(EHordeUpgrade::Mend));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardPlanSaveTest, "Hordespill.Kortplan.LagringenTaalerAndreVersjoner", CardPlanTest::Flags)
bool FCardPlanSaveTest::RunTest(const FString&)
{
	FCardPlan Plan;
	Plan.Move(6, 0);
	Plan.ToggleFavourite(EHordeUpgrade::Magnet);
	FCardPlan Again;
	Again.Read(Plan.WriteOrder(), Plan.WriteFavourites());
	TestTrue(TEXT("Likt etter lagring"), Again.GetOrder() == Plan.GetOrder() && Again.IsFavourite(EHordeUpgrade::Magnet) && Again.GetNumFavourites() == 1);

	// En nyere versjon kan ha kort denne ikke kjenner, og en eldre kan mangle noen.
	Again.Read(TEXT("Frost,Reach,Reach,Swift"), TEXT("Frost,Swift,Power,Tempo,Reach"));
	TestTrue(TEXT("De kjente foerst, og resten etter"), Again.GetOrder().Num() == FCardPlan::Num && Again.GetOrder()[0] == EHordeUpgrade::Reach && Again.GetOrder()[1] == EHordeUpgrade::Swift && Again.GetOrder()[2] == EHordeUpgrade::Power);
	TestEqual(TEXT("Aldri flere enn tre"), Again.GetNumFavourites(), FCardPlan::MaxFavourites);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFusionPathTest, "Hordespill.Fusion.VeienLyserNaarDetErEttNivaaIgjen", CardPlanTest::Flags)
bool FFusionPathTest::RunTest(const FString&)
{
	FFusionPath Path;
	TestFalse(TEXT("Ingen oppskrift"), Path.IsClose());
	Path.Recipe = &FusionRules::GetRecipes()[0];
	Path.Level = 3;
	TestTrue(TEXT("To igjen"), Path.GetMissing() == 2 && !Path.IsClose());
	Path.Level = 4;
	TestTrue(TEXT("Ett igjen"), Path.GetMissing() == 1 && Path.IsClose());
	Path.Level = 5;
	TestTrue(TEXT("Klar"), Path.GetMissing() == 0 && Path.IsClose());
	Path.bFused = true;
	TestFalse(TEXT("Tatt"), Path.IsClose());
	return true;
}

#endif

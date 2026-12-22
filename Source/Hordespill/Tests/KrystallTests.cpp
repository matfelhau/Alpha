#include "../Fiender/EnemyKinds.h"
#include "../KrystallForm.h"
#include "../PickupSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace KrystallTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr KrystallForm::ETier Tiers[] = { KrystallForm::ETier::Small, KrystallForm::ETier::Medium, KrystallForm::ETier::Large };

	/** Seks ganger volumet, med fortegn: positivt naar flatene vises utenfra. */
	double GetVolume(const TArray<KrystallForm::FFace>& Faces)
	{
		double Sum = 0.0;
		for (const KrystallForm::FFace& Face : Faces) { Sum += FVector::DotProduct(Face.Corners[0], FVector::CrossProduct(Face.Corners[2], Face.Corners[1])); }
		return Sum;
	}

	double GetTop(const TArray<KrystallForm::FFace>& Faces)
	{
		double Top = 0.0;
		for (const KrystallForm::FFace& Face : Faces) { for (const FVector& Corner : Face.Corners) { Top = FMath::Max(Top, Corner.Z); } }
		return Top;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKrystallTierTest, "Hordespill.Exp.FormenViserVerdien", KrystallTest::Flags)
bool FKrystallTierTest::RunTest(const FString&)
{
	using namespace KrystallForm;
	TestTrue(TEXT("1 er liten"), GetTier(1) == ETier::Small);
	TestTrue(TEXT("2 til 9 er mellomstor"), GetTier(2) == ETier::Medium && GetTier(9) == ETier::Medium);
	TestTrue(TEXT("Resten er en klynge"), GetTier(10) == ETier::Large && GetTier(5000) == ETier::Large);

	// Det fiendene faktisk slipper: vanlige gir smaa, en Thornback ogsaa mellomstore, og bossene klynger.
	auto Drop = [](EHordeKind Kind)
	{
		FPickupSim Sim;
		Sim.DropSplit(EPickupType::Exp, FVector2f(0.f, 0.f), EnemyKinds::Get(Kind).Exp, 50.f);
		TArray<int32> Count;
		Count.Init(0, NumTiers);
		for (const FPickup& Item : Sim.GetItems()) { ++Count[static_cast<int32>(GetTier(Item.Value))]; }
		return Count;
	};
	const TArray<int32> Common = Drop(EHordeKind::Gloamling);
	TestTrue(TEXT("Vanlig"), Common[0] == 1 && Common[1] == 0 && Common[2] == 0);
	const TArray<int32> Thornback = Drop(EHordeKind::Thornback);
	TestTrue(TEXT("Thornback"), Thornback[1] > 0 && Thornback[2] == 0);
	for (const EHordeKind Boss : { EHordeKind::Bellwether, EHordeKind::MotherLantern }) { TestEqual(TEXT("Boss"), Drop(Boss)[2], FPickupSim::MaxSplit); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKrystallShapeTest, "Hordespill.Exp.KrystalleneErHeleOgHarStrek", KrystallTest::Flags)
bool FKrystallShapeTest::RunTest(const FString&)
{
	using namespace KrystallForm;
	const int32 Rods[NumTiers] = { 1, 2, 4 };
	double Before = 0.0;
	for (const ETier Tier : KrystallTest::Tiers)
	{
		const FShape Shape = Make(Tier);
		TestEqual(TEXT("Faa trekanter"), Shape.Faces.Num(), Rods[static_cast<int32>(Tier)] * TrianglesPerRod);
		TestEqual(TEXT("Like mange i streken"), Shape.Line.Num(), Shape.Faces.Num());
		const double Volume = KrystallTest::GetVolume(Shape.Faces);
		TestTrue(TEXT("Vises utenfra"), Volume > 0.0);
		TestTrue(TEXT("Streken er vrengt og stoerre"), KrystallTest::GetVolume(Shape.Line) < -Volume);
		const double Top = KrystallTest::GetTop(Shape.Faces);
		TestTrue(TEXT("Mer verdt er hoeyere"), Top > Before + 20.0);
		Before = Top;

		// Hver kant deles av to flater, ellers er det hull i krystallen.
		int32 Open = 0;
		bool Used[NumTones] = {};
		for (const FFace& Face : Shape.Faces)
		{
			Used[Face.Tone] = true;
			for (int32 Side = 0; Side < 3; ++Side)
			{
				const FVector& From = Face.Corners[Side];
				const FVector& To = Face.Corners[(Side + 1) % 3];
				int32 Shared = 0;
				for (const FFace& Other : Shape.Faces)
				{
					for (int32 Edge = 0; Edge < 3; ++Edge) { Shared += (Other.Corners[Edge] - To).Size() < 0.001 && (Other.Corners[(Edge + 1) % 3] - From).Size() < 0.001 ? 1 : 0; }
				}
				Open += Shared == 1 ? 0 : 1;
			}
		}
		TestEqual(TEXT("Ingen hull"), Open, 0);

		// Fra spillkameraet skal minst tre farger synes, ellers ser den flat ut.
		const FVector ToCamera = FVector(-1.0, 0.0, 1.0).GetSafeNormal();
		bool Seen[NumTones] = {};
		for (const FFace& Face : Shape.Faces)
		{
			const FVector Normal = FVector::CrossProduct(Face.Corners[2] - Face.Corners[0], Face.Corners[1] - Face.Corners[0]).GetSafeNormal();
			if (FVector::DotProduct(Normal, ToCamera) > 0.1) { Seen[Face.Tone] = true; }
		}
		int32 Tones = 0;
		for (const bool bSeen : Seen) { Tones += bSeen ? 1 : 0; }
		TestTrue(TEXT("Minst tre farger mot kameraet"), Tones >= 3);
	}
	return true;
}

#endif

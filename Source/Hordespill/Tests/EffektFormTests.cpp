#include "../AbilitySim.h"
#include "../ElementEffects.h"
#include "../Evner/EffektForm.h"
#include "../Evner/EffektMesh.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace EffektFormTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector Eye(-1520.0, 0.0, 1520.0);
	const EHordeEffect Drawn[] = { EHordeEffect::Burning, EHordeEffect::Resonance, EHordeEffect::Rooted };

	/** Tegner en Burst i origo. */
	FEffektMesh Burst(EHordeEffect Effect, float Radius, float Age)
	{
		FEffektMesh Mesh(EffektForm::BurstRows);
		Mesh.Begin(Eye);
		EffektForm::DrawBurst(Mesh, Effect, FVector2f(0.f, 0.f), Radius, Age, 1.f);
		Mesh.End();
		return Mesh;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffektFormFastTest, "Hordespill.Effektform.AntallPunkterErAlltidDetSamme", EffektFormTest::Flags)
bool FEffektFormFastTest::RunTest(const FString&)
{
	using namespace EffektFormTest;
	for (const EHordeEffect Effect : Drawn)
	{
		for (const float Age : { 0.f, 0.1f, 0.3f, 0.55f })
		{
			const FEffektMesh Mesh = Burst(Effect, 420.f, Age);
			TestTrue(TEXT("Saa mange som meshen ble laget med"), Mesh.GetPlaces().Num() == 2 * EffektForm::BurstRows && Mesh.GetColors().Num() == Mesh.GetPlaces().Num());
			TestFalse(TEXT("Noe er tegnet"), Mesh.IsEmpty());
			bool bValid = true;
			for (const FVector& Place : Mesh.GetPlaces()) { bValid &= FMath::Abs(Place.X) < 2000.0 && FMath::Abs(Place.Y) < 2000.0 && FMath::Abs(Place.Z) < 2000.0; }
			TestTrue(TEXT("Alle punktene ligger rundt henne"), bValid);
		}
		TestTrue(TEXT("Borte naar tiden er ute"), Burst(Effect, 420.f, EffektForm::BurstTime).IsEmpty());
	}
	TArray<int32> Triangles;
	FEffektMesh::FillTriangles(EffektForm::BurstRows, Triangles);
	TestEqual(TEXT("To trekanter mellom hver rad"), Triangles.Num(), 6 * (EffektForm::BurstRows - 1));
	TestEqual(TEXT("Den siste peker paa det siste punktet"), Triangles[Triangles.Num() - 1], 2 * EffektForm::BurstRows - 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffektFormRekkeviddeTest, "Hordespill.Effektform.RingenViserRekkevidden", EffektFormTest::Flags)
bool FEffektFormRekkeviddeTest::RunTest(const FString&)
{
	using namespace EffektFormTest;
	// Uten kort, og med Reach.
	for (const float Radius : { 420.f, 700.f })
	{
		for (const EHordeEffect Effect : Drawn)
		{
			const FEffektMesh Mesh = Burst(Effect, Radius, 0.3f);
			// Hver retning skal ha noe paa kanten av treffomraadet, og nesten ingenting skal ligge langt utenfor.
			constexpr int32 Sides = 16;
			bool bEdge[Sides] = {};
			double Farthest = 0.0;
			for (int32 Index = 0; Index < 2 * Mesh.GetUsedRows(); ++Index)
			{
				const FVector& Place = Mesh.GetPlaces()[Index];
				const double Away = FVector(Place.X, Place.Y, 0.0).Size();
				Farthest = FMath::Max(Farthest, Away);
				if (Away < 0.85 * Radius || Away > 1.1 * Radius) { continue; }
				const double Turn = FMath::Atan2(static_cast<float>(Place.Y), static_cast<float>(Place.X)) / UE_DOUBLE_TWO_PI + 1.0;
				bEdge[FMath::Clamp(static_cast<int32>(FMath::Frac(static_cast<float>(Turn)) * Sides), 0, Sides - 1)] = true;
			}
			bool bAll = true;
			for (const bool bSide : bEdge) { bAll &= bSide; }
			TestTrue(TEXT("Kanten synes hele veien rundt"), bAll);
			TestTrue(TEXT("Ser ikke ut til aa treffe mye lenger"), Farthest < 1.75 * Radius);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffektFormPlassTest, "Hordespill.Effektform.DetStoersteFaarPlass", EffektFormTest::Flags)
bool FEffektFormPlassTest::RunTest(const FString&)
{
	using namespace EffektFormTest;
	for (const EHordeEffect Effect : Drawn) { TestTrue(TEXT("Burst med mye Reach"), Burst(Effect, 900.f, 0.3f).GetUsedRows() < EffektForm::BurstRows - 100); }

	// Et spor saa langt som det blir med mye Swiftness: halvannen gang vanlig fart.
	FTrailSim Trail;
	auto At = [](float Time) { return FVector2f(930.f * Time - 900.f, 200.f * FMath::Sin(2.f * Time)); };
	Trail.Begin(At(0.f));
	for (int32 Frame = 1; Frame <= 130; ++Frame) { Trail.Step(1.f / 60.f, At(Frame / 60.f), [](const FVector2f&, const FVector2f&) {}); }
	for (const EHordeEffect Effect : { EHordeEffect::Burning, EHordeEffect::Rooted })
	{
		FEffektMesh Mesh(EffektForm::TrailRows);
		Mesh.Begin(Eye);
		EffektForm::DrawTrail(Mesh, Effect, Trail.GetPoints(), Trail.GetSettings().Life, 1.6f, 1.f);
		Mesh.End();
		TestTrue(TEXT("Hele sporet er med"), Mesh.GetUsedRows() > 1000 && Mesh.GetUsedRows() < EffektForm::TrailRows - 50);
	}

	// Er det fullt, hoppes det over i stedet for aa skrive utenfor.
	FEffektMesh Small(100);
	Small.Begin(Eye);
	EffektForm::DrawBurst(Small, EHordeEffect::Rooted, FVector2f(0.f, 0.f), 420.f, 0.3f, 1.f);
	Small.End();
	TestEqual(TEXT("Ikke flere enn det er plass til"), Small.GetPlaces().Num(), 200);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffektFormElementTest, "Hordespill.Effektform.DeAndreElementeneErSomFoer", EffektFormTest::Flags)
bool FEffektFormElementTest::RunTest(const FString&)
{
	for (const EHordeEffect Effect : { EHordeEffect::Soaked, EHordeEffect::Echo, EHordeEffect::Crushed, EHordeEffect::Magnetized, EHordeEffect::Inked })
	{
		TestFalse(TEXT("Burst"), EffektForm::HasBurst(Effect));
		TestFalse(TEXT("Trail"), EffektForm::HasTrail(Effect));
	}
	TestFalse(TEXT("Sporet til Sound venter paa en ny skisse"), EffektForm::HasTrail(EHordeEffect::Resonance));
	TestTrue(TEXT("Men Burst er ny"), EffektForm::HasBurst(EHordeEffect::Resonance));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSporNummerTest, "Hordespill.Effektform.PunkteneBeholderNummeret", EffektFormTest::Flags)
bool FSporNummerTest::RunTest(const FString&)
{
	// Formene i sporet velges av nummeret. Skifter det naar de eldste brenner ut, hopper hele sporet.
	FTrailSim Trail;
	Trail.Begin(FVector2f(0.f, 0.f));
	for (int32 Frame = 1; Frame <= 120; ++Frame) { Trail.Step(1.f / 60.f, FVector2f(10.f * Frame, 0.f), [](const FVector2f&, const FVector2f&) {}); }
	const FTrailPoint Before = Trail.GetPoints()[Trail.GetPoints().Num() - 2];
	const int32 Count = Trail.GetPoints().Num();
	for (int32 Frame = 0; Frame < 150; ++Frame) { Trail.Step(1.f / 60.f, FVector2f(1200.f, 0.f), [](const FVector2f&, const FVector2f&) {}); }
	TestTrue(TEXT("Noen har brent ut"), Trail.GetPoints().Num() < Count && Trail.GetPoints().Num() > 1);
	int32 Found = 0;
	for (const FTrailPoint& Point : Trail.GetPoints()) { Found += Point.Number == Before.Number && Point.Position == Before.Position ? 1 : 0; }
	TestEqual(TEXT("Samme punkt, samme nummer"), Found, 1);
	return true;
}

#endif

#include "../Meny/VareTegning.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ShopLookTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopIconFilesTest, "Hordespill.Shop.IconFiles", ShopLookTest::Flags)
bool FShopIconFilesTest::RunTest(const FString&)
{
	// En fil som ikke er hentet fra LFS, finnes, men er bare en kort tekst.
	for (const TCHAR* Name : { TEXT("embers_320"), TEXT("shards_320"), TEXT("moon_320"), TEXT("starlight_80"), TEXT("starlight_160"), TEXT("moonglass_80"), TEXT("moonglass_160") })
	{
		TArray<uint8> Bytes;
		const bool bRead = FFileHelper::LoadFileToArray(Bytes, *(FPaths::ProjectContentDir() / TEXT("Meny/Ikoner") / FString(Name) + TEXT(".png")));
		TestTrue(FString::Printf(TEXT("%s er et bilde"), Name), bRead && Bytes.Num() > 1000 && Bytes[0] == 0x89 && Bytes[1] == 'P' && Bytes[2] == 'N' && Bytes[3] == 'G');
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopMoonsTest, "Hordespill.Shop.MoonPacks", ShopLookTest::Flags)
bool FShopMoonsTest::RunTest(const FString&)
{
	for (int32 Count = 1; Count <= 4; ++Count)
	{
		const VareTegning::FMoons Moons = VareTegning::GetMoons(Count, FVector2f(192.5f, 126.f));
		TestEqual(TEXT("Antall maaner"), Moons.Centers.Num(), Count);
		for (int32 Index = 0; Index < Moons.Centers.Num(); ++Index)
		{
			const FVector2f& Center = Moons.Centers[Index];
			TestTrue(TEXT("Innenfor kortet"), Center.X - Moons.Radius >= 0.f && Center.X + Moons.Radius <= 385.f && Center.Y - Moons.Radius >= 0.f);
			TestTrue(TEXT("Over tallet"), Center.Y + Moons.Radius <= 246.f);
			for (int32 Other = 0; Other < Index; ++Other)
			{
				// To rutere er fri for hverandre naar avstanden langs aksene til sammen er minst to radier.
				const FVector2f Gap = Center - Moons.Centers[Other];
				TestTrue(TEXT("Ingen ligger oppaa hverandre"), FMath::Abs(Gap.X) + FMath::Abs(Gap.Y) >= 2.f * Moons.Radius);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopPriceTest, "Hordespill.Shop.PriceStrip", ShopLookTest::Flags)
bool FShopPriceTest::RunTest(const FString&)
{
	const FVector2f Card(385.f, 580.f);
	for (const float Glow : { 0.f, 0.5f, 1.f })
	{
		const VareTegning::FPrice Price = VareTegning::GetPrice(Card, Glow);
		TestTrue(TEXT("Innenfor kortet"), Price.Place.X > 0.f && Price.Place.X + Price.Size.X < Card.X && Price.Place.Y + Price.Size.Y < Card.Y);
		TestEqual(TEXT("Midt paa kortet"), Price.Place.X * 2.f + Price.Size.X, Card.X, 0.01f);
	}
	TestTrue(TEXT("Stoerre naar varen er markert"), VareTegning::GetPrice(Card, 1.f).Size.X > VareTegning::GetPrice(Card, 0.f).Size.X);
	return true;
}

#endif
